/**
 * @file    control_loop.cpp
 * @brief   Hyperloop Kontrol Döngüsü (Arduino Framework)
 * @author  Hyperloop Takımı
 */

#include "../../include/config.h"
#include "../../include/logic/control_loop.h"
#include "../../include/logic/shared_data.h"
#include "../../include/logic/state_machine.h"
#include "../../include/drivers/inverter_driver.h"
#include <Arduino.h>

/*============================================================================
 * STATIC DEĞİŞKENLER
 *============================================================================*/
static PID_Status_t pid_status = {0};
static uint8_t pid_enabled = 0;
// Brake_Status_t yapısını başlatma
static Brake_Status_t brake_status = {
    .state = BRAKE_DISENGAGED,  // BrakeState_t türünden varsayılan bir değer
    .engaged = 0,                  // Varsayılan olarak devre dışı
    .engagement_time = 0,          // Varsayılan zaman
    .cycle_count = 0               // Varsayılan döngü sayısı
};

// Inverter_Control_t yapısını başlatma
static Inverter_Control_t inverter_control = {
    .state = INVERTER_OFF, // InverterState_t türünden varsayılan bir değer
    .throttle_command = 0.0f,        // Varsayılan gaz komutu
    .enable_signal = 0,              // Varsayılan olarak devre dışı
    .last_update_time = 0            // Varsayılan zaman
};
static uint8_t led_state = 0;
static uint32_t last_led_time = 0;
static uint32_t last_loop_time = 0;
static uint32_t loop_count = 0;
static uint32_t last_print_time = 0;

/*============================================================================
 * YARDIMCI FONKSİYONLAR
 *============================================================================*/
static void Brake_Write(uint8_t state) {
    #ifdef BRAKE_PIN
    digitalWrite(BRAKE_PIN, state);
    #endif
}

static void Inverter_WriteEnable(uint8_t state) {
    #ifdef RS485_DE_PIN
    digitalWrite(RS485_DE_PIN, state);
    #endif
}

static void LED_Toggle(void) {
    led_state = !led_state;
    #ifdef LED_PIN
    digitalWrite(LED_PIN, led_state);
    #endif
}

/*============================================================================
 * PID KONTROL FONKSİYONLARI
 *============================================================================*/
void ControlLoop_PID_Init(float kp, float ki, float kd, float setpoint) {
    pid_status.controller.kp = kp;
    pid_status.controller.ki = ki;
    pid_status.controller.kd = kd;
    pid_status.controller.setpoint = setpoint;
    pid_status.controller.integral = 0.0f;
    pid_status.controller.last_error = 0.0f;
    pid_status.controller.output_min = -100.0f;   // ← NEGATİF DESTEK: -100%
    pid_status.controller.output_max = 100.0f;      // ← POZİTİF DESTEK: +100%
    pid_status.controller.deadband = 0.0f;
    
    pid_status.output = 0.0f;
    pid_status.enabled = 1;
    pid_status.last_update_time = millis();
    pid_status.cycle_count = 0;
    
    #ifdef DEBUG_MODE
    Serial.print("[PID] PID baslatildi: Kp=");
    Serial.print(kp, 3);
    Serial.print(", Ki=");
    Serial.print(ki, 3);
    Serial.print(", Kd=");
    Serial.print(kd, 3);
    Serial.print(", Setpoint=");
    Serial.println(setpoint, 2);
    #endif
}

float ControlLoop_PID_Update(float current_value) {
    if (!pid_enabled || !pid_status.enabled) return 0.0f;
    
    float error = pid_status.controller.setpoint - current_value;
    
    if (fabsf(error) < pid_status.controller.deadband) {
        error = 0.0f;
    }
    
    pid_status.controller.integral += error * (CONTROL_LOOP_PERIOD_MS / 1000.0f);
    
    if (pid_status.controller.integral > pid_status.controller.output_max) {
        pid_status.controller.integral = pid_status.controller.output_max;
    }
    if (pid_status.controller.integral < pid_status.controller.output_min) {
        pid_status.controller.integral = pid_status.controller.output_min;
    }
    
    float derivative = (error - pid_status.controller.last_error) / (CONTROL_LOOP_PERIOD_MS / 1000.0f);
    
    float output = pid_status.controller.kp * error 
                 + pid_status.controller.ki * pid_status.controller.integral
                 + pid_status.controller.kd * derivative;
    
    if (output > pid_status.controller.output_max) {
        output = pid_status.controller.output_max;
    }
    if (output < pid_status.controller.output_min) {
        output = pid_status.controller.output_min;
    }
    
    pid_status.controller.last_error = error;
    pid_status.output = output;
    pid_status.cycle_count++;
    
    return output;
}

void ControlLoop_PID_Enable(uint8_t enable) {
    pid_enabled = enable;
    
    if (!enable) {
        pid_status.output = 0.0f;
    }
    
    #ifdef DEBUG_MODE
    Serial.print("[PID] PID ");
    Serial.println(enable ? "enabled" : "disabled");
    #endif
}

/*============================================================================
 * FREN KONTROL FONKSİYONLARI
 *============================================================================*/
void ControlLoop_Brake_Init(void) {
    brake_status.state = BRAKE_DISENGAGED;
    brake_status.engaged = 0;
    brake_status.engagement_time = 0;
    brake_status.cycle_count = 0;
    
    #ifdef BRAKE_PIN
    pinMode(BRAKE_PIN, OUTPUT);
    Brake_Write(0);
    #endif
    
    #ifdef DEBUG_MODE
    Serial.println("[BRAKE] Fren sistemi baslatildi");
    #endif
}

uint8_t ControlLoop_Brake_Engage(void) {
    if (brake_status.engaged) return 1;
    
    brake_status.engaged = 1;
    brake_status.state = BRAKE_ENGAGED;
    brake_status.engagement_time = millis();
    brake_status.cycle_count++;
    
    #ifdef BRAKE_PIN
    Brake_Write(1);
    #endif
    
    #ifdef DEBUG_MODE
    Serial.println("[BRAKE] Fren aktive edildi");
    #endif
    
    return 0;
}

uint8_t ControlLoop_Brake_Disengage(void) {
    if (!brake_status.engaged) return 1;
    
    brake_status.engaged = 0;
    brake_status.state = BRAKE_DISENGAGED;
    brake_status.cycle_count++;
    
    #ifdef BRAKE_PIN
    Brake_Write(0);
    #endif
    
    #ifdef DEBUG_MODE
    Serial.println("[BRAKE] Fren deaktive edildi");
    #endif
    
    return 0;
}

BrakeState_t ControlLoop_Brake_GetState(void) {
    return brake_status.state;
}

/*============================================================================
 * İNVERTER KONTROL FONKSİYONLARI
 *============================================================================*/
/**
 * @brief İnverter hızını doğrudan ayarla (-10000 ile 10000 arası)
 * @param speed Hız değeri (-10000: tam geri, 0: dur, 10000: tam ileri)
 * 
 * @details
 * - Bu fonksiyon yüzdelik throttle yerine direkt inverter değeri kullanır
 * - Negatif değerler reverse (geri) yönü ifade eder
 * - PID kontrolü devredeyken bu fonksiyon PID çıkışını dönüştürerek çağrılır
 */
void ControlLoop_Inverter_SetSpeedDirect(int16_t speed) {
    // Hız değerini kontrol et (güvenlik sınırı)
    if (speed < -10000) speed = -10000;
    if (speed > 10000) speed = 10000;
    
    // Değeri yapıda tut
    inverter_control.throttle_command = (float)speed / 100.0f;  // -100.0 ile 100.0 arası (yüzde olarak)
    
    // Inverter'a doğrudan Modbus üzerinden hız komutu gönder
    inverter_set_speed(0x01, speed);
    
    #ifdef DEBUG_MODE
    if (loop_count % 100 == 0) {
        Serial.print("[INVERTER] Direct Speed: ");
        Serial.println(speed);
    }
    #endif
}

void ControlLoop_Inverter_SetThrottle(float throttle) {
    inverter_control.throttle_command = throttle;
    
    // Throttle değerini -10000 ile 10000 arasına dönüştür
    // 0% -> 0, 100% -> 10000, -100% -> -10000
    int16_t speed_value = (int16_t)(throttle * 100.0f);
    
    // Inverter'a Modbus üzerinden hız komutu gönder
    inverter_set_speed(0x01, speed_value);
    
    #ifdef DEBUG_MODE
    if (loop_count % 100 == 0) {
        Serial.print("[INVERTER] Throttle: ");
        Serial.print(throttle, 1);
        Serial.print("%, Speed: ");
        Serial.println(speed_value);
    }
    #endif
}

void ControlLoop_Inverter_Enable(void) {
    inverter_control.state = INVERTER_ON;
    inverter_control.enable_signal = 1;
    inverter_control.last_update_time = millis();
    
    #ifdef RS485_DE_PIN 
    Inverter_WriteEnable(1);
    #endif
    
    #ifdef DEBUG_MODE
    Serial.println("[INVERTER] Enabled");
    #endif
}

void ControlLoop_Inverter_Disable(void) {
    inverter_control.state = INVERTER_OFF;
    inverter_control.enable_signal = 0;
    inverter_control.throttle_command = 0.0f;
    inverter_control.last_update_time = millis();
    
    #ifdef RS485_DE_PIN
    Inverter_WriteEnable(0);
    #endif
    
    #ifdef DEBUG_MODE
    Serial.println("[INVERTER] Disabled");
    #endif
}

/*============================================================================
 * LED KONTROL FONKSİYONLARI
 *============================================================================*/
void ControlLoop_LED_On(void) {
    led_state = 1;
    #ifdef LED_PIN
    digitalWrite(LED_PIN, led_state);
    #endif
}

void ControlLoop_LED_Off(void) {
    led_state = 0;
    #ifdef LED_PIN
    digitalWrite(LED_PIN, led_state);
    #endif
}

void ControlLoop_LED_Toggle(void) {
    LED_Toggle();
}

/*============================================================================
 * ANA KONTROL DÖNGÜSÜ
 *============================================================================*/
void ControlLoop_Init(void) {
    #ifdef LED_PIN
    pinMode(LED_PIN, OUTPUT);
    digitalWrite(LED_PIN, LOW);
    #endif
    
    ControlLoop_PID_Init(1.0f, 0.1f, 0.0f, 50.0f);
    ControlLoop_Brake_Init();
    
    inverter_control.state = INVERTER_OFF;
    inverter_control.throttle_command = 0.0f;
    inverter_control.enable_signal = 0;
    inverter_control.last_update_time = millis();
    
    last_loop_time = millis();
    loop_count = 0;
    
    #ifdef DEBUG_MODE
    Serial.println("[CTRL] Kontrol dongusu baslatildi");
    #endif
}

void ControlLoop_Run(void) {
    uint32_t current_time = millis();
    
    if (pid_enabled && VehicleState.system_state == STATE_LAUNCH) {
        float pid_output = ControlLoop_PID_Update(VehicleState.fused_velocity_mps);
        ControlLoop_Inverter_SetThrottle(pid_output);
    }
    
    if (VehicleState.system_state == STATE_BRAKING) {
        if (!brake_status.engaged) {
            ControlLoop_Inverter_SetThrottle(0.0f); 
            ControlLoop_Brake_Engage();
        }
    } else if (VehicleState.system_state == STATE_FINISHED) {
        if (brake_status.engaged) {
            ControlLoop_Brake_Disengage();
        }
    }
    
    #ifdef LED_PIN
    if (current_time - last_led_time > LED_HEARTBEAT_PERIOD_MS) {
        LED_Toggle();
        last_led_time = current_time;
    }
    #endif
    
    #ifdef DEBUG_MODE
    if (current_time - last_print_time > 1000) {
        char buffer[256];
        ControlLoop_GetSummary(buffer, sizeof(buffer));
        Serial.println(buffer);
        last_print_time = current_time;
    }
    #endif
    
    loop_count++;
}

void ControlLoop_100Hz_ISR(void) {
    ControlLoop_Run();
}

uint32_t ControlLoop_GetLastRunTime(void) {
    return millis() - last_loop_time;
}

uint32_t ControlLoop_GetAverageCycleTime(void) {
    static uint32_t last_total = 0;
    uint32_t current_total = millis();
    uint32_t elapsed = current_total - last_total;
    last_total = current_total;
    
    if (loop_count > 0) {
        return elapsed / loop_count;
    }
    return CONTROL_LOOP_PERIOD_MS;
}

uint32_t ControlLoop_GetCycleCount(void) {
    return loop_count;
}

void ControlLoop_GetSummary(char* buffer, uint32_t buffer_size) {
    snprintf(buffer, buffer_size,
        "\r\n=== KONTROL DURUMU ===\r\n"
        "PID: %s, Enable: %s, Output: %.1f%%\r\n"
        "Setpoint: %.2f m/s, Current: %.2f m/s\r\n"
        "FREN: %s\r\n"
        "INVERTER: %s, Throttle: %.1f%%\r\n"
        "LED: %s, Cycles: %lu\r\n"
        "======================\r\n",
        pid_status.enabled ? "Aktif" : "Pasif",
        pid_enabled ? "Aktif" : "Pasif",
        pid_status.output,
        pid_status.controller.setpoint,
        VehicleState.fused_velocity_mps,
        brake_status.engaged ? "KAPALI" : "ACIK",
        (inverter_control.state == INVERTER_ON) ? "Acik" : 
        (inverter_control.state == INVERTER_OFF) ? "Kapali" : "Hata",
        inverter_control.throttle_command,
        led_state ? "ON" : "OFF",
        loop_count
    );
}
