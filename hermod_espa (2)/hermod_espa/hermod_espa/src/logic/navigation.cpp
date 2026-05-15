/**
 * @file    navigation.cpp
 * @brief   Navigation & Sensor Fusion (Arduino Framework)
 * @author  Hyperloop Takımı
 * 
 * @details
 * - Encoder + Optical sensör füzyonu
 * - Hız ve konum hesaplamaları
 */

#include "../include/logic/navigation.h"
#include "../include/logic/shared_data.h"
#include "../include/config.h"
#include <math.h>
#include <Arduino.h>

/*============================================================================
 * STATIC DEĞİŞKENLER
 *============================================================================*/
static struct {
    int32_t last_pulse_count;
    uint32_t last_time_ms;
    float velocity_history[VELOCITY_HISTORY_SIZE];
    uint8_t velocity_index;
} encoder_state = {0};

static struct {
    uint32_t last_reflector_count;
    uint32_t last_reflector_time_ms;
    float velocity_history[VELOCITY_HISTORY_SIZE];
    uint8_t velocity_index;
} optical_state = {0};

/* Reflektör pozisyon tablosu */
static const float REFLECTOR_POSITIONS[] = {
    5.0f, 9.0f, 13.0f, 17.0f, 21.0f, 25.0f, 29.0f, 33.0f, 37.0f, 41.0f,
    45.0f, 49.0f, 53.0f, 57.0f, 61.0f, 65.0f, 69.0f, 73.0f, 77.0f, 81.0f, 85.0f,
    86.0f, 86.05f, 86.10f, 86.15f, 86.20f, 86.25f, 86.30f, 86.35f, 86.40f, 86.45f,
    86.50f, 86.55f, 86.60f, 86.65f, 86.70f, 86.75f, 86.80f, 86.85f, 86.90f, 86.95f,
    90.0f, 94.0f, 98.0f, 102.0f, 106.0f, 110.0f, 114.0f, 118.0f, 122.0f, 126.0f, 130.0f,
    138.0f, 138.05f, 138.10f, 138.15f, 138.20f, 138.25f, 138.30f, 138.35f, 138.40f, 138.45f,
    142.0f, 146.0f, 150.0f, 154.0f, 158.0f, 162.0f, 166.0f, 170.0f, 174.0f, 178.0f, 182.0f, 186.0f
};
#define REFLECTOR_COUNT_MAX (sizeof(REFLECTOR_POSITIONS) / sizeof(REFLECTOR_POSITIONS[0]))

/*============================================================================
 * YARDIMCI FONKSİYONLAR
 *============================================================================*/

/**
 * @brief Quadrature decoding ile yön tespiti
 */
static int8_t Navigation_DetectEncoderDirection(
    uint8_t pin_a, uint8_t pin_b, 
    uint8_t last_pin_a, uint8_t last_pin_b)
{
    if (pin_a != last_pin_a) {
        if (pin_b == last_pin_a) return 1;  // CW
        else return -1;  // CCW
    }
    return 0;
}

/**
 * @brief Hareketli ortalama filtresi
 */
static float Navigation_MovingAverage(float* history, uint8_t* index, uint8_t size, float new_value) {
    history[*index] = new_value;
    *index = (*index + 1) % size;
    
    float sum = 0.0f;
    for (uint8_t i = 0; i < size; i++) {
        sum += history[i];
    }
    return sum / size;
}

/*============================================================================
 * ENCODER NAVIGATION
 *============================================================================*/

void Navigation_UpdateEncoderData(void) {
    uint32_t now_ms = millis();
    int32_t current_pulse_count = VehicleState.encoder.pulse_count;
    
    /* Yön tespiti */
    int8_t direction = Navigation_DetectEncoderDirection(
        VehicleState.encoder.raw_pin_a,
        VehicleState.encoder.raw_pin_b,
        VehicleState.encoder.last_pin_a,
        VehicleState.encoder.last_pin_b
    );
    
    /* Hız hesabı */
    uint32_t delta_time_ms = now_ms - encoder_state.last_time_ms;
    
    if (delta_time_ms > 0) {
        int32_t pulse_delta = current_pulse_count - encoder_state.last_pulse_count;
        float velocity = (float)pulse_delta / (float)delta_time_ms * 1000.0f / ENCODER_PULSES_PER_METER;
        
        /* Noise filter */
        if (fabsf(velocity) > 500.0f) {
            velocity = VehicleState.encoder.velocity_mps;
        }
        
        VehicleState.encoder.velocity_mps = Navigation_MovingAverage(
            encoder_state.velocity_history, 
            &encoder_state.velocity_index,
            VELOCITY_HISTORY_SIZE,
            velocity
        );
    }
    
    /* Konum hesabı */
    VehicleState.encoder.position_m = (float)current_pulse_count / ENCODER_PULSES_PER_METER;
    
    encoder_state.last_pulse_count = current_pulse_count;
    encoder_state.last_time_ms = now_ms;
}

/*============================================================================
 * OPTICAL NAVIGATION
 *============================================================================*/

void Navigation_UpdateOpticalData(void) {
    uint32_t now_ms = millis();
    uint32_t reflector_count = VehicleState.optical.reflector_count;
    
    /* Konum hesabı */
    float optical_position = Navigation_GetPositionFromReflector(reflector_count);
    VehicleState.optical.position_m = optical_position;
    
    /* Hız hesabı */
    uint32_t time_since_last = now_ms - optical_state.last_reflector_time_ms;
    
    if (time_since_last > 0 && reflector_count != optical_state.last_reflector_count) {
        float velocity = REFLECTOR_SPACING / ((float)time_since_last / 1000.0f);
        
        if (fabsf(velocity) > 500.0f) {
            velocity = VehicleState.optical.velocity_mps;
        }
        
        VehicleState.optical.velocity_mps = Navigation_MovingAverage(
            optical_state.velocity_history,
            &optical_state.velocity_index,
            VELOCITY_HISTORY_SIZE,
            velocity
        );
        
        optical_state.last_reflector_time_ms = now_ms;
    }
    
    optical_state.last_reflector_count = reflector_count;
}

/*============================================================================
 * SENSOR FUSION
 *============================================================================*/

void Navigation_FuseVelocity(void) {
    float encoder_vel = VehicleState.encoder.velocity_mps;
    float optical_vel = VehicleState.optical.velocity_mps;
    
    /* Ağırlıklı ortalama: Encoder 30%, Optical 70% */
    VehicleState.fused_velocity_mps = encoder_vel * 0.3f + optical_vel * 0.7f;
}

void Navigation_FusePosition(void) {
    float encoder_pos = VehicleState.encoder.position_m;
    float optical_pos = VehicleState.optical.position_m;
    
    float diff = fabsf(encoder_pos - optical_pos);
    
    if (diff < POSITION_FUSION_THRESHOLD) {
        VehicleState.fused_position_m = (encoder_pos + optical_pos) / 2.0f;
    } else {
        VehicleState.fused_position_m = optical_pos;
    }
}

void Navigation_CalculateAcceleration(void) {
    static float last_velocity = 0.0f;
    static uint32_t last_time = 0;
    
    uint32_t now = millis();
    uint32_t delta_time = now - last_time;
    
    if (delta_time > 0) {
        VehicleState.acceleration_mps2 = (VehicleState.fused_velocity_mps - last_velocity) / 
                                        ((float)delta_time / 1000.0f);
    }
    
    last_velocity = VehicleState.fused_velocity_mps;
    last_time = now;
}

/*============================================================================
 * ANA FONKSİYONLAR
 *============================================================================*/

void Navigation_Update(void) {
    Navigation_UpdateEncoderData();
    Navigation_UpdateOpticalData();
    Navigation_FuseVelocity();
    Navigation_FusePosition();
    Navigation_CalculateAcceleration();
    VehicleState.last_navigation_update = millis();
}

uint8_t Navigation_ValidateEncoderVelocity(void) {
    if (fabsf(VehicleState.encoder.velocity_mps) > 500.0f) return 1;
    return 0;
}

uint8_t Navigation_ValidateOpticalVelocity(void) {
    if (fabsf(VehicleState.optical.velocity_mps) > 500.0f) return 1;
    return 0;
}

uint8_t Navigation_ValidateFusion(void) {
    float diff = fabsf(VehicleState.encoder.position_m - VehicleState.optical.position_m);
    if (diff > POSITION_ERROR_TOLERANCE_M) return 1;
    return 0;
}

uint8_t Navigation_ValidateAcceleration(void) {
    if (fabsf(VehicleState.acceleration_mps2) > ACCEL_LIMIT_MPS2) return 1;
    return 0;
}

void Navigation_PrintDebugInfo(void) {
    #ifdef DEBUG_MODE
    Serial.println("=== NAVIGATION DATA ===");
    Serial.print("Encoder: Pos=");
    Serial.print(VehicleState.encoder.position_m, 2);
    Serial.print("m, Vel=");
    Serial.print(VehicleState.encoder.velocity_mps, 2);
    Serial.println("m/s");
    Serial.print("Optical: Pos=");
    Serial.print(VehicleState.optical.position_m, 2);
    Serial.print("m, Vel=");
    Serial.print(VehicleState.optical.velocity_mps, 2);
    Serial.println("m/s");
    Serial.print("Fused: Pos=");
    Serial.print(VehicleState.fused_position_m, 2);
    Serial.print("m, Vel=");
    Serial.print(VehicleState.fused_velocity_mps, 2);
    Serial.print("m/s, Accel=");
    Serial.print(VehicleState.acceleration_mps2, 2);
    Serial.println("m/s²");
    Serial.println("========================");
    #endif
}

float Navigation_GetPositionFromReflector(uint32_t reflector_count) {
    if (reflector_count >= REFLECTOR_COUNT_MAX) {
        return REFLECTOR_POSITIONS[REFLECTOR_COUNT_MAX - 1];
    }
    return REFLECTOR_POSITIONS[reflector_count];
}

uint32_t Navigation_GetMaxReflectorCount(void) {
    return REFLECTOR_COUNT_MAX;
}

void Navigation_GetReflectorInfo(uint32_t reflector_count, char* buffer, uint32_t buffer_size) {
    float pos = Navigation_GetPositionFromReflector(reflector_count);
    snprintf(buffer, buffer_size, "Reflektor #%lu: %.2f m", reflector_count, pos);
}

