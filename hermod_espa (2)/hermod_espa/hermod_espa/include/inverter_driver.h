/*
 * inverter_driver.h
 * MICNO İnvertör Sürücüsü - Yüksek Seviye API
 * 
 * Başlat, Durdur, Hız Ayarla, Okuma işlemleri
 */

#ifndef INVERTER_DRIVER_H
#define INVERTER_DRIVER_H

#include <stdint.h>
#include "inverter_config.h"

#ifdef __cplusplus
extern "C" {
#endif

/*
 * İnvertör Sürücüsü Başlat
 */
int inverter_init(void *huart_handle, uint32_t timeout_ms);

/*
 * İnvertörü Başlat (Forward)
 */
int inverter_start(uint8_t slave_id);

/*
 * İnvertörü Durdur
 * slow_stop: 1 = Yavaşlayarak, 0 = Ani dur
 */
int inverter_stop(uint8_t slave_id, int slow_stop);

/*
 * Hız Ayarla
 * speed: -10000 ile 10000 arasında
 */
int inverter_set_speed(uint8_t slave_id, int16_t speed);

/*
 * Mevcut Hızı Oku
 */
int inverter_read_speed(uint8_t slave_id, int16_t *speed);

/*
 * Hata Durumunu Oku
 */
int inverter_read_error(uint8_t slave_id, inverter_error_t *err);

#ifdef __cplusplus
}
#endif

#endif /* INVERTER_DRIVER_H */
