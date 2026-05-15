/*
 * inverter_driver.c
 * MICNO İnvertör Sürücüsü - Uygulaması
 * 
 * Modbus RTU kütüphanesini kullanarak yüksek seviye API sağlar
 */

#include "inverter_driver.h"
#include "modbus_rtu.h"
#include <stdio.h>

#include "inverter_config.h"

#ifndef ARDUINO
#include "stm32f1xx_hal.h"
/* Use macro-defined UART handle name so user can remap in board code */
extern UART_HandleTypeDef RS485_UART; /* Ensure your project declares this UART handle (or override RS485_UART macro) */
#endif

/*
 * İnvertör Sürücüsünü Başlat
 */
int inverter_init(void *huart_handle, uint32_t timeout_ms)
{
    modbus_init(huart_handle, timeout_ms);
    return 0;
}

/*
 * İnvertörü Başlat (Forward komutu gönder)
 *
 * Adımlar:
 *  1. Hızı 0'a set et (güvenlik)
 *  2. Forward komutu gönder (0x0001)
 */
int inverter_start(uint8_t slave_id)
{
    printf("[DEBUG] inverter_start: Starting process for slave_id\n");
    printf("[DEBUG] inverter_start: Slave ID = %d\n", slave_id);

    /* Hızı sıfırla (güvenlik amaçlı) */
    printf("[DEBUG] inverter_start: Setting speed to 0 for safety\n");
    int result = inverter_set_speed(slave_id, 0);
    printf("[DEBUG] inverter_start: Speed set result = %d\n", result);
    if (result != 0) {
        printf("[DEBUG] inverter_start: Speed set failed, aborting start\n");
        return result;
    }

    /* Forward komutu gönder */
    printf("[DEBUG] inverter_start: Sending forward command\n");
    result = modbus_write_single_register(slave_id, INV_REG_COMMAND, INV_CMD_FORWARD);
    printf("[DEBUG] inverter_start: Forward command result = %d\n", result);
    return result;
}

/*
 * İnvertörü Durdur
 * 
 * Parametreler:
 *  slow_stop: 1 = Yavaşlayarak dur (0x0006)
 *             0 = Ani dur (0x0005)
 */
int inverter_stop(uint8_t slave_id, int slow_stop)
{
    uint16_t cmd = slow_stop ? INV_CMD_SLOW_STOP : INV_CMD_EMERGENCY_STOP;
    
    /* Hızı sıfırla (güvenlik amaçlı) */
    int result = inverter_set_speed(slave_id, 0);
    if (result != 0) return result;
    
    /* Durdur komutu gönder */
    return modbus_write_single_register(slave_id, INV_REG_COMMAND, cmd);
}

/*
 * Hız Ayarla
 * 
 * Parametreler:
 *  speed: -10000 ile 10000 arasında (sınır kontrolü yapılır)
 * 
 * Dönüş:
 *   0: Başarılı
 *  -1: Hız sınır dışı
 *  <0: Modbus hatası
 */
int inverter_set_speed(uint8_t slave_id, int16_t speed)
{
    /* Hız sınır kontrolü */
    if (speed < INV_SPEED_MIN || speed > INV_SPEED_MAX) {
        printf("[2] Speed %d out of range\n", speed);
        return -1;  /* Sınır dışı */
    }

    printf("[2] Setting speed to %d...\n", speed);

    uint8_t msg[8];
    msg[0] = slave_id;
    msg[1] = 0x06; /* Function: Write Single Register */
    msg[2] = (uint8_t)((REG_SPEED_SET >> 8) & 0xFF);
    msg[3] = (uint8_t)(REG_SPEED_SET & 0xFF);
    msg[4] = (uint8_t)(((uint16_t)speed >> 8) & 0xFF);
    msg[5] = (uint8_t)((uint16_t)speed & 0xFF);

    unsigned int crc = crc_cal_value((unsigned char*)msg, 6);
    msg[6] = (uint8_t)(crc & 0xFF);
    msg[7] = (uint8_t)((crc >> 8) & 0xFF);

#ifndef ARDUINO
    if (&RS485_UART == NULL) {
        printf("FAILED (no RS485_UART)\n");
        return -2;
    }
    if (HAL_UART_Transmit(&RS485_UART, msg, 8, 100) == HAL_OK) {
        printf("OK\n");
        return 0;
    } else {
        printf("FAILED\n");
        return -3;
    }
#else
    /* Arduino path: use modbus helper to send and receive */
    int r = modbus_write_single_register(slave_id, REG_SPEED_SET, (uint16_t)speed);
    if (r == 0) {
        printf("OK\n");
        return 0;
    } else {
        printf("FAILED (modbus)\n");
        return r;
    }
#endif
}

/*
 * Mevcut Hızı Oku
 * 
 * Parametreler:
 *  speed: Okunan hız depolanacak pointer
 * 
 * Dönüş:
 *   0: Başarılı
 *  <0: Hata
 */
int inverter_read_speed(uint8_t slave_id, int16_t *speed)
{
    if (!speed) return -1;
    
    uint16_t regs[1];
    int r = modbus_read_holding_registers(slave_id, INV_REG_SPEED_READ, 1, regs, 1);
    if (r <= 0) return -2;
    
    /* 16-bit unsigned değeri signed'a dönüştür */
    *speed = (int16_t)regs[0];
    return 0;
}

/*
 * Hata Durumunu Oku
 * 
 * İnvertör tarafından gönderilen hata kodunu oku ve 
 * inverter_error_t enum'a çevir
 */
int inverter_read_error(uint8_t slave_id, inverter_error_t *err)
{
    if (!err) return -1;
    
    uint16_t regs[1];
    int r = modbus_read_holding_registers(slave_id, INV_REG_ERROR, 1, regs, 1);
    if (r <= 0) return -2;
    
    uint16_t code = regs[0];
    
    /* Hata kodunu enum'a çevir */
    switch (code) {
        case 0x0000:
            *err = INV_ERR_NONE;
            break;
        case 0x0002:
            *err = INV_ERR_OVERCURRENT;
            break;
        case 0x000E:
            *err = INV_ERR_OVERTEMP;
            break;
        case 0x0001:
            *err = INV_ERR_OVERVOLTAGE;
            break;
        default:
            *err = INV_ERR_UNKNOWN;
            break;
    }
    return 0;
}