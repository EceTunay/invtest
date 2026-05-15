/**
 * @file    ntc.cpp
 * @brief   NTC Termistör Sıcaklık Sensör Sürücüsü (ESP32 + STM32)
 * @author  Hyperloop Takımı
 * 
 * @details
 * - 3x NTC sensörü + ADS1115 I2C ADC modülü kullanılır
 * - Shared data'ya sıcaklık farkı ve ortalama yazılır
 * - Steinhart-Hart/Beta denklemi ile sıcaklık hesaplama
 * - ESP32 ve STM32 Arduino core destekler
 */

#include "ntc.h"
#include "config.h"
#include <Wire.h>
#include <Arduino.h>

/* Global NTC verisi */
NTC_AllData_t NTC_AllData;
static NTC_Config_t ntc_config;
static uint8_t ntc_initialized = 0;

/* ADS1115 config */
static uint16_t ads_config = ADS1115_PGA_4P096 | ADS1115_DR_128SPS | ADS1115_START_SINGLE;

/* Moving average filtreleri */
static float temp_samples[NTC_COUNT][NTC_NUM_SAMPLES];
static uint8_t sample_index = 0;

/**
 * @brief ADS1115'ye config yaz
 */
static uint8_t ADS_WriteConfig(uint16_t config) {
    Wire.beginTransmission(ADS1115_ADDR);
    Wire.write(ADS1115_REG_CONFIG);
    Wire.write((config >> 8) & 0xFF);
    Wire.write(config & 0xFF);
    return (Wire.endTransmission() == 0) ? 0 : 1;
}

/**
 * @brief ADS1115'dan conversion register oku
 */
static int16_t ADS_ReadConversion(void) {
    Wire.beginTransmission(ADS1115_ADDR);
    Wire.write(ADS1115_REG_CONVERT);
    if (Wire.endTransmission() != 0) return -32768;
    
    Wire.requestFrom(ADS1115_ADDR, (int)2);
    if (Wire.available() < 2) return -32768;
    
    int16_t value = (Wire.read() << 8) | Wire.read();
    return value;
}

/**
 * @brief ADS1115'dan tek kanal oku
 */
int16_t NTC_ReadADS1115(uint8_t channel) {
    /* Mux bits: 4-6 arası (000=A0, 001=A1, 010=A2, 011=A3) */
    uint8_t mux = channel & 0x03;  // 0, 1, 2 için 0, 1, 2
    /* A0=100, A1=101, A2=110, A3=111 */
    uint16_t config = ads_config | ((4 + mux) << 12);
    
    /* Conversion başlat ve bekle */
    ADS_WriteConfig(config);
    
    /* Conversion tamamlanana kadar bekle (~8ms @ 128SPS) */
    delay(10);
    
    /* Değeri oku */
    int16_t value = ADS_ReadConversion();
    
    return value;
}

/**
 * @brief Direnç değerini ADC'den hesapla
 */
float NTC_CalculateResistance(uint16_t adc_value) {
    /* ADS1115: 4.096V reference, 16-bit signed (-32768 to +32767) */
    /* PGA_4P096: 4.096V range, so 1 bit = 4.096V / 32767 = 0.125mV */
    
    float voltage = (float)adc_value * 0.000125f;  // Volt
    
    /* NTC ve seri direnç voltaj bölücü: */
    /* Vout = Vref * Rntc / (Rntc + Rseri) */
    /* Rntc = Vout * Rseri / (Vref - Vout) */
    
    float vref = 4.096f;  // PGA_4P096
    
    if (voltage >= vref) {
        return 1000000.0f;  // Açık devre veya hata
    }
    
    if (voltage <= 0) {
        return 0.0f;  // Kısa devre veya hata
    }
    
    float resistance = voltage * ntc_config.series_resistance / (vref - voltage);
    
    return resistance;
}

/**
 * @brief Sıcaklık değerini hesapla (Beta denklemi)
 */
float NTC_CalculateTemperature(float resistance_ohm) {
    if (resistance_ohm <= 0) return -273.15f;  // Mutlak sıfır
    
    /* Beta denklemi: */
    /* 1/T = 1/T0 + (1/B) * ln(R/R0) */
    
    float t0 = ntc_config.nominal_temp + 273.15f;  // Kelvin
    float r0 = ntc_config.nominal_resistance;
    float beta = ntc_config.beta;
    
    float one_over_t = 1.0f / t0 + (1.0f / beta) * log(resistance_ohm / r0);
    float t_kelvin = 1.0f / one_over_t;
    
    return t_kelvin - 273.15f;  // Celsius
}

/**
 * @brief Moving average filtre uygula
 */
float NTC_ApplyMovingAverage(uint8_t sensor_idx, float new_temp) {
    if (sensor_idx >= NTC_COUNT) return new_temp;
    
    /* Yeni değeri kaydet */
    temp_samples[sensor_idx][sample_index] = new_temp;
    
    /* Ortalama hesapla */
    float sum = 0.0f;
    for (uint8_t i = 0; i < NTC_NUM_SAMPLES; i++) {
        sum += temp_samples[sensor_idx][i];
    }
    
    return sum / NTC_NUM_SAMPLES;
}

/**
 * @brief Sıcaklık farkı ve ortalamayı hesapla
 */
void NTC_CalculateDiffAndAvg(void) {
    float temps[NTC_COUNT];
    
    /* Min ve max bul */
    temps[0] = NTC_AllData.sensors[0].temperature_c;
    temps[1] = NTC_AllData.sensors[1].temperature_c;
    temps[2] = NTC_AllData.sensors[2].temperature_c;
    
    float min_temp = temps[0];
    float max_temp = temps[0];
    float sum = temps[0];
    
    for (uint8_t i = 1; i < NTC_COUNT; i++) {
        if (temps[i] < min_temp) min_temp = temps[i];
        if (temps[i] > max_temp) max_temp = temps[i];
        sum += temps[i];
    }
    
    /* Fark ve ortalama */
    NTC_AllData.max_temp_c = max_temp;
    NTC_AllData.min_temp_c = min_temp;
    NTC_AllData.temperature_diff_c = max_temp - min_temp;
    NTC_AllData.temperature_avg_c = sum / NTC_COUNT;
}

/**
 * @brief NTC sensör sistemini başlatır
 */
uint8_t NTC_Init(void) {
    NTC_Config_t config = {
        .ads1115_addr = ADS1115_ADDR,
        .ads_config = ads_config,
        .beta = NTC_BETA,
        .nominal_resistance = NTC_NOMINAL_RESISTANCE,
        .series_resistance = NTC_SERIES_RESISTOR,
        .nominal_temp = NTC_NOMINAL_TEMP
    };
    return NTC_InitConfig(&config);
}

/**
 * @brief NTC sensör sistemini özel config ile başlatır
 */
uint8_t NTC_InitConfig(NTC_Config_t* config) {
    if (config == NULL) return 1;
    
    /* Wire başlatma (platforma göre değişir) */
#if defined(ESP32)
    /* ESP32: Wire config.h'de başlatıldı (Wire.begin(SDA, SCL)) */
    /* Tekrar begin() çağırmaya gerek yok */
#elif defined(STM32_CORE_VERSION_MAJOR)
    // STM32 Arduino core için Wire.begin() gerekmez
#else
    // Diğer platformlar
    Wire.begin();
#endif
    
    /* Config'i kaydet */
    memcpy(&ntc_config, config, sizeof(NTC_Config_t));
    
    /* Filtreleri sıfırla */
    for (uint8_t i = 0; i < NTC_COUNT; i++) {
        for (uint8_t j = 0; j < NTC_NUM_SAMPLES; j++) {
            temp_samples[i][j] = 25.0f;  // Varsayılan oda sıcaklığı
        }
    }
    sample_index = 0;
    
    /* Sensör verilerini sıfırla */
    for (uint8_t i = 0; i < NTC_COUNT; i++) {
        NTC_AllData.sensors[i].temperature_c = 25.0f;
        NTC_AllData.sensors[i].resistance_ohm = NTC_NOMINAL_RESISTANCE;
        NTC_AllData.sensors[i].raw_adc_value = 0;
        NTC_AllData.sensors[i].filtered_temp_c = 25.0f;
        NTC_AllData.sensors[i].last_update_time = millis();
        NTC_AllData.sensors[i].error_flag = 0;
    }
    
    /* Hesaplanmış değerler */
    NTC_AllData.temperature_diff_c = 0.0f;
    NTC_AllData.temperature_avg_c = 25.0f;
    NTC_AllData.max_temp_c = 25.0f;
    NTC_AllData.min_temp_c = 25.0f;
    NTC_AllData.last_update_time = millis();
    NTC_AllData.error_flag = 0;
    
    /* ADS1115 hazır mı kontrol et */
    if (!NTC_ADS1115Ready()) {
        NTC_AllData.error_flag = 1;
        return 1;
    }
    
    ntc_initialized = 1;
    
    #ifdef DEBUG_MODE
    Serial.println("[NTC] Başlatıldı (ADS1115, 3x NTC)");
    Serial.print("  Beta: ");
    Serial.print(ntc_config.beta);
    Serial.println(" K");
    Serial.print("  Nominal Direnç: ");
    Serial.print(ntc_config.nominal_resistance);
    Serial.println(" Ω");
    Serial.print("  Seri Direnç: ");
    Serial.print(ntc_config.series_resistance);
    Serial.println(" Ω");
    #endif
    
    return 0;
}

/**
 * @brief ADS1115 hazır kontrolü
 */
uint8_t NTC_ADS1115Ready(void) {
    /* ADS1115'ye config yazmayı dene */
    Wire.beginTransmission(ADS1115_ADDR);
    return (Wire.endTransmission() == 0) ? 1 : 0;
}

/**
 * @brief Tüm NTC sensörlerini okur
 */
uint16_t NTC_ReadAll(void) {
    if (!ntc_initialized) return 1;
    
    uint16_t error_count = 0;
    
    /* Kanalları oku */
    for (uint8_t i = 0; i < NTC_COUNT; i++) {
        /* ADC oku */
        int16_t adc_value = NTC_ReadADS1115(i);
        
        if (adc_value == -32768) {
            NTC_AllData.sensors[i].error_flag = 1;
            error_count++;
            continue;
        }
        
        NTC_AllData.sensors[i].raw_adc_value = (float)adc_value;
        
        /* Direnç hesapla */
        float resistance = NTC_CalculateResistance((uint16_t)abs(adc_value));
        NTC_AllData.sensors[i].resistance_ohm = resistance;
        
        /* Sıcaklık hesapla */
        float temperature = NTC_CalculateTemperature(resistance);
        
        /* Limit kontrolü */
        if (!NTC_IsValid(temperature, TEMP_MIN_CELSIUS, TEMP_MAX_CELSIUS)) {
            NTC_AllData.sensors[i].error_flag = 1;
            error_count++;
            continue;
        }
        
        /* Filtre uygula */
        float filtered_temp = NTC_ApplyMovingAverage(i, temperature);
        NTC_AllData.sensors[i].filtered_temp_c = filtered_temp;
        NTC_AllData.sensors[i].temperature_c = filtered_temp;
        NTC_AllData.sensors[i].error_flag = 0;
    }
    
    /* Sample index güncelle */
    sample_index = (sample_index + 1) % NTC_NUM_SAMPLES;
    
    /* Fark ve ortalama hesapla */
    NTC_CalculateDiffAndAvg();
    
    NTC_AllData.last_update_time = millis();
    NTC_AllData.error_flag = (error_count > 0) ? 1 : 0;
    
    #ifdef DEBUG_MODE
    if (error_count == 0) {
        Serial.print("[NTC] Okuma: T1=");
        Serial.print(NTC_AllData.sensors[0].temperature_c, 1);
        Serial.print("°C, T2=");
        Serial.print(NTC_AllData.sensors[1].temperature_c, 1);
        Serial.print("°C, T3=");
        Serial.print(NTC_AllData.sensors[2].temperature_c, 1);
        Serial.print("°C, Ort=");
        Serial.print(NTC_AllData.temperature_avg_c, 1);
        Serial.print("°C, Fark=");
        Serial.print(NTC_AllData.temperature_diff_c, 1);
        Serial.println("°C");
    }
    #endif
    
    return error_count;
}

/**
 * @brief Sıcaklık limit kontrolü
 */
uint8_t NTC_IsValid(float temp, float min_temp, float max_temp) {
    return (temp >= min_temp && temp <= max_temp);
}

/**
 * @brief Tüm NTC verisini al
 */
NTC_AllData_t* NTC_GetAllData(void) {
    return &NTC_AllData;
}

/**
 * @brief Tek sensör verisini al
 */
NTC_SensorData_t* NTC_GetSensorData(uint8_t idx) {
    if (idx >= NTC_COUNT) return NULL;
    return &NTC_AllData.sensors[idx];
}

/**
 * @brief NTC diagnostik çıktısı
 */
void NTC_Diagnostics(char* buffer, uint32_t buffer_size) {
    snprintf(buffer, buffer_size,
        "\r\n=== NTC SICAKLIK DURUMU ===\r\n"
        "Sensör 1: %.2f °C (%.0f Ω)\r\n"
        "Sensör 2: %.2f °C (%.0f Ω)\r\n"
        "Sensör 3: %.2f °C (%.0f Ω)\r\n"
        "Ortalam  : %.2f °C\r\n"
        "Fark    : %.2f °C\r\n"
        "Max     : %.2f °C\r\n"
        "Min     : %.2f °C\r\n"
        "===========================\r\n",
        NTC_AllData.sensors[0].temperature_c,
        NTC_AllData.sensors[0].resistance_ohm,
        NTC_AllData.sensors[1].temperature_c,
        NTC_AllData.sensors[1].resistance_ohm,
        NTC_AllData.sensors[2].temperature_c,
        NTC_AllData.sensors[2].resistance_ohm,
        NTC_AllData.temperature_avg_c,
        NTC_AllData.temperature_diff_c,
        NTC_AllData.max_temp_c,
        NTC_AllData.min_temp_c
    );
}

