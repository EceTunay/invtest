/**
 * @file    control_loop.h
 * @brief   Hyperloop Kontrol Döngüsü (Arduino Framework)
 * @author  Hyperloop Takımı
 * 
 * @details
 * - PID kontrolcü
 * - Fren kontrolü
 * - İnverter throttle kontrolü
 * - 100Hz ana döngü
 */

#ifndef CONTROL_LOOP_H
#define CONTROL_LOOP_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/*============================================================================
 * KONSTANTLAR
 *============================================================================*/

#define CONTROL_LOOP_FREQ_HZ          100
#define CONTROL_LOOP_PERIOD_MS       (1000 / CONTROL_LOOP_FREQ_HZ)
#define PID_CONTROL_PERIOD_MS        10
#define BRAKE_ACTIVATION_DELAY_MS    50
#define LED_HEARTBEAT_PERIOD_MS      500

/*============================================================================
 * VERİ YAPILARI
 *============================================================================*/

/**
 * @brief PID kontrolcü yapısı
 */
typedef struct {
    float kp;              // Proportional katsayı
    float ki;              // Integral katsayı
    float kd;              // Derivative katsayı
    float setpoint;        // Hedef değer
    float integral;        // Integral birikim
    float last_error;      // Son hata değeri
    float output_min;      // Minimum çıkış
    float output_max;      // Maksimum çıkış
    float deadband;        // Ölü bölge
} PID_Controller_t;

/**
 * @brief PID durum yapısı
 */
typedef struct {
    PID_Controller_t controller;
    float output;
    uint8_t enabled;
    uint32_t last_update_time;
    uint32_t cycle_count;
} PID_Status_t;

/**
 * @brief Fren durumları
 */
typedef enum {
    BRAKE_DISENGAGED = 0,  // Fren açık
    BRAKE_ENGAGING,        // Fren kapanıyor
    BRAKE_ENGAGED,         // Fren kapalı
    BRAKE_DISENGAGING      // Fren açılıyor
} BrakeState_t;

/**
 * @brief Fren kontrol yapısı
 */
typedef struct {
    BrakeState_t state;
    uint8_t engaged;
    uint32_t engagement_time;
    uint32_t cycle_count;
} Brake_Status_t;

/**
 * @brief İnverter durumları
 */
typedef enum {
    INVERTER_OFF = 0,
    INVERTER_ON,
    INVERTER_FAULT
} InverterState_t;

/**
 * @brief İnverter kontrol yapısı
 */
typedef struct {
    InverterState_t state;
    float throttle_command;
    uint8_t enable_signal;
    uint32_t last_update_time;
} Inverter_Control_t;

/*============================================================================
 * FONKSİYON PROTOTİPLERİ
 *============================================================================*/

/**
 * @brief Kontrol döngüsünü başlatır
 */
void ControlLoop_Init(void);

/**
 * @brief Ana kontrol döngüsünü çalıştırır
 */
void ControlLoop_Run(void);

/**
 * @brief PID kontrolcüyü başlatır
 * @param kp P katsayısı
 * @param ki I katsayısı
 * @param kd D katsayısı
 * @param setpoint Hedef değer
 */
void ControlLoop_PID_Init(float kp, float ki, float kd, float setpoint);

/**
 * @brief PID güncelleme
 * @param current_value Mevcut değer
 * @return PID çıkışı
 */
float ControlLoop_PID_Update(float current_value);

/**
 * @brief PID enable/disable
 * @param enable 1: Enable, 0: Disable
 */
void ControlLoop_PID_Enable(uint8_t enable);

/**
 * @brief Fren sistemini başlatır
 */
void ControlLoop_Brake_Init(void);

/**
 * @brief Freni aktive eder
 * @return 0: Başarılı, 1: Hata
 */
uint8_t ControlLoop_Brake_Engage(void);

/**
 * @brief Freni deaktive eder
 * @return 0: Başarılı, 1: Hata
 */
uint8_t ControlLoop_Brake_Disengage(void);

/**
 * @brief Fren durumunu döndürür
 * @return Fren durumu
 */
BrakeState_t ControlLoop_Brake_GetState(void);

/**
 * @brief İnverter throttle ayarla
 * @param throttle Throttle değeri (0-100%)
 */
void ControlLoop_Inverter_SetThrottle(float throttle);

/**
 * @brief İnverter hızını doğrudan ayarla (-10000 ile 10000 arası)
 * @param speed Hız değeri (-10000: tam geri, 0: dur, 10000: tam ileri)
 * 
 * @details
 * - Bu fonksiyon yüzdelik throttle yerine direkt inverter değeri kullanır
 * - Negatif değerler reverse (geri) yönü ifade eder
 */
void ControlLoop_Inverter_SetSpeedDirect(int16_t speed);

/**
 * @brief İnverteri enable et
 */
void ControlLoop_Inverter_Enable(void);

/**
 * @brief İnverteri disable et
 */
void ControlLoop_Inverter_Disable(void);

/**
 * @brief LED on
 */
void ControlLoop_LED_On(void);

/**
 * @brief LED off
 */
void ControlLoop_LED_Off(void);

/**
 * @brief LED toggle
 */
void ControlLoop_LED_Toggle(void);

/**
 * @brief 100Hz ISR (timer interrupt)
 */
void ControlLoop_100Hz_ISR(void);

/**
 * @brief Son çalışma süresini döndürür
 * @return µs cinsinden süre
 */
uint32_t ControlLoop_GetLastRunTime(void);

/**
 * @brief Ortalama çevrim süresini döndürür
 * @return µs cinsinden süre
 */
uint32_t ControlLoop_GetAverageCycleTime(void);

/**
 * @brief Çevrim sayısını döndürür
 * @return Çevrim sayısı
 */
uint32_t ControlLoop_GetCycleCount(void);

/**
 * @brief Kontrol döngüsü özetini döndürür
 * @param buffer Buffer pointer
 * @param buffer_size Buffer boyutu
 */
void ControlLoop_GetSummary(char* buffer, uint32_t buffer_size);

#ifdef __cplusplus
}
#endif

#endif /* CONTROL_LOOP_H */

