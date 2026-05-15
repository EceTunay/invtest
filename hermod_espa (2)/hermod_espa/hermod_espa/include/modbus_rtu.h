/*
 * modbus_rtu.h
 * Modbus RTU Protokol Kütüphanesi
 * 
 * CRC-16 hesaplama ve Modbus paket işlemleri
 */

#ifndef MODBUS_RTU_H
#define MODBUS_RTU_H

#include <stdint.h>
#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

/*
 * Modbus RTU temel fonksiyonları
 */

/* CRC-16 hesapla (Modbus standart) */
unsigned int crc_cal_value(unsigned char *data_value, unsigned char data_length);

/* Modbus başlat */
void modbus_init(void *huart_handle, uint32_t timeout_ms);

/* Single Register Yazma (Function 0x06) */
int modbus_write_single_register(uint8_t slave_id, uint16_t address, uint16_t value);

/* Holding Registers Okuma (Function 0x03) */
int modbus_read_holding_registers(uint8_t slave_id, uint16_t address, 
                                  uint16_t quantity, uint16_t *dest, size_t max_regs);

/* Düşük seviye: gönder ve cevap al */
int modbus_send_request_and_receive(uint8_t *request, size_t req_len, 
                                    uint8_t *response, size_t resp_buf_len);

/* CRC doğrula */
int modbus_validate_response(uint8_t *response, size_t len);

#ifdef __cplusplus
}
#endif

#endif /* MODBUS_RTU_H */
