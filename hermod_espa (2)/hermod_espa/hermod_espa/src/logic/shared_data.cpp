/**
 * @file    shared_data.cpp
 * @brief   Paylaşılan Sensör Veri Yapıları İmplementasyonu (Arduino Framework)
 * @author  Hyperloop Takımı
 */

#include "../include/logic/shared_data.h"
#include "config.h"
#include <string.h>
#include <Arduino.h>

/* Global VehicleState değişkeni */
SharedData_t VehicleState;

/**
 * @brief Paylaşılan veri yapısını başlatır
 */
void SharedData_Init(void) {
    memset(&VehicleState, 0, sizeof(SharedData_t));
    
    VehicleState.system_state = 0;
    VehicleState.debug_mode = DEBUG_MODE;
    
    VehicleState.imu.valid = 0;
    VehicleState.encoder.direction = ENCODER_DIR_UNKNOWN;
    VehicleState.ntc.temperature_avg_c = 25.0f;
    VehicleState.ntc.max_temp_c = 25.0f;
    VehicleState.ntc.min_temp_c = 25.0f;
    
    VehicleState.optical.system_status = 0;
    VehicleState.optical.position_m = TUNNEL_START_ZONE;
    
    VehicleState.uptime_ms = 0;
    VehicleState.last_update_time = millis();
    
    #ifdef DEBUG_MODE
    Serial.println("[SHARED] Paylaşılan veri başlatıldı");
    #endif
}

/**
 * @brief Tüm sensör verilerini günceller (zaman damgası dahil)
 */
void SharedData_UpdateAllTimestamps(void) {
    uint32_t now = millis();
    VehicleState.uptime_ms = now;
    VehicleState.last_update_time = now;
    
    VehicleState.imu.last_update_time = now;
    VehicleState.encoder.last_update_time = now;
    VehicleState.ntc.last_update_time = now;
    VehicleState.optical.last_update_time = now;
}

/**
 * @brief Sistem durumunu günceller
 */
void SharedData_SetSystemState(uint8_t state) {
    VehicleState.system_state = state;
    
    if (state == STATE_LAUNCH) {
        VehicleState.system_state = 2;  // RUNNING
    } else if (state == STATE_BRAKING) {
        VehicleState.system_state = 3;  // BRAKING
    } else if (state == STATE_READY) {
        VehicleState.system_state = 1;  // READY
    } else {
        VehicleState.system_state = 0;  // IDLE
    }
}

/**
 * @brief Son hata kodunu ayarla
 */
void SharedData_SetError(uint16_t error_code) {
    VehicleState.last_error_code = error_code;
    VehicleState.error_count++;
    
    if (error_code != 0) {
        VehicleState.system_state = STATE_EMERGENCY;
    }
}

/**
 * @brief Tüm hata bayraklarını temizle
 */
void SharedData_ClearErrors(void) {
    VehicleState.error_count = 0;
    VehicleState.last_error_code = 0;
    VehicleState.imu.valid = 1;
    VehicleState.encoder.error_flag = 0;
    VehicleState.ntc.error_flag = 0;
    VehicleState.optical.system_status = 0;
}

/**
 * @brief VehicleState özetini döndür
 */
void SharedData_GetSummary(char* buffer, uint32_t buffer_size) {
    snprintf(buffer, buffer_size,
        "\r\n╔══════════════════════════════════════════════════╗\r\n"
        "║       HYPERLOOP SİSTEM DURUMU ÖZETİ             ║\r\n"
        "╠══════════════════════════════════════════════════╣\r\n"
        "║ Sistem Durumu:      %-28d   ║\r\n"
        "║ Çalışma Süresi:    %-28lu ms║\r\n"
        "╠══════════════════════════════════════════════════╣\r\n"
        "║ IMU (MPU6050):                                   ║\r\n"
        "║   İvme X:         %-28.3f g ║\r\n"
        "║   İvme Y:         %-28.3f g ║\r\n"
        "║   İvme Z:         %-28.3f g ║\r\n"
        "║   Sıcaklık:       %-28.2f °C ║\r\n"
        "║   Geçerli:        %-28d     ║\r\n"
        "╠══════════════════════════════════════════════════╣\r\n"
        "║ ENCODER (E6B2):                                 ║\r\n"
        "║   Pulse:          %-28ld     ║\r\n"
        "║   Konum:          %-28.4f m  ║\r\n"
        "║   Hız:            %-28.4f m/s║\r\n"
        "║   Yön:            %-28s     ║\r\n"
        "║   Hata:           %-28d     ║\r\n"
        "╠══════════════════════════════════════════════════╣\r\n"
        "║ NTC (Sıcaklık):                                ║\r\n"
        "║   Ortalama:        %-28.2f °C ║\r\n"
        "║   Fark:            %-28.2f °C ║\r\n"
        "║   Max:             %-28.2f °C ║\r\n"
        "║   Min:             %-28.2f °C ║\r\n"
        "╠══════════════════════════════════════════════════╣\r\n"
        "║ OPTİK (E3FA):                                  ║\r\n"
        "║   Reflektör:      %-28lu     ║\r\n"
        "║   Konum:          %-28.2f m  ║\r\n"
        "║   Hız:            %-28.2f m/s║\r\n"
        "║   Bölge:          %-28d     ║\r\n"
        "╠══════════════════════════════════════════════════╣\r\n"
        "║ FÜZYON:                                        ║\r\n"
        "║   Konum:          %-28.2f m  ║\r\n"
        "║   Hız:            %-28.2f m/s║\r\n"
        "║   İvme:           %-28.2f m/s²║\r\n"
        "╠══════════════════════════════════════════════════╣\r\n"
        "║ Hata Yönetimi:                                 ║\r\n"
        "║   Toplam Hata:     %-28d     ║\r\n"
        "║   Son Hata:        0x%-26X ║\r\n"
        "╚══════════════════════════════════════════════════╝\r\n",
        VehicleState.system_state,
        VehicleState.uptime_ms,
        VehicleState.imu.accel_x_g,
        VehicleState.imu.accel_y_g,
        VehicleState.imu.accel_z_g,
        VehicleState.imu.temp_c,
        VehicleState.imu.valid,
        VehicleState.encoder.pulse_count,
        VehicleState.encoder.position_m,
        VehicleState.encoder.velocity_mps,
        (VehicleState.encoder.direction == ENCODER_DIR_CW) ? "CW" : 
        (VehicleState.encoder.direction == ENCODER_DIR_CCW) ? "CCW" : "Bilinmiyor",
        VehicleState.encoder.error_flag,
        VehicleState.ntc.temperature_avg_c,
        VehicleState.ntc.temperature_diff_c,
        VehicleState.ntc.max_temp_c,
        VehicleState.ntc.min_temp_c,
        VehicleState.optical.reflector_count,
        VehicleState.optical.position_m,
        VehicleState.optical.velocity_mps,
        VehicleState.optical.special_zone,
        VehicleState.fused_position_m,
        VehicleState.fused_velocity_mps,
        VehicleState.acceleration_mps2,
        VehicleState.error_count,
        VehicleState.last_error_code
    );
}

/**
 * @brief Tüm sensörleri okur ve VehicleState'e kopyalar (Live data)
 */
void SharedData_UpdateSensors(void) {
    // Sensörleri oku (global data güncelle)
    IMU_Read();
    Encoder_Read();
    NTC_ReadAll();
    Optical_Read();
    
    // VehicleState'e kopyala
    VehicleState.imu = IMU_Data;
    VehicleState.encoder = *Encoder_GetData();
    VehicleState.ntc = *NTC_GetAllData();
    VehicleState.optical = *Optical_GetData();
    
    SharedData_UpdateAllTimestamps();
}

