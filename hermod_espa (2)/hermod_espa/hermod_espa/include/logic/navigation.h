/**
 * @file    navigation.h
 * @brief   Navigation & Sensor Fusion (Arduino Framework)
 * @author  Hyperloop Takımı
 * 
 * @details
 * - Encoder + Optical sensör füzyonu
 * - Hız ve konum hesaplamaları
 * - Simulation fonksiyonları KALDIRILMIŞTIR
 */

#ifndef NAVIGATION_H
#define NAVIGATION_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/*============================================================================
 * KONSTANTLAR
 *============================================================================*/

#define VELOCITY_HISTORY_SIZE         3   // Hareketli ortalama (3 örnek)
#define POSITION_FUSION_THRESHOLD     1.0f // 1 metre
#define POSITION_ERROR_TOLERANCE_M    0.10f // ±10cm

/*============================================================================
 * FONKSİYON PROTOTİPLERİ
 *============================================================================*/

/**
 * @brief Encoder verilerini günceller (hız + konum)
 */
void Navigation_UpdateEncoderData(void);

/**
 * @brief Optical sensör verilerini günceller (hız + konum)
 */
void Navigation_UpdateOpticalData(void);

/**
 * @brief Encoder ve Optical hızlarını fusion eder
 */
void Navigation_FuseVelocity(void);

/**
 * @brief Encoder ve Optical konumlarını fusion eder
 */
void Navigation_FusePosition(void);

/**
 * @brief İvme hesaplar (velocity türevi)
 */
void Navigation_CalculateAcceleration(void);

/**
 * @brief Tüm navigation verilerini günceller
 */
void Navigation_Update(void);

/**
 * @brief Encoder hız doğrulaması
 * @return 0: Geçerli, 1+: Hata kodu
 */
uint8_t Navigation_ValidateEncoderVelocity(void);

/**
 * @brief Optical hız doğrulaması
 * @return 0: Geçerli, 1+: Hata kodu
 */
uint8_t Navigation_ValidateOpticalVelocity(void);

/**
 * @brief Fusion doğrulaması
 * @return 0: Geçerli, 1+: Hata kodu
 */
uint8_t Navigation_ValidateFusion(void);

/**
 * @brief İvme limit kontrolü
 * @return 0: Geçerli, 1+: Hata kodu
 */
uint8_t Navigation_ValidateAcceleration(void);

/**
 * @brief Navigation debug bilgisi
 */
void Navigation_PrintDebugInfo(void);

/**
 * @brief Reflektör sayısından konum hesaplar
 * @param reflector_count Reflektör sayısı
 * @return Konum (metre)
 */
float Navigation_GetPositionFromReflector(uint32_t reflector_count);

/**
 * @brief Maksimum reflektör sayısını döndürür
 * @return Maksimum sayı
 */
uint32_t Navigation_GetMaxReflectorCount(void);

/**
 * @brief Reflektör bilgisi
 * @param reflector_count Reflektör sayısı
 * @param buffer Buffer pointer
 * @param buffer_size Buffer boyutu
 */
void Navigation_GetReflectorInfo(uint32_t reflector_count, char* buffer, uint32_t buffer_size);

#ifdef __cplusplus
}
#endif

#endif /* NAVIGATION_H */

