/**
 * @file    state_machine.h
 * @brief   Hyperloop Durum Makinesi (Arduino Framework)
 * @author  Hyperloop Takımı
 * 
 * @details
 * - IDLE → READY → LAUNCH → BRAKING → FINISHED
 * - Acil durum geçişleri
 * - Raspberry Pi komut desteği
 */

#ifndef STATE_MACHINE_H
#define STATE_MACHINE_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/*============================================================================
 * DURUM TANIMLARI
 *============================================================================*/

/**
 * @brief Sistem durumları
 */
typedef enum {
    STATE_IDLE = 0,         // Başlangıç
    STATE_READY,             // Sensörler hazır
    STATE_LAUNCH,           // Fırlatma yapıldı
    STATE_BRAKING,          // Fren bölgesi
    STATE_EMERGENCY,        // Acil durum
    STATE_FINISHED          // Yarış tamamlandı
} State_t;

/**
 * @brief Geçiş sonuçları
 */
typedef enum {
    TRANSITION_OK = 0,
    TRANSITION_INVALID,
    TRANSITION_NOT_ALLOWED,
    TRANSITION_CONDITION_FAILED,
    TRANSITION_EMERGENCY
} TransitionResult_t;

/**
 * @brief Raspberry Pi komutları
 */
typedef enum {
    CMD_NONE = 0,
    CMD_LAUNCH,             // Fırlatma
    CMD_STOP,               // Durdurma
    CMD_RESET,              // Reset
    CMD_EMERGENCY,          // Acil durum
    CMD_ESTOP,              // E-Stop
    CMD_INVALID
} Command_t;

/*============================================================================
 * FONKSİYON PROTOTİPLERİ
 *============================================================================*/

/**
 * @brief Durum makinesini başlatır
 */
void StateMachine_Init(void);

/**
 * @brief Durum makinesini günceller
 */
void StateMachine_Update(void);

/**
 * @brief Durumu değiştirir
 * @param new_state Yeni durum
 * @return Geçiş sonucu
 */
TransitionResult_t StateMachine_SetState(State_t new_state);

/**
 * @brief Komut işler
 * @param cmd Komut
 * @return Geçiş sonucu
 */
TransitionResult_t StateMachine_ProcessCommand(Command_t cmd);

/**
 * @brief Acil duruma geçer
 * @param error_code Hata kodu
 * @param reason Hata açıklaması
 * @return Geçiş sonucu
 */
TransitionResult_t StateMachine_EnterEmergency(uint16_t error_code, const char* reason);

/**
 * @brief Sistem reset
 */
void StateMachine_Reset(void);

/**
 * @brief Mevcut durumu döndürür
 * @return Mevcut durum
 */
State_t StateMachine_GetCurrentState(void);

/**
 * @brief Önceki durumu döndürür
 * @return Önceki durum
 */
State_t StateMachine_GetPreviousState(void);

/**
 * @brief Durum string'ini döndürür
 * @param state Durum
 * @return String pointer
 */
const char* StateMachine_GetStateString(State_t state);

/**
 * @brief Mevcut durumun string'ini döndürür
 * @return String pointer
 */
const char* StateMachine_GetCurrentStateString(void);

/**
 * @brief Duruma geçiş yapılıp yapılamayacağını kontrol eder
 * @param target_state Hedef durum
 * @return 1: Evet, 0: Hayır
 */
uint8_t StateMachine_CanTransition(State_t target_state);

/**
 * @brief Aktif durumda mı?
 * @return 1: Evet, 0: Hayır
 */
uint8_t StateMachine_IsActive(void);

/**
 * @brief Acil durumda mı?
 * @return 1: Evet, 0: Hayır
 */
uint8_t StateMachine_IsEmergency(void);

/**
 * @brief Durum süresini döndürür
 * @return ms cinsinden süre
 */
uint32_t StateMachine_GetStateDuration(void);

/**
 * @brief Geçiş sayısını döndürür
 * @return Geçiş sayısı
 */
uint32_t StateMachine_GetTransitionCount(void);

/**
 * @brief Durum makinesi özetini döndürür
 * @param buffer Buffer pointer
 * @param buffer_size Buffer boyutu
 */
void StateMachine_GetSummary(char* buffer, uint32_t buffer_size);

/**
 * @brief Durum makinesi hata özetini döndürür
 * @param buffer Buffer pointer
 * @param buffer_size Buffer boyutu
 */
void StateMachine_GetErrorSummary(char* buffer, uint32_t buffer_size);

#ifdef __cplusplus
}
#endif

#endif /* STATE_MACHINE_H */

