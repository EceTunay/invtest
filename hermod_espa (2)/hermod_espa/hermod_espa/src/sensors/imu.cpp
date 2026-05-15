/**
 * @file    imu.cpp
 * @brief   MPU6050 IMU Sensör Sürücüsü (ESP32 + STM32)
 * @author  Hyperloop Takımı
 * @note    Sadece accelerometer okunur, gyro kapatılmıştır
 * 
 * @details 
 * - Wire (I2C) kütüphanesi kullanılır
 * - Gyro değerleri okunmaz (sadece accel)
 * - ESP32 ve STM32 Arduino core destekler
 */

#include "imu.h"
#include "config.h"
#include <Wire.h>
#include <Arduino.h>

/* Global IMU verisi */
IMU_Data_t IMU_Data;
static IMU_Config_t imu_config;
static TwoWire* imu_wire = NULL;
static uint8_t imu_initialized = 0;

/* Kalibrasyon değişkenleri */
static float accel_offset[3] = {0.0f, 0.0f, 0.0f};
static uint8_t imu_calibrated = 0;

/**
 * @brief MPU6050'ye register yaz
 */
static uint8_t IMU_WriteRegister(uint8_t reg, uint8_t data) {
    if (imu_wire == NULL) return 1;
    
    imu_wire->beginTransmission(MPU6050_ADDR);
    imu_wire->write(reg);
    imu_wire->write(data);
    return (imu_wire->endTransmission() == 0) ? 0 : 1;
}

/**
 * @brief MPU6050'den register oku
 */
static uint8_t IMU_ReadRegister(uint8_t reg, uint8_t *data) {
    if (imu_wire == NULL) return 1;
    
    imu_wire->beginTransmission(MPU6050_ADDR);
    imu_wire->write(reg);
    if (imu_wire->endTransmission() != 0) return 1;
    
    if (imu_wire->requestFrom((int)MPU6050_ADDR, (int)1) != 1) return 1;
    *data = imu_wire->read();
    return 0;
}

/**
 * @brief MPU6050'den multi-byte oku
 */
static uint8_t IMU_ReadRegisters(uint8_t reg, uint8_t *data, uint8_t count) {
    if (imu_wire == NULL) return 1;
    
    imu_wire->beginTransmission(MPU6050_ADDR);
    imu_wire->write(reg);
    if (imu_wire->endTransmission() != 0) return 1;
    
    if (imu_wire->requestFrom((int)MPU6050_ADDR, (int)count) != count) return 1;
    
    for (uint8_t i = 0; i < count; i++) {
        data[i] = imu_wire->read();
    }
    return 0;
}

/**
 * @brief MPU6050 sensörünü başlatır
 * @note Varsayılan Wire port kullanılır
 */
uint8_t IMU_Init(void) {
    return IMU_InitWithWire(Wire);
}

/**
 * @brief MPU6050 sensörünü başlatır (Wire port belirterek)
 */
uint8_t IMU_InitWithWire(TwoWire &wire) {
    uint8_t who_am_i;
    
    /* Wire'ı kaydet */
    imu_wire = &wire;
    
    /* Wire başlatma (platforma göre değişir) */
#if defined(ESP32)
    /* ESP32: Wire config.h'de başlatıldı (Wire.begin(SDA, SCL)) */
    /* Tekrar begin() çağırmaya gerek yok */
#elif defined(STM32_CORE_VERSION_MAJOR)
    // STM32 Arduino core için Wire.begin() gerekmez
#else
    // Diğer platformlar (SparkFun, vb.)
    wire.begin();
#endif
    
    /* WHO_AM_I kontrolü */
    if (IMU_ReadRegister(REG_WHO_AM_I, &who_am_i) != 0) {
        IMU_Data.valid = 0;
        IMU_Data.error_flag = 1;
        return 1;
    }
    
    if (who_am_i != 0x68 && who_am_i != 0x69) {
        #ifdef DEBUG_MODE
        Serial.print("[IMU] HATA: Beklenmeyen ID (0x");
        Serial.print(who_am_i, HEX);
        Serial.println(")");
        #endif
        IMU_Data.valid = 0;
        IMU_Data.error_flag = 1;
        return 1;
    }
    
    /* Sensörü uyandır ve yapılandır */
    IMU_WriteRegister(REG_PWR_MGMT_1, 0x00);  // Wake up, use internal oscillator
    
    /* Örnekleme hızı: 1kHz / (1 + 7) = 125Hz */
    IMU_WriteRegister(REG_SMPLRT_DIV, 0x07);
    
    /* Accelerometer: ±8g */
    IMU_WriteRegister(REG_ACCEL_CONFIG, ACCEL_DEFAULT_FS);
    
    /* Gyro config yazma (kullanılmıyor ama init'te yazalım) */
    IMU_WriteRegister(REG_GYRO_CONFIG, 0x00);
    
    /* Varsayılan config */
    imu_config.accel_fs = ACCEL_DEFAULT_FS;
    imu_config.accel_scale = ACCEL_DEFAULT_SCALE;
    imu_config.sample_rate_div = 7;
    
    /* Global veriyi sıfırla */
    IMU_Data.accel_x_g = 0.0f;
    IMU_Data.accel_y_g = 0.0f;
    IMU_Data.accel_z_g = 0.0f;
    IMU_Data.temp_c = 25.0f;
    IMU_Data.valid = 1;
    IMU_Data.error_flag = 0;
    IMU_Data.last_update_time = millis();
    
    imu_initialized = 1;
    
    #ifdef DEBUG_MODE
    Serial.print("[IMU] MPU6050 başlatıldı (ID: 0x");
    Serial.print(who_am_i, HEX);
    Serial.print(", ±");
    Serial.print((imu_config.accel_fs == ACCEL_FS_2G) ? 2 :
                 (imu_config.accel_fs == ACCEL_FS_4G) ? 4 :
                 (imu_config.accel_fs == ACCEL_FS_8G) ? 8 : 16);
    Serial.println("g)");
    #endif
    
    return 0;
}

/**
 * @brief Accelerometer verilerini okur
 */
uint8_t IMU_Read(void) {
    uint8_t data[8];
    int16_t raw_ax, raw_ay, raw_az;
    int16_t raw_temp;
    
    if (!imu_initialized) return 1;
    
    /* Accelerometer + Temperature oku */
    if (IMU_ReadRegisters(REG_ACCEL_XOUT_H, data, 8) != 0) {
        IMU_Data.valid = 0;
        IMU_Data.error_flag = 1;
        return 1;
    }
    
    /* Byte swap ve birleştir */
    raw_ax = (int16_t)(data[0] << 8 | data[1]);
    raw_ay = (int16_t)(data[2] << 8 | data[3]);
    raw_az = (int16_t)(data[4] << 8 | data[5]);
    raw_temp = (int16_t)(data[6] << 8 | data[7]);
    
    /* Kalibrasyon uygula */
    if (imu_calibrated) {
        raw_ax -= (int16_t)(accel_offset[0] * imu_config.accel_scale);
        raw_ay -= (int16_t)(accel_offset[1] * imu_config.accel_scale);
        raw_az -= (int16_t)(accel_offset[2] * imu_config.accel_scale);
    }
    
    /* g cinsinden hesapla */
    IMU_Data.accel_x_g = (float)raw_ax / imu_config.accel_scale;
    IMU_Data.accel_y_g = (float)raw_ay / imu_config.accel_scale;
    IMU_Data.accel_z_g = (float)raw_az / imu_config.accel_scale;
    
    /* Sıcaklık: T = raw_temp/340 + 36.53 */
    IMU_Data.temp_c = (float)raw_temp / 340.0f + 36.53f;
    
    /* Zaman damgası ve valid */
    IMU_Data.last_update_time = millis();
    IMU_Data.valid = 1;
    IMU_Data.error_flag = 0;
    
    return 0;
}

/**
 * @brief Sensörün çalışır durumda olup olmadığını kontrol eder
 */
uint8_t IMU_IsReady(void) {
    if (!imu_initialized) return 0;
    
    /* Timeout kontrolü */
    uint32_t elapsed = millis() - IMU_Data.last_update_time;
    if (elapsed > IMU_TIMEOUT_MS) {
        IMU_Data.valid = 0;
        return 0;
    }
    
    return IMU_Data.valid;
}

/**
 * @brief IMU kalibrasyonu (offset hesaplama)
 */
void IMU_Calibrate(uint16_t samples) {
    if (!imu_initialized || samples == 0) return;
    
    float accel_sum[3] = {0.0f, 0.0f, 0.0f};
    
    #ifdef DEBUG_MODE
    Serial.print("[IMU] Kalibrasyon başladı (");
    Serial.print(samples);
    Serial.println(" örnek)...");
    #endif
    
    for (uint16_t i = 0; i < samples; i++) {
        IMU_Read();
        accel_sum[0] += IMU_Data.accel_x_g;
        accel_sum[1] += IMU_Data.accel_y_g;
        accel_sum[2] += IMU_Data.accel_z_g;
        delay(5);  // 200Hz
    }
    
    /* Offset hesapla (Z ekseninde 1g yerçekimi var) */
    accel_offset[0] = accel_sum[0] / samples;
    accel_offset[1] = accel_sum[1] / samples;
    accel_offset[2] = (accel_sum[2] / samples) - 1.0f;
    
    imu_calibrated = 1;
    
    #ifdef DEBUG_MODE
    Serial.println("[IMU] Kalibrasyon tamamlandı!");
    Serial.print("  Offset X: ");
    Serial.print(accel_offset[0], 4);
    Serial.println(" g");
    Serial.print("  Offset Y: ");
    Serial.print(accel_offset[1], 4);
    Serial.println(" g");
    Serial.print("  Offset Z: ");
    Serial.print(accel_offset[2], 4);
    Serial.println(" g");
    #endif
}

/**
 * @brief IMU reset fonksiyonu
 */
void IMU_Reset(void) {
    IMU_WriteRegister(REG_PWR_MGMT_1, 0x80);  // Device reset
    delay(100);
    imu_initialized = 0;
    IMU_Data.valid = 0;
}

/**
 * @brief IMU diagnostik bilgisi
 */
void IMU_Diagnostics(char* buffer, uint32_t buffer_size) {
    snprintf(buffer, buffer_size,
        "\r\n=== IMU (MPU6050) DURUMU ===\r\n"
        "İlk Değer: %s\r\n"
        "Kalibre: %s\r\n"
        "Geçerli: %s\r\n"
        "İvme X: %.4f g\r\n"
        "İvme Y: %.4f g\r\n"
        "İvme Z: %.4f g\r\n"
        "Sıcaklık: %.2f °C\r\n"
        "Son Güncelleme: %lu ms\r\n"
        "===========================\r\n",
        imu_initialized ? "Evet" : "Hayır",
        imu_calibrated ? "Evet" : "Hayır",
        IMU_Data.valid ? "Evet" : "Hayır",
        IMU_Data.accel_x_g,
        IMU_Data.accel_y_g,
        IMU_Data.accel_z_g,
        IMU_Data.temp_c,
        IMU_Data.last_update_time
    );
}

