/**
 * @file    main.cpp
 * @brief   Hyperloop Navigasyon Sistemi - Ana Program (ESP32 + STM32)
 * @author  Hyperloop Takımı
 * 
 * @details
 * - Tüm sensörleri ve inverter kontrolünü birleştirir
 * - USB Serial: Bilgisayar arayüzü ile iletişim
 * - UART2: ESP32/STM32 ↔ Inverter (RS485 Modbus RTU)
 * - 100Hz ana döngü
 * 
 * @note    ESP32: USB Serial (Serial0) otomatik olarak CDC'dir
 *          STM32: USB Serial (Serial) USBComposite üzerinden çalışır
 */

#include <Arduino.h>
#include "../include/config.h"

/* Sensörler */
#include "../include/sensors/imu.h"
#include "../include/sensors/encoder.h"
#include "../include/sensors/optical.h"
#include "../include/sensors/ntc.h"

/* Driverlar */
#include "../include/drivers/inverter_driver.h"
#include "../include/drivers/modbus_rtu.h"

/* Logic */
#include "../include/logic/shared_data.h"
#include "../include/logic/navigation.h"
#include "../include/logic/state_machine.h"
#include "../include/logic/control_loop.h"

/*============================================================================
 * KONFİGÜRASYON
 *============================================================================*/
#define TEST_MODE_NONE          0
#define TEST_MODE_INVERTER      1
#define TEST_MODE_SENSORS       2
#define TEST_MODE_FULL         3

/* Test modunu seçin */
#define CURRENT_TEST_MODE      TEST_MODE_FULL

#define DEBUG_PRINT_PERIOD      500

/*============================================================================
 * GLOBAL DEĞİŞKENLER
 *============================================================================*/
static uint32_t last_sensor_read_time = 0;
static uint32_t last_debug_time = 0;
static uint32_t loop_count = 0;
static uint8_t test_mode_active = 0;
static uint32_t test_start_time = 0;

/* USB Serial Communication Buffer */
static String serial_buffer = "";
static const char START_CMD[] = "START";
static const char STOP_CMD[] = "STOP";
static const char BRAKE_CMD[] = "BRAKE";
static const char RESET_CMD[] = "RESET";
static const char EMERGENCY_CMD[] = "EMERGENCY";
static const char SPEED_PREFIX[] = "SPEED,";

/*============================================================================
 * FORWARD DECLARATIONS
 *============================================================================*/
void handleSerialCommand(String cmd);
void sendStatusToComputer(void);
void printPeriodicStatus(void);

/*============================================================================
 * INTERRUPT CALLBACK'LERİ
 *============================================================================*/
void OpticalSensor_ISR(void) {
    Optical_ISR();
}

void Encoder_ISR(void) {
    // Encoder interrupt handler
}

#if PLATFORM_ESP32
#if PLATFORM_ESP32
/* Use framework-provided Serial2 on ESP32 */
#endif
#endif

/*============================================================================
 * SETUP FONKSİYONU
 *============================================================================*/
void setup() {
    /* USB Serial başlat (Bilgisayar arayüzü için) */
    #if PLATFORM_ESP32
        Serial.begin(115200);
        // USB CDC enabled by default on ESP32
        while (!Serial) {
            ;  // ESP32'de USB bağlantısını bekle
        }
    #else
        Serial.begin(115200);
        while (!Serial) {
            ;  // STM32 USB bağlantısını bekle
        }
    #endif
    
    Serial.println("\n╔════════════════════════════════════════════════════════╗");
    Serial.println("║     HYPERLOOP NAVİGASYON SİSTEMİ BAŞLATILIYOR        ║");
    Serial.println("╚════════════════════════════════════════════════════════╝");
    Serial.println();
    
    /* RS485 DE Pin */
    #ifdef RS485_DE_PIN
        pinMode(RS485_DE_PIN, OUTPUT);
        digitalWrite(RS485_DE_PIN, LOW);
    #endif
    
    /* UART2 başlat (Inverter için) */
    #if PLATFORM_ESP32
        Serial2.begin(9600, SERIAL_8N1, UART2_RX, UART2_TX);
        Serial.println("[MAIN] UART2 başlatıldı (Inverter, GPIO16=GPIO17, 9600 baud)");
    #else
        Serial2.begin(9600);
        Serial.println("[MAIN] UART2 başlatıldı (Inverter, PA2=PA3, 9600 baud)");
    #endif
    
    /* I2C başlat */
    #if PLATFORM_ESP32
        Wire.begin(I2C_SDA_PIN, I2C_SCL_PIN);
        Serial.println("[MAIN] I2C başlatıldı (GPIO21=GPIO22)");
    #else
        Wire.begin();
        Serial.println("[MAIN] I2C başlatıldı");
    #endif
    
    SharedData_Init();
    Serial.println("[MAIN] Paylaşılan veri başlatıldı");
    
    if (IMU_Init() == 0) {
        Serial.println("[MAIN] IMU başlatıldı");
    } else {
        Serial.println("[HATA] IMU başlatılamadı!");
    }
    
    if (Encoder_Init() == 0) {
        Serial.println("[MAIN] Encoder başlatıldı");
    } else {
        Serial.println("[HATA] Encoder başlatılamadı!");
    }
    
    if (Optical_Init() == 0) {
        Serial.println("[MAIN] Optik sensör başlatıldı");
    } else {
        Serial.println("[HATA] Optik sensör başlatılamadı!");
    }
    
    if (NTC_Init() == 0) {
        Serial.println("[MAIN] NTC sensörleri başlatıldı");
    } else {
        Serial.println("[HATA] NTC başlatılamadı!");
    }
    
    StateMachine_Init();
    Serial.println("[MAIN] State Machine başlatıldı");
    
    ControlLoop_Init();
    Serial.println("[MAIN] Control Loop başlatıldı");
    
    inverter_init(&Serial2, 500);
    Serial.println("[MAIN] İnverter sürücüsü başlatıldı");
    
    attachInterrupt(digitalPinToInterrupt(OPTICAL_INTERRUPT_PIN), 
                   OpticalSensor_ISR, FALLING);
    Serial.print("[MAIN] Optik interrupt bağlandı (Pin ");
    Serial.print(OPTICAL_INTERRUPT_PIN);
    Serial.println(")");
    
    pinMode(LED_PIN, OUTPUT);
    digitalWrite(LED_PIN, LOW);
    
    #if CURRENT_TEST_MODE != TEST_MODE_NONE
    test_mode_active = 1;
    test_start_time = millis();
    Serial.println();
    Serial.println("╔════════════════════════════════════════════════════════╗");
    Serial.print("║           TEST MODU: ");
    #if CURRENT_TEST_MODE == TEST_MODE_INVERTER
    Serial.print("INVERTER");
    #elif CURRENT_TEST_MODE == TEST_MODE_SENSORS
    Serial.print("SENSORS");
    #elif CURRENT_TEST_MODE == TEST_MODE_FULL
    Serial.print("FULL SYSTEM");
    #endif
    Serial.println("                ║");
    Serial.println("╚════════════════════════════════════════════════════════╝");
    Serial.println();
    #endif
    
    Serial.println();
    Serial.println("╔════════════════════════════════════════════════════════╗");
    Serial.println("║              SİSTEM HAZIR (READY)                    ║");
    Serial.println("╚════════════════════════════════════════════════════════╝");
    Serial.println();
    Serial.println("Bilgisayar Arayüzü Komutlari:");
    Serial.println("  START     - İnverter baslat (hiz: 10000)");
    Serial.println("  STOP      - İnverter durdur");
    Serial.println("  SPEED,<n> - Hiz ayarla (-10000 ile 10000)");
    Serial.println("  BRAKE     - Fren uygula");
    Serial.println("  RESET     - Sistem reset");
    Serial.println("  EMERGENCY - Acil durum");
    Serial.println();
}

/*============================================================================
 * ANA DÖNGÜ
 *============================================================================*/
void loop() {
    uint32_t current_time = millis();
    uint32_t elapsed = current_time - last_sensor_read_time;
    
    if (elapsed >= SENSOR_READ_PERIOD_MS) {
        last_sensor_read_time = current_time;
        loop_count++;
        
        if (loop_count % 2 == 0) {
            SharedData_UpdateSensors();  // Tüm read + VehicleState kopya
        }
        
        Optical_Read();
        Navigation_Update();
        SharedData_UpdateAllTimestamps();
        StateMachine_Update();
        ControlLoop_Run();
        
        /* Her döngüde bilgisayara durum gönder (isteğe bağlı) */
        #if PLATFORM_ESP32
            /* ESP32'de her 100ms'de bir durum gönder */
            if (loop_count % 10 == 0) {
                sendStatusToComputer();
            }
        #endif
    }
    
    /* USB Serial komut işleme */
    if (Serial.available() > 0) {
        char c = Serial.read();
        pinMode(LED_PIN, OUTPUT);
        if (c == '\n' || c == '\r') {
            /* Komut tamamlandı */
            if (serial_buffer.length() > 0) {
                handleSerialCommand(serial_buffer);
                serial_buffer = "";
            }
        } else if (c != '\0') {
            serial_buffer += c;
        }
    }
    
    #if CURRENT_TEST_MODE == TEST_MODE_NONE
    if (current_time - last_debug_time >= DEBUG_PRINT_PERIOD) {
        last_debug_time = current_time;
        printPeriodicStatus();
    }
    #endif
    
    delay(1);
}

/*============================================================================
 * USB SERİAL İLETİŞİM FONKSİYONLARI
 *============================================================================*/

/**
 * @brief Bilgisayardan gelen komutu işle
 * @param cmd Gelen komut stringi
 */
void handleSerialCommand(String cmd) {
    /* Komutları temizle (boşlukları kaldır) */
    cmd.trim();
    
    if (cmd.length() == 0) return;
    
    /* Büyük harfe çevir (karşılaştırma için) */
    String cmd_upper = cmd;
    cmd_upper.toUpperCase();
    
    /* START komutu */
    if (cmd_upper == START_CMD) {
        Serial.println("[PC] START komutu alindi");
        unsigned long start_time = millis();
        pinMode(12, OUTPUT);
        while(millis() - start_time < 5000) {
        digitalWrite(12, HIGH);
        delay(100);
        digitalWrite(12, LOW);
        delay(100);
        }
    
        inverter_start(0x01);
        ControlLoop_Inverter_SetSpeedDirect(10000);  // Tam ileri
        Serial.println("[PC] İnverter baslatildi (hiz: 10000)");
    }

    /* STOP komutu */
    else if (cmd_upper == STOP_CMD) {
        Serial.println("[PC] STOP komutu alindi");
        pinMode(LED_PIN, OUTPUT);
        digitalWrite(LED_PIN, LOW);
        inverter_stop(0x01, 1);
        ControlLoop_Inverter_SetSpeedDirect(0);
        Serial.println("[PC] İnverter durduruldu");
    }

    /* BRAKE komutu */
    else if (cmd_upper == BRAKE_CMD) {
        Serial.println("[PC] BRAKE komutu alindi");
        pinMode(LED_PIN, OUTPUT);
        digitalWrite(LED_PIN, LOW);
        ControlLoop_Brake_Engage();
        Serial.println("[PC] Fren uygulandi");
    }

    /* RESET komutu */
    else if (cmd_upper == RESET_CMD) {
        Serial.println("[PC] RESET komutu alindi");
        pinMode(LED_PIN, OUTPUT);
        digitalWrite(LED_PIN, LOW);
        StateMachine_Reset();
        Encoder_Reset();
        ControlLoop_Brake_Disengage();
        inverter_stop(0x01, 1);
        ControlLoop_Inverter_SetSpeedDirect(0);
        Serial.println("[PC] Sistem resetlendi");
    }

    /* EMERGENCY komutu */
    else if (cmd_upper == EMERGENCY_CMD) {
        Serial.println("[PC] EMERGENCY komutu alindi");
        pinMode(LED_PIN, OUTPUT);
        digitalWrite(LED_PIN, LOW);
        ControlLoop_Brake_Engage();
        inverter_stop(0x01, 0);  // Acil duruş
        ControlLoop_Inverter_SetSpeedDirect(0);
        StateMachine_EnterEmergency(0x9000, "Bilgisayardan acil durum");
        Serial.println("[PC] ACIL DURUM! Sistem durduruldu");
    }

    /* SPEED komutu: SPEED,<değer> */
    else if (cmd_upper.startsWith(SPEED_PREFIX)) {
        String speed_str = cmd.substring(cmd.indexOf(',') + 1);
        speed_str.trim();
        int16_t speed = speed_str.toInt();

        /* Hız sınırlarını kontrol et */
        if (speed < -10000) speed = -10000;
        if (speed > 10000) speed = 10000;

        Serial.print("[PC] SPEED komutu alindi: ");
        Serial.println(speed);
        pinMode(LED_PIN, OUTPUT);
        digitalWrite(LED_PIN, LOW);
        inverter_set_speed(0x01, speed);
        Serial.print("[PC] Hiz ayarlandi: ");
        Serial.println(speed);
    }

    /* Bilinmeyen komut */
    else {
        Serial.print("[PC] Bilinmeyen komut: ");
        Serial.println(cmd);
        Serial.println("Bilinen komutlar: START, STOP, SPEED,<n>, BRAKE, RESET, EMERGENCY");
    }
}

/**
 * @brief Bilgisayara durum bilgisi gönder
 * @note Format: STATUS,<hiz>,<konum>,<ivme_x>,<ivme_y>,<ivme_z>,<sicaklik>,<durum>
 */
void sendStatusToComputer(void) {
    /* Format: STATUS,hiz,konum,ax,ay,az,sicaklik,durum */
    Serial.print("STATUS,");
    Serial.print(VehicleState.encoder.velocity_mps * 100, 4);  // m/s -> (hiz birimi)
    Serial.print(",  ");
    Serial.print(VehicleState.encoder.position_m, 2);
    Serial.print(",  ");
    Serial.print(VehicleState.encoder.pulse_count,0);
    Serial.print(",  ");
    Serial.print(VehicleState.optical.reflector_count);
    Serial.print(",  ");
    Serial.print((int)VehicleState.encoder.direction);
    Serial.print(",  ");
    Serial.print(VehicleState.encoder.revolution_count);
    Serial.print(",\n");
   /* Serial.print(VehicleState.imu.accel_x_g, 4);
    Serial.print(",");
    Serial.print(VehicleState.imu.accel_y_g, 4);
    Serial.print(",");
    Serial.print(VehicleState.imu.accel_z_g, 4);
    Serial.print(",");
    Serial.print(VehicleState.ntc.temperature_avg_c, 1);
    Serial.print(",\n");
    Serial.print(StateMachine_GetCurrentStateString());
    Serial.println();*/
}

/*============================================================================
 * YARDIMCI FONKSİYONLAR
 *============================================================================*/
void printPeriodicStatus(void) {
    char buffer[512];
    
    StateMachine_GetSummary(buffer, sizeof(buffer));
    Serial.println(buffer);
    
    Serial.print("[NAV] Pos: ");
    Serial.print(VehicleState.fused_position_m, 2);
    Serial.print("m | Vel: ");
    Serial.print(VehicleState.fused_velocity_mps, 2);
    Serial.print("m/s | Accel: ");
    Serial.print(VehicleState.acceleration_mps2, 2);
    Serial.println("m/s²");
    
    Serial.print("[INV] ");
    if (inverter_is_connected()) {
        Serial.println("Bağlı");
    } else {
        Serial.println("Bağlı değil");
    }
}

#if CURRENT_TEST_MODE == TEST_MODE_SENSORS || CURRENT_TEST_MODE == TEST_MODE_FULL
void testSensors(void) {
    Serial.println("\n=== SENSÖR TESTİ BAŞLIYOR ===");
    
    Serial.println("\n[TEST] IMU:");
    IMU_Read();
    Serial.print("  Accel X: ");
    Serial.print(VehicleState.imu.accel_x_g, 3);
    Serial.println(" g");
    Serial.print("  Accel Y: ");
    Serial.print(VehicleState.imu.accel_y_g, 3);
    Serial.println(" g");
    Serial.print("  Accel Z: ");
    Serial.print(VehicleState.imu.accel_z_g, 3);
    Serial.println(" g");
    
    Serial.println("\n[TEST] Encoder:");
    Encoder_Read();
    Serial.print("  Position: ");
    Serial.print(VehicleState.encoder.position_m, 4);
    Serial.println(" m");
    Serial.print("  Velocity: ");
    Serial.print(VehicleState.encoder.velocity_mps, 4);
    Serial.println(" m/s");
    
    Serial.println("\n[TEST] Optical:");
    Serial.print("  Reflector Count: ");
    Serial.println(VehicleState.optical.reflector_count);
    Serial.print("  Position: ");
    Serial.print(VehicleState.optical.position_m, 2);
    Serial.println(" m");
    
    Serial.println("\n[TEST] NTC:");
    NTC_ReadAll();
    Serial.print("  Ortalama: ");
    Serial.print(VehicleState.ntc.temperature_avg_c, 1);
    Serial.println(" °C");
    Serial.print("  Fark: ");
    Serial.print(VehicleState.ntc.temperature_diff_c, 1);
    Serial.println(" °C");
    
    Serial.println("\n=== SENSÖR TESTİ BİTTİ ===");
}
#endif

#if CURRENT_TEST_MODE == TEST_MODE_INVERTER || CURRENT_TEST_MODE == TEST_MODE_FULL
void testInverter(void) {
    Serial.println("\n=== İNVERTER TESTİ BAŞLIYOR ===");
    
    int16_t speed;
    Serial.println("\n[TEST] Hız okunuyor...");
    if (inverter_read_speed(0x01, &speed) == 0) {
        Serial.print("  Okunan hız: ");
        Serial.println(speed);
    } else {
        Serial.println("  HATA: Hız okunamadı!");
    }
    
    inverter_error_t err;
    Serial.println("\n[TEST] Hata kodu okunuyor...");
    if (inverter_read_error(0x01, &err) == 0) {
        Serial.print("  Hata kodu: 0x");
        Serial.println((int)err, HEX);
    } else {
        Serial.println("  HATA: Hata okunamadı!");
    }
    
    Serial.println("\n=== İNVERTER TESTİ BİTTİ ===");
}
#endif

/*============================================================================
 * MAIN ENTRY POINT
 *============================================================================*/
#if defined(ESP32) || defined(STM32)
/* Arduino Framework'de main() yerine setup() ve loop() kullanılır */
#else
int main(void) {
    setup();
    while (1) {
        loop();
    }
    return 0;
}
#endif

