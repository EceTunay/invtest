/*
 * inverter_config.h
 * MICNO İnvertör Modbus RTU Konfigürasyonu
 * 
 * SABİT TANIMLAR (değişmeyen):
 *  - Register adresleri
 *  - Komut kodları
 *  - Hız sınırları
 * 
 * DEĞİŞTİRİLEBİLİR (Inverter Pd register'larıyla match etmesi gerekiyor):
 *  - INVERTER_DEFAULT_SLAVE_ID (Pd-02)
 *  - INVERTER_MODBUS_TIMEOUT_MS (zaman aşımı)
 */

#ifndef INVERTER_CONFIG_H
#define INVERTER_CONFIG_H

#include <stdint.h>

// Keep user-provided compact config layout and compatibility aliases

// User-preferred simple names
#define SLAVE_ADDR          0x01    // İnvertör adresi

// Register Adresleri
#define REG_SPEED_SET       0x1000  // Hız yazma (06H)
#define REG_COMMAND         0x2000  // Çalış/Dur komutu (06H)
#define REG_ACTUAL_SPEED    0x1007  // Gerçek hız okuma (03H)
#define REG_ERROR_CODE      0x8000  // Hata kodu okuma (03H)

// Komut Değerleri
#define CMD_FORWARD_RUN     0x0001
#define CMD_SLOW_STOP       0x0006
#define CMD_EMERGENCY_STOP  0x0005

/* RS485 DE/RE pin definitions (override in board-specific file if needed)
 * Define GPIO port and pin using STM32 HAL names, e.g.:
 *   #define RS485_DE_GPIO GPIOB
 *   #define RS485_DE_PIN  GPIO_PIN_11  // Pin 22 = PB11
 */
#ifndef RS485_DE_GPIO
#define RS485_DE_GPIO GPIOB
#endif
#ifndef RS485_DE_PIN
#define RS485_DE_PIN  GPIO_PIN_11
#endif

// Backwards-compatible defines used elsewhere in the codebase
#define INVERTER_DEFAULT_SLAVE_ID      SLAVE_ADDR
#define INVERTER_MODBUS_TIMEOUT_MS     3000
#define INVERTER_BAUD_RATE             9600

/* UART handle macro for RS485 (define the actual HAL UART handle name in board code)
 * Example: in your HAL code you may have "UART_HandleTypeDef huart1;"
 * and you can map it by overriding or keeping the default here.
 */
#ifndef RS485_UART
#define RS485_UART huart1
#endif

// Map old INV_* names to new REG_/CMD_ names to avoid widespread edits
#define INV_REG_COMMAND     REG_COMMAND
#define INV_REG_SPEED_SET   REG_SPEED_SET
#define INV_REG_SPEED_READ  REG_ACTUAL_SPEED
#define INV_REG_ERROR       REG_ERROR_CODE

#define INV_CMD_FORWARD     CMD_FORWARD_RUN
#define INV_CMD_SLOW_STOP   CMD_SLOW_STOP
#define INV_CMD_EMERGENCY_STOP CMD_EMERGENCY_STOP

// Speed limits (keep original values)
#define INV_SPEED_MIN                   (-10000)
#define INV_SPEED_MAX                   10000

// Error enum (keep original values)
typedef enum {
    INV_ERR_NONE            = 0x0000,
    INV_ERR_OVERCURRENT     = 0x0002,
    INV_ERR_OVERTEMP        = 0x000E,
    INV_ERR_OVERVOLTAGE     = 0x0001,
    INV_ERR_UNKNOWN         = 0xFFFF
} inverter_error_t;

#endif /* INVERTER_CONFIG_H */
