/**
 * @file    config.h
 * @brief   Hyperloop Sensör Sistemi - Konfigürasyon Dosyası
 * @author  Hyperloop Takımı
 * @version 1.0.0
 * @date    2024
 * 
 * @details
 * - Hem STM32 Blue Pill hem de ESP32 destekler
 * - Platform tanımı otomatik yapılır
 * - Pin tanımları platforma göre değişir
 * 
 * @note    ESP32: platformio.ini'de -DESP32 define edilir
 *          STM32: platformio.ini'de -DSTM32 define edilir
 */

#ifndef CONFIG_H
#define CONFIG_H

#ifdef __cplusplus
extern "C" {
#endif

/*============================================================================
 * PLATFORM TANIMI (Otomatik)
 *============================================================================*/
#if defined(ESP32)
    #define PLATFORM_ESP32      1
    #define PLATFORM_STM32       0
#elif defined(STM32)
    #define PLATFORM_ESP32      0
    #define PLATFORM_STM32       1
#else
    #define PLATFORM_ESP32      1   // Varsayılan: ESP32
    #define PLATFORM_STM32       0
#endif

/*============================================================================
 * İÇERİK TABLOSU
 *============================================================================
 * 1. Sistem Geneli Ayarlar
 * 2. Pin Tanımları (Platform Bazlı)
 * 3. I2C Konfigürasyonu
 * 4. UART Konfigürasyonu
 * 5. Sensör Özel Parametreleri
 * 6. Kalibrasyon Değerleri
 *============================================================================*/

/*============================================================================
 * 1. SİSTEM GENELİ AYARLAR
 *============================================================================*/
#define SYSTEM_NAME              "Hyperloop Navigation System"
#define SYSTEM_VERSION           "1.0.0"

#if PLATFORM_ESP32
    #define HARDWARE_REVISION    "ESP32 DevKit V1"
#else
    #define HARDWARE_REVISION    "STM32 Blue Pill"
#endif

/* Debug Modu */
#define DEBUG_MODE               1

/* İZLEME PERİYOTLARI */
#define SENSOR_READ_PERIOD_MS    10      // Ana döngü: 100 Hz
#define ENCODER_READ_PERIOD_MS   5       // Encoder: 200 Hz
#define IMU_READ_PERIOD_MS       5       // IMU: 200 Hz
#define OPTICAL_READ_PERIOD_MS   5       // Optical: 200 Hz
#define NTC_READ_PERIOD_MS       20      // NTC: 50 Hz
#define OPTICAL_DEBOUNCE_MS      10      // Optik sensör debounce

/* TIMEOUT DEĞERLERİ */
#define IMU_TIMEOUT_MS           100     // IMU okuma timeout
#define ENCODER_TIMEOUT_MS       50      // Encoder pulse timeout
#define NTC_TIMEOUT_MS           500     // NTC okuma timeout
#define OPTICAL_TIMEOUT_MS       200     // Optical pulse timeout

/*============================================================================
 * 2. PİN TANIMLARI (PLATFORM BAZLI)
 *============================================================================*/

/*--- LED Pinleri ---*/
#if PLATFORM_ESP32
    #define LED_PIN              2       // ESP32 DevKit built-in LED
#else
    #define LED_PIN              PC13    // Blue Pill on-board LED
#endif

/*--- UART Pinleri ---*/
/* ESP32: Serial2 kullanılır (16, 17) */
/* STM32: Serial2 kullanılır (PA2, PA3) */

#if PLATFORM_ESP32
    /* ESP32 UART2 Pinleri */
    #define UART2_TX            17
    #define UART2_RX            16
    #define RS485_DE_PIN        4
    
    /* ESP32 I2C Pinleri */
    #define I2C_SCL_PIN         22
    #define I2C_SDA_PIN         21
    
    /* ESP32 Encoder Pinleri */
    #define ENCODER_PIN_A       25
    #define ENCODER_PIN_B       26
    #define ENCODER_PIN_Z       27
    
    /* ESP32 Optik Sensör Pini */
    #define OPTICAL_INTERRUPT_PIN   32
    
#else
    /* STM32 UART2 Pinleri */
    #define UART2_TX            PA2
    #define UART2_RX            PA3
    #define RS485_DE_PIN        PB11
    
    /* STM32 I2C Pinleri */
    #define I2C_SCL_PIN         PB6
    #define I2C_SDA_PIN         PB7
    
    /* STM32 Encoder Pinleri */
    #define ENCODER_PIN_A       PA6
    #define ENCODER_PIN_B       PA7
    #define ENCODER_PIN_Z       PA8
    
    /* STM32 Optik Sensör Pini */
    #define OPTICAL_INTERRUPT_PIN   PA0
#endif

/*============================================================================
 * 3. I2C KONFİGÜRASYONU */
/*============================================================================*/

/* MPU6050 IMU */
#define MPU6050_ADDR            0x68    // 7-bit adres (AD0=GND)

#if PLATFORM_ESP32
    /* ESP32: Wire (varsayılan) */
    #define MPU6050_WIRE        Wire
#else
    /* STM32: Wire1 (PB6, PB7) */
    #define MPU6050_WIRE        Wire1
#endif

/* ADS1115 ADC (NTC sensörleri için) */
#define ADS1115_ADDR             0x48    // I2C adres (GND'ye bağlı)

#if PLATFORM_ESP32
    #define ADS1115_WIRE        Wire
#else
    #define ADS1115_WIRE        Wire1
#endif

/*============================================================================
 * 4. ENCODER KONFİGÜRASYONU */
/*============================================================================*/
#define ENCODER_PPR             100         // Pulse per revolution (encoder üzerindeki 100P/R)
#define ENCODER_RESOLUTION      (ENCODER_PPR * 4)  // 4x mode
#define ENCODER_WHEEL_DIAMETER_MM     95.5f    // Tekerlek çapı (mm)
#define ENCODER_PULSES_PER_METER  (ENCODER_RESOLUTION / (3.14159f * 0.0955f))

/*============================================================================
 * 5. OPTİK SENSÖR KONFİGÜRASYONU (OMRON E3FA) */
/*============================================================================*/

/* Tünel Geometrisi */
#define TUNNEL_START_ZONE           5.0f    // Başlangıç: 0-5m
#define TUNNEL_MAIN_LENGTH          186.0f  // Ana yarış alanı: 5-191m
#define TUNNEL_TOTAL_LENGTH         208.0f  // Toplam: 208 metre
#define FIRST_REFLECTOR_DIST        5.0f    // İlk reflektör: 5m
#define REFLECTOR_SPACING           4.0f    // Reflektörler arası: 4m

/* Fren ve İşaretçi Bölgeleri */
#define LAST_100M_START_METERS     86.0f   // Son 100m başlangıcı
#define LAST_48M_START_METERS      138.0f  // Son 48m başlangıcı
#define BRAKE_ZONE_START_METERS     124.0f  // Fren bölgesi başlangıcı
#define BRAKE_ZONE_END_METERS       186.0f  // Fren bölgesi sonu

/* Sistem Durumları */
#define SYS_STATUS_IDLE             0
#define SYS_STATUS_READY            1
#define SYS_STATUS_RUNNING          2
#define SYS_STATUS_BRAKING          3
#define SYS_STATUS_ERROR            4

/*============================================================================
 * 6. HIZ VE İVME LİMİTLERİ */
/*============================================================================*/
#define MAX_SPEED_MPS               125.0f  // 450 km/h = 125 m/s
#define WARNING_SPEED_MPS           120.0f  // Uyarı seviyesi
#define ACCEL_LIMIT_MPS2            12.5f   // Maksimum ivme
#define DECEL_LIMIT_MPS2            -15.0f  // Maksimum yavaşlama

/*============================================================================
 * 7. SICAKLIK LİMİTLERİ */
/*============================================================================*/
#define TEMP_MIN_CELSIUS           -10.0f   // Minimum
#define TEMP_MAX_CELSIUS           60.0f    // Maksimum
#define TEMP_CAUTION               45.0f   // Dikkat
#define TEMP_WARNING               50.0f   // Uyarı
#define TEMP_CRITICAL              55.0f   // Kritik

/*============================================================================
 * 8. KALİBRASYON DEĞERLERİ */
/*============================================================================*/

/* IMU Kalibrasyonu */
#define IMU_ACCEL_X_OFFSET          0.0f
#define IMU_ACCEL_Y_OFFSET          0.0f
#define IMU_ACCEL_Z_OFFSET          0.0f

/* Encoder Kalibrasyonu */
#define ENCODER_PULSE_TO_METER      (1.0f / ENCODER_PULSES_PER_METER)

/*============================================================================
 * 9. YARDIMCI MAKROLAR */
/*============================================================================*/

/* Değer sınırlama */
#define CLAMP(value, min, max)      ((value) < (min) ? (min) : ((value) > (max) ? (max) : (value)))

/* Byte birleştirme */
#define BYTE_TO_U16(hi, lo)         ((uint16_t)((hi) << 8 | (lo)))

/* Platform kontrol makroları */
#define IS_ESP32()                  (PLATFORM_ESP32 == 1)
#define IS_STM32()                  (PLATFORM_STM32 == 1)

#ifdef __cplusplus
}
#endif

#endif /* CONFIG_H */

