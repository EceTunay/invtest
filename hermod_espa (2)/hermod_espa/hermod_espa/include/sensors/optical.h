/**
 * @file    optical.h
 * @brief   OMRON E3FA Optik Sensör Sürücüsü (Arduino Framework)
 * @author  Hyperloop Takımı
 * @version 1.0.0
 * @date    2024
 * 
 * @note    Tünel içindeki reflektörleri algılayarak konum ve hız hesabı yapar.
 *          attachInterrupt() kullanarak EXTI interrupt işleme.
 * 
 * @details
 * - interruptMode: FALLING, CHANGE, RISING
 * - Reflektör geçişlerini sayar
 * - Konum ve hız hesabı yapar
 * - Simulation kodları KALDIRILMIŞTIR
 */

#ifndef OPTICAL_H
#define OPTICAL_H

#include <stdint.h>
#include <Arduino.h>

#ifdef __cplusplus
extern "C" {
#endif

/*============================================================================
 * KONSTANTLAR
 *============================================================================*/

/* Optik sensör veri yapısı */
typedef struct {
    uint32_t raw_reflector_count;       // Ham reflektör sayısı
    uint32_t reflector_count;           // Geçilen reflektör sayısı
    float position_m;                   // Konum (metre)
    float velocity_mps;                 // Hız (m/s)
    uint8_t system_status;              // Sistem durumu
    uint8_t special_zone;               // Özel bölge (0: Normal, 1: Son 100m, 2: Son 48m)
    uint32_t last_update_time;           // Son güncelleme zamanı (ms)
    uint8_t error_flag;                  // Hata bayrağı
} OpticalData_t;

/* Sistem durum tanımları */
#define SYS_STATUS_IDLE              0
#define SYS_STATUS_READY             1
#define SYS_STATUS_RUNNING            2
#define SYS_STATUS_BRAKING            3
#define SYS_STATUS_ERROR              4

/*============================================================================
 * FONKSİYON PROTOTİPLERİ
 *============================================================================*/

/**
 * @brief Optik sensörü başlatır
 * @return 0: Başarılı, 1: Hata
 */
uint8_t Optical_Init(void);

/**
 * @brief Optik sensörü özel pin ile başlatır
 * @param interruptPin Interrupt pini
 * @param interruptMode Interrupt modu (FALLING, RISING, CHANGE)
 * @return 0: Başarılı, 1: Hata
 */
uint8_t Optical_InitWithPin(uint8_t interruptPin, int interruptMode);

/**
 * @brief Interrupt callback - reflektör algılandığında çağrılır
 * @note Bu fonksiyon attachInterrupt() ile bağlanmalı
 */
void Optical_ISR(void);

/**
 * @brief Konum ve hızı hesaplar
 * @note Manuel çağrılmalı (interrupt içinden değil)
 */
void Optical_CalculatePositionVelocity(void);

/**
 * @brief Optik sensör verilerini oku (wrapper)
 * @return Hata kodu (0: Başarılı)
 */
uint16_t Optical_Read(void);

/**
 * @brief Sensörün hazır olup olmadığını kontrol eder
 * @return 1: Hazır, 0: Değil
 */
uint8_t Optical_IsReady(void);

/**
 * @brief Optik sensör debug çıktısı
 */
void Optical_DebugOutput(void);

/**
 * @brief Optik sensör veri yapısını al
 * @return OpticalData_t pointer
 */
OpticalData_t* Optical_GetData(void);

/**
 * @brief Debounce süresini ayarla
 * @param debounce_ms Debounce süresi (ms)
 */
void Optical_SetDebounce(uint32_t debounce_ms);

/**
 * @brief Fren bölgesi kontrolü
 * @return 1: Fren bölgesinde, 0: Değil
 */
uint8_t Optical_IsInBrakeZone(void);

#ifdef __cplusplus
}
#endif

#endif /* OPTICAL_H */

