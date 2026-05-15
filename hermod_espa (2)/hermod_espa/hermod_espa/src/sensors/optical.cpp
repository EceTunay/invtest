/**
 * @file    optical.cpp
 * @brief   OMRON E3FA Optik Sensör Sürücüsü (ESP32 + STM32)
 * @author  Hyperloop Takımı
 * 
 * @details 
 * -arak interrupt attachInterrupt() kullan işleme
 * - Reflektör geçişlerini sayar
 * - Konum ve hız hesabı yapar
 * - ESP32 ve STM32 Arduino core destekler
 */

#include "optical.h"
#include "config.h"
#include <Arduino.h>

/* Global optical verisi */
OpticalData_t Optical_Data;
static uint8_t optical_interrupt_pin = 255;
static uint8_t optical_interrupt_mode = FALLING;
static uint8_t optical_initialized = 0;
static uint32_t last_interrupt_time = 0;
static uint32_t last_reflector_time = 0;
static float last_reflector_position = 0.0f;
static uint8_t special_zone_flag = 0;
static uint8_t info_strip_count = 0;
static uint32_t debounce_ms = OPTICAL_DEBOUNCE_MS;

/* Interrupt için static callback */
static volatile uint8_t optical_interrupt_flag = 0;

/**
 * @brief Interrupt service routine
 */
static void Optical_ISR_Handler(void) {
    uint32_t now = millis();
    
    /* Debounce kontrolü */
    if (now - last_interrupt_time < debounce_ms) {
        return;
    }
    
    /* Interrupt flag set et */
    optical_interrupt_flag = 1;
    last_interrupt_time = now;
}

/**
 * @brief Optik sensörü başlatır
 */
uint8_t Optical_Init(void) {
    return Optical_InitWithPin(OPTICAL_INTERRUPT_PIN, FALLING);
}

/**
 * @brief Optik sensörü özel pin ile başlatır
 */
uint8_t Optical_InitWithPin(uint8_t interruptPin, int interruptMode) {
    if (interruptPin > 63) return 1;  // Geçersiz pin
    
    optical_interrupt_pin = interruptPin;
    optical_interrupt_mode = interruptMode;
    
    /* Pin input olarak ayarla */
    pinMode(optical_interrupt_pin, INPUT_PULLUP);
    
    /* Global veriyi sıfırla */
    Optical_Data.reflector_count = 0;
    Optical_Data.raw_reflector_count = 0;
    Optical_Data.position_m = TUNNEL_START_ZONE;
    Optical_Data.velocity_mps = 0.0f;
    Optical_Data.system_status = SYS_STATUS_READY;
    Optical_Data.special_zone = 0;
    Optical_Data.last_update_time = millis();
    Optical_Data.error_flag = 0;
    
    /* Static değişkenleri sıfırla */
    last_interrupt_time = 0;
    last_reflector_time = 0;
    last_reflector_position = FIRST_REFLECTOR_DIST;
    special_zone_flag = 0;
    info_strip_count = 0;
    optical_interrupt_flag = 0;
    
    /* Interrupt bağla */
    attachInterrupt(digitalPinToInterrupt(optical_interrupt_pin), 
                   Optical_ISR_Handler, 
                   optical_interrupt_mode);
    
    optical_initialized = 1;
    
    #ifdef DEBUG_MODE
    Serial.print("[OPTICAL] Başlatıldı (Pin: ");
    Serial.print(optical_interrupt_pin);
    Serial.print(", Mode: ");
    Serial.print(interruptMode == FALLING ? "FALLING" : 
                 interruptMode == RISING ? "RISING" : "CHANGE");
    Serial.print(", İlk reflektör: ");
    Serial.print(FIRST_REFLECTOR_DIST);
    Serial.println(" m)");
    #endif
    
    return 0;
}

/**
 * @brief Interrupt callback - reflektör algılandığında çağrılır
 */
void Optical_ISR(void) {
    /* Handler çağrısı */
    Optical_ISR_Handler();
}

/**
 * @brief Interrupt flag'ini oku ve temizle
 * @return 1: Yeni interrupt, 0: Interrupt yok
 */
static uint8_t Optical_CheckAndClearInterruptFlag(void) {
    uint8_t flag = optical_interrupt_flag;
    if (flag) {
        optical_interrupt_flag = 0;
    }
    return flag;
}

/**
 * @brief Konum ve hızı hesaplar
 */
void Optical_CalculatePositionVelocity(void) {
    uint32_t now = millis();
    
    /* Interrupt var mı kontrol et */
    if (!Optical_CheckAndClearInterruptFlag()) {
        return;
    }
    
    /* LED toggle (debug) */
    #ifdef LED_BUILTIN
    digitalWrite(LED_BUILTIN, !digitalRead(LED_BUILTIN));
    #endif
    
    /* Özel bölge kontrolü */
    if (special_zone_flag > 0) {
        info_strip_count++;
        
        #ifdef DEBUG_MODE
        Serial.print("[OPTICAL] Özel bölge seridi #");
        Serial.println(info_strip_count);
        #endif
        
        /* Özel bölgede konum/hız hesapla */
        float zone_start = (special_zone_flag == 1) ? LAST_100M_START_METERS : LAST_48M_START_METERS;
        Optical_Data.position_m = zone_start + (info_strip_count * REFLECTOR_SPACING);
        
        /* Hız hesabı */
        if (last_reflector_time != 0) {
            float dt = (float)(now - last_reflector_time) / 1000.0f;
            if (dt > 0.001f) {
                Optical_Data.velocity_mps = REFLECTOR_SPACING / dt;
            }
        }
        
        last_reflector_time = now;
        Optical_Data.last_update_time = now;
        
        return;
    }
    
    /* Normal reflektör sayımı */
    Optical_Data.reflector_count++;
    Optical_Data.raw_reflector_count++;
    
    /* Konum hesabı */
    Optical_Data.position_m = FIRST_REFLECTOR_DIST + 
                              (Optical_Data.reflector_count * REFLECTOR_SPACING);
    
    /* Hız hesabı */
    if (last_reflector_time != 0) {
        float dt = (float)(now - last_reflector_time) / 1000.0f;
        if (dt > 0.001f) {
            Optical_Data.velocity_mps = REFLECTOR_SPACING / dt;
        }
    }
    
    /* Özel bölge kontrolü */
    if (Optical_Data.position_m >= LAST_100M_START_METERS && 
        Optical_Data.position_m < (LAST_100M_START_METERS + 4.0f)) {
        special_zone_flag = 1;
        Optical_Data.special_zone = 1;
        info_strip_count = 0;
        
        #ifdef DEBUG_MODE
        Serial.println("[OPTICAL] Son 100m bölgesine girildi!");
        #endif
    } else if (Optical_Data.position_m >= LAST_48M_START_METERS && 
               Optical_Data.position_m < (LAST_48M_START_METERS + 4.0f)) {
        special_zone_flag = 2;
        Optical_Data.special_zone = 2;
        info_strip_count = 0;
        
        #ifdef DEBUG_MODE
        Serial.println("[OPTICAL] Son 48m bölgesine girildi!");
        #endif
    } else {
        special_zone_flag = 0;
        info_strip_count = 0;
        Optical_Data.special_zone = 0;
    }
    
    /* Tünel sonu kontrolü */
    if (Optical_Data.position_m >= (TUNNEL_TOTAL_LENGTH - 10.0f)) {
        Optical_Data.system_status = SYS_STATUS_BRAKING;
        
        #ifdef DEBUG_MODE
        Serial.println("[OPTICAL] Fren bölgesi!");
        #endif
    } else if (Optical_Data.position_m > TUNNEL_START_ZONE) {
        Optical_Data.system_status = SYS_STATUS_RUNNING;
    }
    
    last_reflector_time = now;
    Optical_Data.last_update_time = now;
    
    #ifdef DEBUG_MODE
    Serial.print("[OPTICAL] Reflektör #");
    Serial.print(Optical_Data.reflector_count);
    Serial.print(", Konum: ");
    Serial.print(Optical_Data.position_m, 2);
    Serial.print(" m, Hız: ");
    Serial.print(Optical_Data.velocity_mps, 2);
    Serial.println(" m/s");
    #endif
}

/**
 * @brief Optik sensör verilerini oku (wrapper)
 */
uint16_t Optical_Read(void) {
    if (!optical_initialized) return 1;
    
    /* Interrupt işle */
    Optical_CalculatePositionVelocity();
    
    return Optical_Data.error_flag;
}

/**
 * @brief Sensörün hazır olup olmadığını kontrol eder
 */
uint8_t Optical_IsReady(void) {
    return optical_initialized;
}

/**
 * @brief Optik sensör debug çıktısı
 */
void Optical_DebugOutput(void) {
    Serial.println("\n--- OPTICAL SENSOR DEBUG ---");
    Serial.print("Reflektor Sayisi: ");
    Serial.println(Optical_Data.reflector_count);
    Serial.print("Güncel Konum: ");
    Serial.print(Optical_Data.position_m, 2);
    Serial.println(" m");
    Serial.print("Güncel Hiz: ");
    Serial.print(Optical_Data.velocity_mps, 2);
    Serial.println(" m/s");
    Serial.print("Sistem Durumu: ");
    Serial.println(Optical_Data.system_status);
    Serial.print("Özel Bölge: ");
    Serial.println(Optical_Data.special_zone);
    Serial.print("Son Güncelleme: ");
    Serial.print(Optical_Data.last_update_time);
    Serial.println(" ms");
    Serial.println("----------------------------");
}

/**
 * @brief Optik sensör veri yapısını al
 */
OpticalData_t* Optical_GetData(void) {
    return &Optical_Data;
}

/**
 * @brief Debounce süresini ayarla
 */
void Optical_SetDebounce(uint32_t debounceMs) {
    debounce_ms = debounceMs;
}

/**
 * @brief Fren bölgesi kontrolü
 */
uint8_t Optical_IsInBrakeZone(void) {
    return (Optical_Data.position_m >= BRAKE_ZONE_START_METERS);
}

