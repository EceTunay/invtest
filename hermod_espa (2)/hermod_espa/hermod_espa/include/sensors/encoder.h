/**
 * @file    encoder.h
 * @brief   OMRON E6B2 Quadrature Encoder Sürücüsü (Arduino Framework)
 * @author  Hyperloop Takımı
 * @version 1.0.0
 * @date    2024
 * 
 * @note    OMRON E6B2-CWZ3E encoder için sürücü.
 *          5000 PPR, A/B faz çıkışı, Z index desteği.
 * 
 * @details 
 * - digitalRead() kullanarak pin okuma
 * - Interrupt veya polling modu desteklenir
 */

#ifndef ENCODER_H
#define ENCODER_H

#include <stdint.h>
#include <Arduino.h>

#ifdef __cplusplus
extern "C" {
#endif

/*============================================================================
 * KONSTANTLAR
 *============================================================================*/

/* Encoder çözünürlük seçenekleri */
typedef enum {
    ENCODER_RES_1X = 1,    // Tek kanal okuma
    ENCODER_RES_2X = 2,    // A ve B kanal okuma (edge detection)
    ENCODER_RES_4X = 4,    // Tam quadrature (4x) çözünürlük
} EncoderResolution_t;

/* Encoder yön tanımları */
typedef enum {
    ENCODER_DIR_CW = 0,    // Saat yönü
    ENCODER_DIR_CCW = 1,   // Saat yönü tersi
    ENCODER_DIR_UNKNOWN = 2,
} EncoderDirection_t;

/* Encoder veri yapısı */
typedef struct {
    int32_t raw_pulse_count;        // Ham pulse sayısı
    int32_t pulse_count;             // Toplam pulse sayısı
    int32_t prev_pulse_count;        // Önceki pulse sayısı (hız hesabı için)
    int32_t revolution_count;        // Tam tur sayısı
    uint8_t raw_pin_a;              // A kanalı durumu
    uint8_t raw_pin_b;              // B kanalı durumu
    uint8_t last_pin_a;             // Önceki A durumu
    uint8_t last_pin_b;             // Önceki B durumu
    EncoderDirection_t direction;    // Son yön
    float position_m;                // Konum (metre)
    float velocity_mps;              // Hız (m/s)
    uint32_t last_update_time;       // Son güncelleme zamanı (ms)
    uint8_t error_flag;             // Hata bayrağı
    uint8_t connected;              // Sensör bağlı mı?
} EncoderData_t;

/* Encoder yapılandırma */
typedef struct {
    uint8_t pin_a;                  // A fazı pini
    uint8_t pin_b;                  // B fazı pini
    uint8_t pin_z;                  // Z index pini (opsiyonel, 255 = yok)
    EncoderResolution_t resolution;  // Çözünürlük modu
    float pulses_per_meter;         // Metre başına pulse
    float gear_ratio;               // Dişli oranı (opsiyonel)
    int32_t home_position;          // Sıfır noktası offset'i
    uint32_t timeout_ms;            // Timeout değeri
    uint8_t use_interrupt;          // Interrupt modu kullan
} Encoder_Config_t;

/*============================================================================
 * FONKSİYON PROTOTİPLERİ
 *============================================================================*/

/**
 * @brief Encoder'ı varsayılan pinlerle başlatır
 * @return 0: Başarılı, 1: Hata
 */
uint8_t Encoder_Init(void);

/**
 * @brief Encoder'ı özel pinlerle başlatır
 * @param config Encoder yapılandırması
 * @return 0: Başarılı, 1: Hata
 */
uint8_t Encoder_InitConfig(Encoder_Config_t* config);

/**
 * @brief Encoder değerini okur ve günceller (polling)
 * @return Hata kodu (0: Başarılı)
 */
uint16_t Encoder_Read(void);

/**
 * @brief Encoder sıfırlama (home position)
 */
void Encoder_Reset(void);

/**
 * @brief Anlık hız hesabı
 * @param dt Zaman farkı (saniye)
 * @return Hız (m/s)
 */
float Encoder_CalculateVelocity(float dt);

/**
 * @brief Konum hesabı
 * @return Konum (metre)
 */
float Encoder_CalculatePosition(void);

/**
 * @brief Encoder verisini al
 * @return Encoder veri yapısı pointeri
 */
EncoderData_t* Encoder_GetData(void);

/**
 * @brief Encoder sensör kontrolü (bağlı mı?)
 * @return 1: Bağlı, 0: Bağlı değil
 */
uint8_t Encoder_IsConnected(void);

/**
 * @brief Quadrature decoding ile yön tespiti
 * @param curr_a A kanalı mevcut durumu
 * @param curr_b B kanalı mevcut durumu
 * @param prev_a A kanalı önceki durumu
 * @param prev_b B kanalı önceki durumu
 * @return Yön (CW, CCW, UNKNOWN)
 */
EncoderDirection_t Encoder_DetectDirection(uint8_t curr_a, uint8_t curr_b,
                                            uint8_t prev_a, uint8_t prev_b);

/**
 * @brief RPM'den m/s'ye çevirme
 * @param rpm RPM değeri
 * @param wheel_circumference_m Tekerlek çevresi (metre)
 * @return Hız (m/s)
 */
float Encoder_RpmToMps(float rpm, float wheel_circumference_m);

/**
 * @brief Encoder diagnostik çıktısı
 * @param buffer Buffer pointer
 * @param buffer_size Buffer boyutu
 */
void Encoder_Diagnostics(char* buffer, uint32_t buffer_size);

/**
 * @brief Encoder interrupt handler (A kanalı için)
 * @note Kullanıcı attachInterrupt() ile bu fonksiyonu bağlamalı
 */
void Encoder_ISR_A(void);

/**
 * @brief Encoder interrupt handler (B kanalı için)
 * @note Kullanıcı attachInterrupt() ile bu fonksiyonu bağlamalı
 */
void Encoder_ISR_B(void);

#ifdef __cplusplus
}
#endif

#endif /* ENCODER_H */

