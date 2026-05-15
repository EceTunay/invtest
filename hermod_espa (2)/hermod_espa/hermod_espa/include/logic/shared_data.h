/**
 * @file    shared_data.h
 * @brief   Paylaşılan Sensör Veri Yapıları (Arduino Framework)
 * @author  Hyperloop Takımı
 * 
 * @details
 * - Tüm sensör verilerini içeren birleşik yapı
 * - Sensör typeları sensors/*.h dosyalarından gelir
 */

#ifndef SHARED_DATA_H
#define SHARED_DATA_H

#include <stdint.h>
#include <stddef.h>

/* Sensör header'larını dahil et - typelar buradan gelir */
#include "sensors/imu.h"
#include "sensors/encoder.h"
#include "sensors/ntc.h"
#include "sensors/optical.h"
#include "state_machine.h"

#ifdef __cplusplus
extern "C" {
#endif

/*============================================================================
 * BİRLEŞİK VEHICLESTATE YAPISI
 *============================================================================*/
typedef struct {
    /* Sensör Verileri */
    IMU_Data_t imu;
    EncoderData_t encoder;
    NTC_AllData_t ntc;
    OpticalData_t optical;

    /* Navigation Verileri */
    float fused_position_m;
    float fused_velocity_mps;
    float acceleration_mps2;
    uint32_t last_navigation_update;
    
    /* Sistem Durumu */
    uint8_t system_state;
    uint32_t uptime_ms;
    uint32_t last_update_time;
    
    /* Hata Yönetimi */
    uint8_t error_count;
    uint16_t last_error_code;
    
    /* Debug */
    uint8_t debug_mode;
} SharedData_t;

/* Global değişken */
extern SharedData_t VehicleState;

/*============================================================================
 * YARDIMCI FONKSİYONLAR
 *============================================================================*/
void SharedData_Init(void);
void SharedData_UpdateAllTimestamps(void);
void SharedData_SetSystemState(uint8_t state);
void SharedData_SetError(uint16_t error_code);
void SharedData_ClearErrors(void);
void SharedData_GetSummary(char* buffer, uint32_t buffer_size);

/**
 * @brief Tüm sensörleri okur ve VehicleState'e kopyalar
 */
void SharedData_UpdateSensors(void);

#ifdef __cplusplus
}
#endif

#endif /* SHARED_DATA_H */
