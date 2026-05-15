/**
 * @file    imu.h
 * @brief   MPU6050 IMU Sensör Sürücüsü (Arduino Framework)
 * @author  Hyperloop Takımı
 * @note    Sadece accelerometer okunur, gyro kapatılmıştır
 * 
 * @details 
 * - Wire (I2C) kütüphanesi kullanılır
 * - Gyro değerleri okunmaz (sadece accel)
 * - DMA kullanılmaz, blocking read
 */

#ifndef IMU_H
#define IMU_H

#include <stdint.h>
#include <Wire.h>

#ifdef __cplusplus
extern "C" {
#endif

/* MPU6050 Register Adresleri */
#define MPU6050_ADDR         0x68    // 7-bit adres (0x68 veya 0x69)
#define MPU6050_ADDR_ALT     0x69    // Alternatif adres (AD0=1)

/* Register adresleri */
#define REG_SMPLRT_DIV       0x19    // Sample rate divider
#define REG_GYRO_CONFIG      0x1B    // Gyro config (kullanılmıyor)
#define REG_ACCEL_CONFIG     0x1C    // Accel config
#define REG_ACCEL_XOUT_H     0x3B    // Accelerometer XOUT_H
#define REG_ACCEL_XOUT_L     0x3C    // Accelerometer XOUT_L
#define REG_ACCEL_YOUT_H     0x3D    // Accelerometer YOUT_H
#define REG_ACCEL_YOUT_L     0x3E    // Accelerometer YOUT_L
#define REG_ACCEL_ZOUT_H     0x3F    // Accelerometer ZOUT_H
#define REG_ACCEL_ZOUT_L     0x40    // Accelerometer ZOUT_L
#define REG_TEMP_OUT_H       0x41    // Temperature OUT_H
#define REG_TEMP_OUT_L       0x42    // Temperature OUT_L
#define REG_PWR_MGMT_1       0x6B    // Power management 1
#define REG_WHO_AM_I         0x75    // WHO_AM_I register

/* Accelerometer scale */
#define ACCEL_FS_2G          0x00    // ±2g
#define ACCEL_FS_4G          0x08    // ±4g
#define ACCEL_FS_8G          0x10    // ±8g
#define ACCEL_FS_16G         0x18    // ±16g

/* Accelerometer scale factor (LSB/g) */
#define ACCEL_SCALE_2G       16384.0f
#define ACCEL_SCALE_4G       8192.0f
#define ACCEL_SCALE_8G       4096.0f
#define ACCEL_SCALE_16G      2048.0f

/* Varsayılan scale (TEKNOFEST için ±8g) */
#define ACCEL_DEFAULT_FS      ACCEL_FS_8G
#define ACCEL_DEFAULT_SCALE  ACCEL_SCALE_8G

/* IMU veri yapısı */
typedef struct {
    float accel_x_g;              // X ekseni ivmesi (g)
    float accel_y_g;              // Y ekseni ivmesi (g)
    float accel_z_g;              // Z ekseni ivmesi (g)
    float temp_c;                 // Sıcaklık (°C)
    uint32_t last_update_time;    // Son güncelleme zamanı (ms)
    uint8_t valid;               // Veri geçerliliği
    uint8_t error_flag;          // Hata bayrağı
} IMU_Data_t;

/* IMU yapılandırma */
typedef struct {
    uint8_t accel_fs;             // Accelerometer full-scale
    float accel_scale;            // Scale factor
    uint8_t sample_rate_div;      // Sample rate divider
} IMU_Config_t;

/* Global IMU verisi */
extern IMU_Data_t IMU_Data;

/**
 * @brief MPU6050 sensörünü başlatır
 * @return 0: Başarılı, 1: Hata (I2C iletişim hatası)
 */
uint8_t IMU_Init(void);

/**
 * @brief IMU sensörünü başlatır (Wire port belirterek)
 * @param wire Wire nesnesi referansı
 * @return 0: Başarılı, 1: Hata
 */
uint8_t IMU_InitWithWire(TwoWire &wire);

/**
 * @brief Accelerometer verilerini okur
 * @return 0: Başarılı, 1: Hata
 */
uint8_t IMU_Read(void);

/**
 * @brief Sensörün çalışır durumda olup olmadığını kontrol eder
 * @return 1: Çalışıyor, 0: Hata
 */
uint8_t IMU_IsReady(void);

/**
 * @brief IMU diagnostik bilgisi
 * @param buffer Buffer pointer
 * @param buffer_size Buffer boyutu
 */
void IMU_Diagnostics(char* buffer, uint32_t buffer_size);

/**
 * @brief IMU kalibrasyonu (offset hesaplama)
 * @param samples Kalibrasyon örnek sayısı
 */
void IMU_Calibrate(uint16_t samples);

/**
 * @brief IMU reset fonksiyonu
 */
void IMU_Reset(void);

#ifdef __cplusplus
}
#endif

#endif /* IMU_H */

