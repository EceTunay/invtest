/**
 * @file    encoder.cpp
 * @brief   OMRON E6B2 Quadrature Encoder Sürücüsü (ESP32 + STM32)
 * @author  Hyperloop Takımı
 * 
 * @details 
 * - digitalRead() kullanarak pin okuma
 * - Interrupt veya polling modu desteklenir
 * - Quadrature decoding ile yön tespiti
 * - ESP32 ve STM32 Arduino core destekler
 */

#include "encoder.h"
#include "config.h"
#include <Arduino.h>

/* Global encoder verisi */
EncoderData_t Encoder_Data;
static Encoder_Config_t encoder_config;
static uint8_t encoder_initialized = 0;

/* Interrupt modu için callback */
static void (*encoder_isr_a_callback)(void) = NULL;
static void (*encoder_isr_b_callback)(void) = NULL;

/**
 * @brief Encoder'ı varsayılan pinlerle başlatır
 */
uint8_t Encoder_Init(void) {
    Encoder_Config_t config = {
        .pin_a = ENCODER_PIN_A,
        .pin_b = ENCODER_PIN_B,
        .pin_z = ENCODER_PIN_Z,
        .resolution = ENCODER_RES_4X,
        .pulses_per_meter = ENCODER_PULSES_PER_METER,
        .gear_ratio = 1.0f,
        .home_position = 0,
        .timeout_ms = ENCODER_TIMEOUT_MS,
        .use_interrupt = 0
    };
    return Encoder_InitConfig(&config);
}

/**
 * @brief Encoder'ı özel pinlerle başlatır
 */
uint8_t Encoder_InitConfig(Encoder_Config_t* config) {
    if (config == NULL) return 1;
    
    /* Config'i kaydet */
    memcpy(&encoder_config, config, sizeof(Encoder_Config_t));
    
    /* Pinleri input olarak ayarla */
    pinMode(encoder_config.pin_a, INPUT_PULLUP);
    pinMode(encoder_config.pin_b, INPUT_PULLUP);
    
    if (encoder_config.pin_z < 255) {
        pinMode(encoder_config.pin_z, INPUT_PULLUP);
    }
    
    /* Encoder verisini sıfırla */
    Encoder_Data.pulse_count = 0;
    Encoder_Data.prev_pulse_count = 0;
    Encoder_Data.revolution_count = 0;
    Encoder_Data.direction = ENCODER_DIR_UNKNOWN;
    Encoder_Data.position_m = 0.0f;
    Encoder_Data.velocity_mps = 0.0f;
    Encoder_Data.last_update_time = millis();
    Encoder_Data.error_flag = 0;
    Encoder_Data.connected = 1;
    
    /* İlk okuma */
    Encoder_Data.raw_pin_a = digitalRead(encoder_config.pin_a);
    Encoder_Data.raw_pin_b = digitalRead(encoder_config.pin_b);
    Encoder_Data.last_pin_a = Encoder_Data.raw_pin_a;
    Encoder_Data.last_pin_b = Encoder_Data.raw_pin_b;
    
    encoder_initialized = 1;
    
    #ifdef DEBUG_MODE
    Serial.print("[ENCODER] Başlatıldı (A: Pin");
    Serial.print(encoder_config.pin_a);
    Serial.print(", B: Pin");
    Serial.print(encoder_config.pin_b);
    Serial.print(", ");
    Serial.print(encoder_config.resolution);
    Serial.println("x çözünürlük)");
    #endif
    
    return 0;
}

/**
 * @brief Encoder değerini okur (polling)
 */
uint16_t Encoder_Read(void) {
    if (!encoder_initialized) return 1;
    
    uint32_t current_time = millis();
    uint8_t curr_a, curr_b;
    int32_t delta_pulses;
    
    /* Pinleri oku */
    curr_a = digitalRead(encoder_config.pin_a);
    curr_b = digitalRead(encoder_config.pin_b);
    
    /* Raw değerleri kaydet */
    Encoder_Data.raw_pin_a = curr_a;
    Encoder_Data.raw_pin_b = curr_b;
    
    /* Polling quadrature decoding (state-machine) */
    /*
     * A/B durumunu 2-bit state olarak alıp 00->01->11->10->00 döngüsüne göre
     * pulse hesabı yapıyoruz. Bu, sadece "hangi kanal değişti" yerine
     * geçiş tablosuyla çalıştığı için polling'de daha dayanıklıdır.
     */

    uint8_t prev_a = Encoder_Data.last_pin_a;
    uint8_t prev_b = Encoder_Data.last_pin_b;

    uint8_t prev_state = (prev_a << 1) | (prev_b & 0x01);
    uint8_t curr_state = (curr_a << 1) | (curr_b & 0x01);

    // Geçiş tablosu: 00,01,10,11 -> index 0..3
    // CW: 00->01->11->10->00
    // CCW: 00->10->11->01->00
    // Bu tablonun mantığı: komşu tek-adım geçişlerde +1/-1, diğerlerinde 0.
    static const int8_t transition_table[4][4] = {
        /* from 0(00) */ { 0, +1, -1, 0 },
        /* from 1(01) */ { -1, 0, 0, +1 },
        /* from 2(10) */ { +1, 0, 0, -1 },
        /* from 3(11) */ { 0, -1, +1, 0 }
    };

    delta_pulses = transition_table[prev_state][curr_state];

    if (delta_pulses > 0) {
        Encoder_Data.direction = ENCODER_DIR_CW;
    } else if (delta_pulses < 0) {
        Encoder_Data.direction = ENCODER_DIR_CCW;
    } else {
        Encoder_Data.direction = ENCODER_DIR_UNKNOWN;
    }

    Encoder_Data.pulse_count += delta_pulses;

    /* Toplam devir sayısını güncelle */
    {
        int32_t counts_per_rev = (int32_t)encoder_config.resolution * ENCODER_PPR;
        if (counts_per_rev > 0) {
            Encoder_Data.revolution_count = Encoder_Data.pulse_count / counts_per_rev;
        }
    }

    /* Önceki değerleri güncelle */
    Encoder_Data.last_pin_a = curr_a;
    Encoder_Data.last_pin_b = curr_b;
    
    /* Timeout kontrolü */
    if (current_time - Encoder_Data.last_update_time > encoder_config.timeout_ms) {
        Encoder_Data.error_flag = 1;
        return 1;  // Timeout
    }
    
    Encoder_Data.error_flag = 0;
    Encoder_Data.last_update_time = current_time;
    
    return 0;
}

/**
 * @brief Encoder sıfırlama (home position)
 */
void Encoder_Reset(void) {
    if (!encoder_initialized) return;
    
    Encoder_Data.pulse_count = 0;
    Encoder_Data.revolution_count = 0;
    Encoder_Data.position_m = 0.0f;
    Encoder_Data.velocity_mps = 0.0f;
    Encoder_Data.direction = ENCODER_DIR_UNKNOWN;
    
    #ifdef DEBUG_MODE
    Serial.println("[ENCODER] Sıfırlandı");
    #endif
}

/**
 * @brief Quadrature decoding ile yön tespiti
 */
EncoderDirection_t Encoder_DetectDirection(uint8_t curr_a, uint8_t curr_b,
                                           uint8_t prev_a, uint8_t prev_b) {
    /* Quadrature encoding tablosu:
     * A B | Next A Next B | Direction
     * 0 0 | 0         1     | CW
     * 0 0 | 1         0     | CCW
     * 0 1 | 1         1     | CW
     * 0 1 | 0         0     | CCW
     * 1 1 | 0         0     | CW
     * 1 1 | 1         1     | CCW
     * 1 0 | 1         1     | CW
     * 1 0 | 0         0     | CCW
     */
    
    if (curr_a != prev_a) {
        /* A kanalı değişti */
        if (curr_b == prev_a) {
            return ENCODER_DIR_CW;
        } else {
            return ENCODER_DIR_CCW;
        }
    } else if (curr_b != prev_b) {
        /* B kanalı değişti */
        if (curr_a == prev_b) {
            return ENCODER_DIR_CCW;
        } else {
            return ENCODER_DIR_CW;
        }
    }
    
    return ENCODER_DIR_UNKNOWN;
}

/**
 * @brief Anlık hız hesabı
 */
float Encoder_CalculateVelocity(float dt) {
    if (!encoder_initialized || dt <= 0.0f) return 0.0f;
    
    int32_t delta_pulses = Encoder_Data.pulse_count - Encoder_Data.prev_pulse_count;
    
    /* Hız hesabı: pulse/saniye -> m/s */
    float velocity = (delta_pulses * encoder_config.gear_ratio) / 
                     (encoder_config.pulses_per_meter * dt);
    
    /* Önceki değeri güncelle */
    Encoder_Data.prev_pulse_count = Encoder_Data.pulse_count;
    
    /* Aşırı yüksek değerleri filtrele (noise) */
    if (fabsf(velocity) > 500.0f) {
        velocity = Encoder_Data.velocity_mps;
    }
    
    Encoder_Data.velocity_mps = velocity;
    
    return velocity;
}

/**
 * @brief Konum hesabı
 */
float Encoder_CalculatePosition(void) {
    if (!encoder_initialized) return 0.0f;
    
    /* Konum hesabı: pulse -> metre */
    float position = (Encoder_Data.pulse_count - encoder_config.home_position) / 
                     encoder_config.pulses_per_meter;
    
    /* Negatif değerleri sıfırla */
    if (position < 0.0f) {
        position = 0.0f;
    }
    
    Encoder_Data.position_m = position;
    
    return position;
}

/**
 * @brief Encoder verisini al
 */
EncoderData_t* Encoder_GetData(void) {
    return &Encoder_Data;
}

/**
 * @brief Encoder sensör kontrolü (bağlı mı?)
 */
uint8_t Encoder_IsConnected(void) {
    if (!encoder_initialized) return 0;
    
    /* Pin okuma testi - floating değilse sensör bağlı olabilir */
    uint8_t pin_a = digitalRead(encoder_config.pin_a);
    uint8_t pin_b = digitalRead(encoder_config.pin_b);
    
    return 1;  // İlk test için hep bağlı varsay
}

/**
 * @brief RPM'den m/s'ye çevirme
 */
float Encoder_RpmToMps(float rpm, float wheel_circumference_m) {
    return (rpm * wheel_circumference_m) / 60.0f;
}

/**
 * @brief Encoder interrupt handler (A kanalı için)
 */
void Encoder_ISR_A(void) {
    if (encoder_isr_a_callback != NULL) {
        encoder_isr_a_callback();
    }
}

/**
 * @brief Encoder interrupt handler (B kanalı için)
 */
void Encoder_ISR_B(void) {
    if (encoder_isr_b_callback != NULL) {
        encoder_isr_b_callback();
    }
}

/**
 * @brief Encoder diagnostik çıktısı
 */
void Encoder_Diagnostics(char* buffer, uint32_t buffer_size) {
    if (!encoder_initialized) {
        snprintf(buffer, buffer_size, "Encoder başlatılmamış\r\n");
        return;
    }
    
    snprintf(buffer, buffer_size,
        "\r\n=== ENCODER DURUMU ===\r\n"
        "Pulse Sayısı: %ld\r\n"
        "Devir Sayısı: %ld\r\n"
        "Yön: %s\r\n"
        "Konum: %.4f m\r\n"
        "Hız: %.4f m/s\r\n"
        "Son Güncelleme: %lu ms\r\n"
        "Hata Bayrağı: %d\r\n"
        "========================\r\n",
        Encoder_Data.pulse_count,
        Encoder_Data.revolution_count,
        (Encoder_Data.direction == ENCODER_DIR_CW) ? "CW" : 
        (Encoder_Data.direction == ENCODER_DIR_CCW) ? "CCW" : "Bilinmiyor",
        Encoder_Data.position_m,
        Encoder_Data.velocity_mps,
        Encoder_Data.last_update_time,
        Encoder_Data.error_flag
    );
}

