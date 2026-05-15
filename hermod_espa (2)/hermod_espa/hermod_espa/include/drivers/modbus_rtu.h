/**
 * @file    modbus_rtu.h
 * @brief   Modbus RTU Protokol Kütüphanesi (Arduino Framework)
 * @author  Hyperloop Takımı
 * 
 * @details
 * - CRC-16 hesaplama
 * - Function 0x06: Write Single Register
 * - Function 0x03: Read Holding Registers
 * - UART2 ile RS485 iletişim
 */

#ifndef MODBUS_RTU_H
#define MODBUS_RTU_H

#include <stdint.h>
#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief Modbus RTU başlatır
 * @param uart Serial port reference
 * @param timeout_ms Timeout değeri (ms)
 */
void modbus_init(void *uart, uint32_t timeout_ms);

/**
 * @brief CRC-16 hesaplar (Modbus standart)
 * @param data_value Veri pointer
 * @param data_length Veri uzunluğu
 * @return CRC-16 değeri
 */
unsigned int crc_cal_value(unsigned char *data_value, unsigned char data_length);

/**
 * @brief Tek register yazar (Function 0x06)
 * @param slave_id Slave adresi
 * @param address Register adresi
 * @param value Yazılacak değer
 * @return 0: Başarılı, <0: Hata
 */
int modbus_write_single_register(uint8_t slave_id, uint16_t address, uint16_t value);

/**
 * @brief Holding registerları okur (Function 0x03)
 * @param slave_id Slave adresi
 * @param address Başlangıç adresi
 * @param quantity Okunacak register sayısı
 * @param dest Hedef buffer
 * @param max_regs Buffer maksimum boyutu
 * @return >0: Okunan register sayısı, <0: Hata
 */
int modbus_read_holding_registers(uint8_t slave_id, uint16_t address, 
                                  uint16_t quantity, uint16_t *dest, size_t max_regs);

/**
 * @brief Düşük seviye: istek gönder ve cevap al
 * @param request İstek verisi
 * @param req_len İstek uzunluğu
 * @param response Cevap buffer
 * @param resp_buf_len Buffer boyutu
 * @return >0: Alınan byte sayısı, <0: Hata
 */
int modbus_send_request_and_receive(uint8_t *request, size_t req_len,
                                    uint8_t *response, size_t resp_buf_len);

/**
 * @brief CRC doğrular
 * @param response Cevap verisi
 * @param len Veri uzunluğu
 * @return 1: Geçerli, 0: Geçersiz
 */
int modbus_validate_response(uint8_t *response, size_t len);

#ifdef __cplusplus
}
#endif

#endif /* MODBUS_RTU_H */

