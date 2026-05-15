/**
 * @file    ntc.h
 * @brief   NTC Termistör Sıcaklık Sensör Sürücüsü (Arduino Framework)
 * @author  Hyperloop Takımı
 * @version 1.0.0
 * @date    2024
 * 
 * @note    3x NTC sensörü + ADS1115 I2C ADC modülü kullanılır.
 *          Shared data'ya sıcaklık farkı ve ortalama yazılır.
 * 
 * @details
 * - ADS1115 (16-bit I2C ADC) kullanılır
 * - 3x NTC sensörü (ADC kanalları 0, 1, 2)
 * - Sıcaklık farkı: max - min
 * - Ortalama sıcaklık: (t1 + t2 + t3) / 3
 * - Steinhart-Hart denklemi ile sıcaklık hesaplama
 */

#ifndef NTC_H
#define NTC_H

#include <stdint.h>
#include <Wire.h>

#ifdef __cplusplus
extern "C" {
#endif

/*============================================================================
 * KONSTANTLAR
 *============================================================================*/

/* ADS1115 Adres (varsayılan) */
#define ADS1115_ADDR             0x48    // GND -> 0x48, VDD -> 0x49, SDA -> 0x4A, SCL -> 0x4B

/* ADS1115 Register */
#define ADS1115_REG_CONVERT      0x00    // Conversion register
#define ADS1115_REG_CONFIG       0x01    // Config register
#define ADS1115_REG_LO_THRESH    0x02    // Lo threshold
#define ADS1115_REG_HI_THRESH    0x03    // Hi threshold

/* ADS1115 Config */
#define ADS1115_START_SINGLE     0x8183  // Start single conversion
#define ADS1115_PGA_6P144       0x0000  // ±6.144V
#define ADS1115_PGA_4P096       0x0200  // ±4.096V
#define ADS1115_PGA_2P048       0x0400  // ±2.048V
#define ADS1115_PGA_1P024       0x0600  // ±1.024V
#define ADS1115_PGA_0P512       0x0800  // ±0.512V
#define ADS1115_PGA_0P256       0x0A00  // ±0.256V
#define ADS1115_DR_8SPS         0x0000  // 8 samples/sec
#define ADS1115_DR_16SPS        0x0020  // 16 samples/sec
#define ADS1115_DR_32SPS        0x0040  // 32 samples/sec
#define ADS1115_DR_64SPS        0x0060  // 64 samples/sec
#define ADS1115_DR_128SPS       0x0080  // 128 samples/sec (default)
#define ADS1115_DR_250SPS       0x00A0  // 250 samples/sec
#define ADS1115_DR_475SPS       0x00C0  // 475 samples/sec
#define ADS1115_DR_860SPS       0x00E0  // 860 samples/sec

/* NTC Sensör Konfigürasyonu */
#define NTC_COUNT                3       // 3 adet NTC sensörü
#define NTC_ADS_CHANNEL_1       0       // ADC kanalı 0
#define NTC_ADS_CHANNEL_2       1       // ADC kanalı 1
#define NTC_ADS_CHANNEL_3       2       // ADC kanalı 2

/* NTC Elektriksel Parametreler */
#define NTC_NOMINAL_RESISTANCE  10000.0f   // 10kΩ @ 25°C
#define NTC_BETA                 3950.0f     // Beta değeri
#define NTC_SERIES_RESISTOR     10000.0f    // 10kΩ seri direnç
#define NTC_NOMINAL_TEMP        25.0f       // 25°C

/* Moving Average Filtre */
#define NTC_NUM_SAMPLES          10      // Filtre örnek sayısı

/*============================================================================
 * VERİ YAPILARI
 *============================================================================*/

/* Tek NTC sensör verisi */
typedef struct {
    float temperature_c;             // Sıcaklık (°C)
    float resistance_ohm;              // Ölçülen direnç (Ω)
    float raw_adc_value;               // Ham ADC değeri
    float filtered_temp_c;             // Filtrelenmiş sıcaklık
    uint32_t last_update_time;        // Son güncelleme zamanı (ms)
    uint8_t error_flag;              // Hata bayrağı
} NTC_SensorData_t;

/* Tüm NTC sensörleri için birleşik veri */
typedef struct {
    NTC_SensorData_t sensors[NTC_COUNT];   // 3x sensör
    
    /* Hesaplanmış değerler */
    float temperature_diff_c;         // Sıcaklık farkı (max - min)
    float temperature_avg_c;          // Ortalama sıcaklık
    float max_temp_c;                 // Maksimum sıcaklık
    float min_temp_c;                 // Minimum sıcaklık
    
    /* Genel */
    uint32_t last_update_time;        // Son güncelleme zamanı (ms)
    uint8_t error_flag;              // Genel hata bayrağı
} NTC_AllData_t;

/* NTC yapılandırma */
typedef struct {
    uint8_t ads1115_addr;             // ADS1115 I2C adresi
    uint16_t ads_config;              // ADS1115 config değeri
    float beta;                       // Beta değeri
    float nominal_resistance;         // Nominal direnç
    float series_resistance;          // Seri direnç
    float nominal_temp;               // Nominal sıcaklık
} NTC_Config_t;

/* Global NTC verisi */
extern NTC_AllData_t NTC_AllData;

/*============================================================================
 * FONKSİYON PROTOTİPLERİ
 *============================================================================*/

/**
 * @brief NTC sensör sistemini başlatır (ADS1115)
 * @return 0: Başarılı, 1: Hata (I2C iletişim)
 */
uint8_t NTC_Init(void);

/**
 * @brief NTC sensör sistemini özel config ile başlatır
 * @param config Konfigürasyon yapısı
 * @return 0: Başarılı, 1: Hata
 */
uint8_t NTC_InitConfig(NTC_Config_t* config);

/**
 * @brief Tüm NTC sensörlerini okur
 * @return 0: Başarılı, 1+: Hata kodu
 */
uint16_t NTC_ReadAll(void);

/**
 * @brief Tek kanal oku (ADS1115'den)
 * @param channel ADC kanalı (0-3)
 * @return ADC değeri (16-bit signed)
 */
int16_t NTC_ReadADS1115(uint8_t channel);

/**
 * @brief Direnç değerini ADC'den hesapla
 * @param adc_value ADC değeri
 * @return Direnç (Ω)
 */
float NTC_CalculateResistance(uint16_t adc_value);

/**
 * @brief Sıcaklık değerini hesapla (Beta denklemi)
 * @param resistance_ohm Direnç değeri (Ω)
 * @return Sıcaklık (°C)
 */
float NTC_CalculateTemperature(float resistance_ohm);

/**
 * @brief Moving average filtre uygula
 * @param sensor_idx Sensör indeksi (0-2)
 * @param new_temp Yeni sıcaklık değeri
 * @return Filtrelenmiş sıcaklık
 */
float NTC_ApplyMovingAverage(uint8_t sensor_idx, float new_temp);

/**
 * @brief Sıcaklık farkı ve ortalamayı hesapla
 */
void NTC_CalculateDiffAndAvg(void);

/**
 * @brief Tüm NTC verisini al
 * @return NTC_AllData pointer
 */
NTC_AllData_t* NTC_GetAllData(void);

/**
 * @brief Tek sensör verisini al
 * @param idx Sensör indeksi (0-2)
 * @return NTC_SensorData_t pointer
 */
NTC_SensorData_t* NTC_GetSensorData(uint8_t idx);

/**
 * @brief Sıcaklık limit kontrolü
 * @param temp Sıcaklık değeri
 * @param min_temp Minimum limit
 * @param max_temp Maksimum limit
 * @return 1: Geçerli, 0: Limit dışı
 */
uint8_t NTC_IsValid(float temp, float min_temp, float max_temp);

/**
 * @brief NTC diagnostik çıktısı
 * @param buffer Buffer pointer
 * @param buffer_size Buffer boyutu
 */
void NTC_Diagnostics(char* buffer, uint32_t buffer_size);

/**
 * @brief ADS1115 hazır kontrolü
 * @return 1: Hazır, 0: Hata
 */
uint8_t NTC_ADS1115Ready(void);

#ifdef __cplusplus
}
#endif

#endif /* NTC_H */

