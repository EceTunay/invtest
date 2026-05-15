/**
 * @file    inverter_driver.h
 * @brief   MICNO İnvertör Sürücüsü - Yüksek Seviye API
 * @author  Hyperloop Takımı
 * 
 * @details
 * - Modbus RTU protokolü kullanır
 * - UART2 üzerinden RS485 iletişim
 * - Hız kontrolü, hata okuma, start/stop fonksiyonları
 */

#ifndef INVERTER_DRIVER_H
#define INVERTER_DRIVER_H

#include <stdint.h>
#include "inverter_config.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief İnvertör sürücüsünü başlatır
 * @param uart Serial port reference (Serial2 for RS485)
 * @param timeout_ms Timeout değeri (ms)
 * @return 0: Başarılı
 */
int inverter_init(void *uart, uint32_t timeout_ms);

/**
 * @brief İnvertörü başlatır (Forward komutu)
 * @param slave_id İnvertör Modbus adresi
 * @return 0: Başarılı, <0: Hata
 */
int inverter_start(uint8_t slave_id);

/**
 * @brief İnvertörü durdurur
 * @param slave_id İnvertör Modbus adresi
 * @param slow_stop 1: Yavaş duruş, 0: Acil duruş
 * @return 0: Başarılı, <0: Hata
 */
int inverter_stop(uint8_t slave_id, int slow_stop);

/**
 * @brief İnvertör hızını ayarlar
 * @param slave_id İnvertör Modbus adresi
 * @param speed Hız değeri (-10000 ile 10000)
 * @return 0: Başarılı, -1: Hız sınır dışı
 */
int inverter_set_speed(uint8_t slave_id, int16_t speed);

/**
 * @brief İnvertörden mevcut hızı okur
 * @param slave_id İnvertör Modbus adresi
 * @param speed Pointer to store speed value
 * @return 0: Başarılı, <0: Hata
 */
int inverter_read_speed(uint8_t slave_id, int16_t *speed);

/**
 * @brief İnvertör hata durumunu okur
 * @param slave_id İnvertör Modbus adresi
 * @param err Pointer to store error status
 * @return 0: Başarılı, <0: Hata
 */
int inverter_read_error(uint8_t slave_id, inverter_error_t *err);

/**
 * @brief İnvertörün bağlı olup olmadığını kontrol eder
 * @return 1: Bağlı, 0: Bağlı değil
 */
uint8_t inverter_is_connected(void);

#ifdef __cplusplus
}
#endif

#endif /* INVERTER_DRIVER_H */

