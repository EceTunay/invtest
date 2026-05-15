/**
 * @file    state_machine.cpp
 * @brief   Hyperloop Durum Makinesi (Arduino Framework)
 * @author  Hyperloop Takımı
 * 
 * @details
 * - IDLE → READY → LAUNCH → BRAKING → FINISHED
 * - Acil durum geçişleri
 */

#include "../include/logic/state_machine.h"
#include "../include/logic/shared_data.h"
#include "config.h"
#include <string.h>
#include <Arduino.h>

/*============================================================================
 * STATIC DEĞİŞKENLER
 *============================================================================*/
static State_t current_state = STATE_IDLE;
static State_t previous_state = STATE_IDLE;
static uint32_t last_transition_time = 0;
static uint32_t transition_count = 0;
static const char* emergency_reason = "";
static uint16_t emergency_error_code = 0;
static uint8_t state_machine_initialized = 0;

/*============================================================================
 * YARDIMCI FONKSİYONLAR
 *============================================================================*/
static uint8_t CheckAllSensorsValid(void) {
    if (!VehicleState.imu.valid || VehicleState.imu.error_flag != 0) return 0;
    if (VehicleState.encoder.error_flag != 0) return 0;
    if (VehicleState.ntc.error_flag != 0) return 0;
    if (VehicleState.optical.error_flag != 0) return 0;
    return 1;
}

static uint8_t CheckSpeedLimit(void) {
    return (VehicleState.fused_velocity_mps > MAX_SPEED_MPS);
}

static uint8_t CheckTemperatureLimit(void) {
    return (VehicleState.ntc.max_temp_c >= TEMP_CRITICAL);
}

static uint8_t CheckPositionBrakeZone(void) {
    return (VehicleState.fused_position_m >= BRAKE_ZONE_START_METERS);
}

static uint8_t CheckEmergencyConditions(void) {
    if (CheckSpeedLimit()) {
        emergency_reason = "Hiz limiti asildi";
        emergency_error_code = 0x0001;
        return 1;
    }
    if (CheckTemperatureLimit()) {
        emergency_reason = "Sicaklik limiti asildi";
        emergency_error_code = 0x0002;
        return 1;
    }
    if (VehicleState.imu.error_flag != 0) {
        emergency_reason = "IMU hatasi";
        emergency_error_code = 0x0003;
        return 1;
    }
    if (VehicleState.encoder.error_flag != 0) {
        emergency_reason = "Encoder hatasi";
        emergency_error_code = 0x0004;
        return 1;
    }
    if (VehicleState.optical.error_flag != 0) {
        emergency_reason = "Optik sensor hatasi";
        emergency_error_code = 0x0005;
        return 1;
    }
    return 0;
}

static void ExecuteStateEntry(State_t state) {
    switch (state) {
        case STATE_IDLE:
            SharedData_ClearErrors();
            break;
        case STATE_EMERGENCY:
            #ifdef DEBUG_MODE
            Serial.print("[SM] ACIL DURUM: ");
            Serial.println(emergency_reason);
            #endif
            break;
        default:
            break;
    }
}

static void ExecuteStateExit(State_t state) {
    if (state == STATE_EMERGENCY) {
        emergency_reason = "";
        emergency_error_code = 0;
    }
}

static TransitionResult_t TransitionTo(State_t new_state) {
    if (current_state == new_state) return TRANSITION_OK;
    
    previous_state = current_state;
    ExecuteStateExit(current_state);
    current_state = new_state;
    last_transition_time = millis();
    transition_count++;
    ExecuteStateEntry(current_state);
    
    switch (current_state) {
        case STATE_IDLE:
            SharedData_SetSystemState(0);
            break;
        case STATE_READY:
            SharedData_SetSystemState(1);
            break;
        case STATE_LAUNCH:
        case STATE_BRAKING:
            SharedData_SetSystemState(2);
            break;
        case STATE_EMERGENCY:
            SharedData_SetSystemState(4);
            break;
        case STATE_FINISHED:
            SharedData_SetSystemState(3);
            break;
    }
    
    #ifdef DEBUG_MODE
    Serial.print("[SM] Durum gecisi: ");
    Serial.print(StateMachine_GetStateString(previous_state));
    Serial.print(" -> ");
    Serial.println(StateMachine_GetStateString(current_state));
    #endif
    
    return TRANSITION_OK;
}

/*============================================================================
 * ANA FONKSİYONLAR
 *============================================================================*/

void StateMachine_Init(void) {
    if (state_machine_initialized) return;
    
    current_state = STATE_IDLE;
    previous_state = STATE_IDLE;
    last_transition_time = millis();
    transition_count = 0;
    
    state_machine_initialized = 1;
    SharedData_SetSystemState(0);
    
    #ifdef DEBUG_MODE
    Serial.println("[SM] Durum makinesi baslatildi (IDLE)");
    #endif
}

void StateMachine_Update(void) {
    if (!state_machine_initialized) return;
    
    if (current_state == STATE_EMERGENCY) return;
    
    if (CheckEmergencyConditions()) {
        StateMachine_EnterEmergency(emergency_error_code, emergency_reason);
        return;
    }
    
    switch (current_state) {
        case STATE_IDLE:
            if (CheckAllSensorsValid()) {
                TransitionTo(STATE_READY);
            }
            break;
            
        case STATE_READY:
            if (!CheckAllSensorsValid()) {
                TransitionTo(STATE_IDLE);
            }
            break;
            
        case STATE_LAUNCH:
            if (CheckPositionBrakeZone()) {
                TransitionTo(STATE_BRAKING);
            }
            if (!CheckAllSensorsValid()) {
                StateMachine_EnterEmergency(0x0010, "Sensor invalid");
            }
            break;
            
        case STATE_BRAKING:
            if (!CheckAllSensorsValid()) {
                StateMachine_EnterEmergency(0x0010, "Sensor invalid");
            }
            if (VehicleState.fused_velocity_mps < 0.5f) {
                TransitionTo(STATE_FINISHED);
            }
            break;
            
        default:
            break;
    }
}

TransitionResult_t StateMachine_SetState(State_t new_state) {
    if (new_state == STATE_EMERGENCY) {
        return StateMachine_EnterEmergency(0xFFFF, "Manuel acil durum");
    }
    return TransitionTo(new_state);
}

TransitionResult_t StateMachine_ProcessCommand(Command_t cmd) {
    switch (cmd) {
        case CMD_LAUNCH:
            if (current_state == STATE_READY) {
                return TransitionTo(STATE_LAUNCH);
            }
            if (current_state == STATE_IDLE && CheckAllSensorsValid()) {
                TransitionTo(STATE_READY);
                return TransitionTo(STATE_LAUNCH);
            }
            return TRANSITION_CONDITION_FAILED;
            
        case CMD_STOP:
        case CMD_EMERGENCY:
            return StateMachine_EnterEmergency(0x0100, "Stop komutu");
            
        case CMD_ESTOP:
            return StateMachine_EnterEmergency(0x0200, "E-Stop komutu");
            
        case CMD_RESET:
            StateMachine_Reset();
            return TRANSITION_OK;
            
        default:
            return TRANSITION_INVALID;
    }
}

TransitionResult_t StateMachine_EnterEmergency(uint16_t error_code, const char* reason) {
    emergency_error_code = error_code;
    emergency_reason = reason;
    
    #ifdef DEBUG_MODE
    Serial.print("[SM] ACIL DURUM: ");
    Serial.print(reason);
    Serial.print(" (0x");
    Serial.print(error_code, HEX);
    Serial.println(")");
    #endif
    
    return TransitionTo(STATE_EMERGENCY);
}

void StateMachine_Reset(void) {
    ExecuteStateExit(current_state);
    current_state = STATE_IDLE;
    previous_state = STATE_IDLE;
    last_transition_time = millis();
    transition_count = 0;
    emergency_reason = "";
    emergency_error_code = 0;
    
    SharedData_ClearErrors();
    ExecuteStateEntry(current_state);
    SharedData_SetSystemState(0);
    
    #ifdef DEBUG_MODE
    Serial.println("[SM] Sistem resetlendi");
    #endif
}

/*============================================================================
 * DURUM BİLGİSİ FONKSİYONLARI
 *============================================================================*/

State_t StateMachine_GetCurrentState(void) {
    return current_state;
}

State_t StateMachine_GetPreviousState(void) {
    return previous_state;
}

const char* StateMachine_GetStateString(State_t state) {
    switch (state) {
        case STATE_IDLE: return "IDLE";
        case STATE_READY: return "READY";
        case STATE_LAUNCH: return "LAUNCH";
        case STATE_BRAKING: return "BRAKING";
        case STATE_EMERGENCY: return "EMERGENCY";
        case STATE_FINISHED: return "FINISHED";
        default: return "UNKNOWN";
    }
}

const char* StateMachine_GetCurrentStateString(void) {
    return StateMachine_GetStateString(current_state);
}

uint8_t StateMachine_CanTransition(State_t target_state) {
    switch (current_state) {
        case STATE_IDLE: return (target_state == STATE_READY);
        case STATE_READY: return (target_state == STATE_LAUNCH || target_state == STATE_IDLE);
        case STATE_LAUNCH: return (target_state == STATE_BRAKING || target_state == STATE_EMERGENCY);
        case STATE_BRAKING: return (target_state == STATE_FINISHED || target_state == STATE_EMERGENCY);
        case STATE_EMERGENCY: return (target_state == STATE_IDLE);
        case STATE_FINISHED: return (target_state == STATE_IDLE);
        default: return 0;
    }
}

uint8_t StateMachine_IsActive(void) {
    return (current_state == STATE_LAUNCH || current_state == STATE_BRAKING);
}

uint8_t StateMachine_IsEmergency(void) {
    return (current_state == STATE_EMERGENCY);
}

uint32_t StateMachine_GetStateDuration(void) {
    return millis() - last_transition_time;
}

uint32_t StateMachine_GetLastTransitionTime(void) {
    return last_transition_time;
}

uint32_t StateMachine_GetTransitionCount(void) {
    return transition_count;
}

void StateMachine_GetSummary(char* buffer, uint32_t buffer_size) {
    snprintf(buffer, buffer_size,
        "\r\n[SM] Durum: %s | Gecis: %lu | Sure: %lu ms",
        StateMachine_GetStateString(current_state),
        transition_count,
        StateMachine_GetStateDuration());
}

void StateMachine_GetErrorSummary(char* buffer, uint32_t buffer_size) {
    if (current_state == STATE_EMERGENCY) {
        snprintf(buffer, buffer_size,
            "\r\n[SM] ACIL DURUM: %s (0x%04X)",
            emergency_reason, emergency_error_code);
    } else {
        snprintf(buffer, buffer_size,
            "\r\n[SM] Normal calisiyor: %s",
            StateMachine_GetStateString(current_state));
    }
}

