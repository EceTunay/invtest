/*
 * modbus_rtu.c
 * Modbus RTU Protokol İmplementasyonu
 * 
 * CRC-16 hesaplama
 * Paket oluşturma ve gönderme
 * UART ile haberleşme (Arduino Serial veya STM32 HAL)
 */

#include "modbus_rtu.h"
#include "inverter_config.h"
#include <string.h>
#include <stdlib.h>

/* Arduino'da Serial */
#ifdef ARDUINO
  #include <Arduino.h>
#else
  /* STM32 HAL için */
  #include "stm32f1xx_hal.h"
#endif

/* UART handle - kullanıcı tarafından set edilecek */
static void *modbus_huart = NULL;
static uint32_t modbus_timeout_ms = INVERTER_MODBUS_TIMEOUT_MS;

#ifdef __cplusplus
/* Arduino HardwareSerial pointer */
static HardwareSerial *modbus_serial = NULL;

/*
 * Modbus Serial Setter (Arduino için)
 */
void modbus_set_serial(HardwareSerial *serial) {
    (void)serial;
}
#endif

/*
 * CRC-16 Hesaplama (Modbus standart)
 * Polynom: 0xA001
 * İlk değer: 0xFFFF
 */
unsigned int crc_cal_value(unsigned char *data_value, unsigned char data_length)
{
    int i;
    unsigned int crc_value = 0xFFFF;
    while (data_length--) {
        crc_value ^= *data_value++;
        for (i = 0; i < 8; i++) {
            if (crc_value & 0x0001)
                crc_value = (crc_value >> 1) ^ 0xA001;
            else
                crc_value = crc_value >> 1;
        }
    }
    return crc_value;
}

/*
 * Modbus İnitiyal Konfigürasyon
 */
void modbus_init(void *huart_handle, uint32_t timeout_ms)
{
    if (huart_handle) {
        modbus_huart = huart_handle;
    }
    if (timeout_ms) {
        modbus_timeout_ms = timeout_ms;
    }
}

/*
 * CRC Doğrulama
 */
int modbus_validate_response(uint8_t *response, size_t len)
{
    if (!response || len < 5) return 0;
    
    /* CRC son iki byte'ın içinde (Lo, Hi) */
    unsigned int crc = crc_cal_value(response, (unsigned char)(len - 2));
    unsigned char crc_lo = (unsigned char)(crc & 0xFF);
    unsigned char crc_hi = (unsigned char)((crc >> 8) & 0xFF);
    
    return (response[len - 2] == crc_lo && response[len - 1] == crc_hi) ? 1 : 0;
}

/*
 * Gönder ve Cevap Al
 * 
 * Arduino Serial kullanıyor (test amaçlı)
 * STM32 HAL için: HAL_UART_Transmit + HAL_UART_Receive + RS485 DE/RE
 */
int modbus_send_request_and_receive(uint8_t *request, size_t req_len, 
                                    uint8_t *response, size_t resp_buf_len)
{
    if (!request || req_len == 0 || !response || resp_buf_len == 0) {
        return -1;
    }

#ifdef ARDUINO
    /* Arduino HardwareSerial kullanarak implementasyon */
    HardwareSerial *serial = (HardwareSerial *)modbus_huart;
    if (!serial) {
        /* Fallback: global Serial2 kullan */
        extern HardwareSerial Serial2;
        serial = &Serial2;
    }
    
    if (!serial) return -2;
    
    /* Göndermeden önce buffer'ı temizle */
    while (serial->available()) {
        serial->read();
    }
    
    /* Request gönder */
    serial->write(request, req_len);
    serial->flush();
    
    /* Kısa bekleme - son byte'ın çıkması için */
    delay(1);
    
    /* Cevabı al (timeout ile) */
    uint32_t start = millis();
    size_t idx = 0;
    
    while (idx < resp_buf_len && (millis() - start) < modbus_timeout_ms) {
        if (serial->available()) {
            response[idx++] = serial->read();
        }
    }
    
    return (idx > 0) ? (int)idx : -3;
#else
    /* STM32 HAL için stub - kullanıcı dolduracak */
    /* STM32 HAL implementation using huart handle stored in modbus_huart
     * If modbus_huart is NULL, fallback to external huart_rs485 declared elsewhere.
     * Toggle RS485 DE pin around transmit. Receive with timeout.
     */
#if defined(STM32F1xx)
    UART_HandleTypeDef *huart = (UART_HandleTypeDef *)modbus_huart;
#ifdef __GNUC__
    (void)0;
#endif
#ifdef RS485_DE_GPIO
    /* Use macro-defined RS485 UART handle if modbus_huart not provided */
    extern UART_HandleTypeDef RS485_UART;
    if (!huart) huart = &RS485_UART;
#endif
    if (!huart) return -2;

    /* Enable DE (driver) */
    HAL_GPIO_WritePin(RS485_DE_GPIO, RS485_DE_PIN, GPIO_PIN_SET);

    if (HAL_UART_Transmit(huart, request, (uint16_t)req_len, modbus_timeout_ms) != HAL_OK) {
        HAL_GPIO_WritePin(RS485_DE_GPIO, RS485_DE_PIN, GPIO_PIN_RESET);
        return -3;
    }

    /* Short delay to let last byte go out - adjust if needed */
    HAL_Delay(1);

    /* Disable DE (receive mode) */
    HAL_GPIO_WritePin(RS485_DE_GPIO, RS485_DE_PIN, GPIO_PIN_RESET);

    /* Receive into buffer (blocking with timeout). Returns resp_buf_len on success */
    if (HAL_UART_Receive(huart, response, (uint16_t)resp_buf_len, modbus_timeout_ms) == HAL_OK) {
        return (int)resp_buf_len;
    }
    return -4;
#else
    return -2;  /* Not implemented for this platform */
#endif
#endif
}

/*
 * Single Register Yazma (Modbus Function 0x06)
 * 
 * Paket yapısı:
 *  [Slave ID] [Function] [Addr Hi] [Addr Lo] [Data Hi] [Data Lo] [CRC Lo] [CRC Hi]
 */
int modbus_write_single_register(uint8_t slave_id, uint16_t address, uint16_t value)
{
    uint8_t req[8];
    req[0] = slave_id;
    req[1] = 0x06;  /* Function 0x06 */
    req[2] = (uint8_t)((address >> 8) & 0xFF);
    req[3] = (uint8_t)(address & 0xFF);
    req[4] = (uint8_t)((value >> 8) & 0xFF);
    req[5] = (uint8_t)(value & 0xFF);
    
    /* CRC hesapla */
    unsigned int crc = crc_cal_value(req, 6);
    req[6] = (uint8_t)(crc & 0xFF);        /* CRC Lo */
    req[7] = (uint8_t)((crc >> 8) & 0xFF); /* CRC Hi */
    
    /* Gönder ve cevap al */
    uint8_t resp[8];
    int r = modbus_send_request_and_receive(req, 8, resp, sizeof(resp));
    if (r < 0) return r;
    
    /* Cevabı doğrula (yazma komutunun echo'u) */
    if (r < 8) return -10;  /* Yeterli veri almadı */
    if (memcmp(req, resp, 6) != 0) return -11;  /* Echo mismatch */
    if (!modbus_validate_response(resp, 8)) return -12;  /* CRC hata */
    
    return 0;  /* Başarılı */
}

/*
 * Holding Registers Okuma (Modbus Function 0x03)
 * 
 * Paket yapısı:
 *  [Slave ID] [Function] [Addr Hi] [Addr Lo] [Qty Hi] [Qty Lo] [CRC Lo] [CRC Hi]
 * 
 * Cevap:
 *  [Slave ID] [Function] [Byte Count] [Data...] [CRC Lo] [CRC Hi]
 */
int modbus_read_holding_registers(uint8_t slave_id, uint16_t address, 
                                  uint16_t quantity, uint16_t *dest, size_t max_regs)
{
    if (!dest || max_regs < quantity) return -1;
    
    uint8_t req[8];
    req[0] = slave_id;
    req[1] = 0x03;  /* Function 0x03 */
    req[2] = (uint8_t)((address >> 8) & 0xFF);
    req[3] = (uint8_t)(address & 0xFF);
    req[4] = (uint8_t)((quantity >> 8) & 0xFF);
    req[5] = (uint8_t)(quantity & 0xFF);
    
    /* CRC hesapla */
    unsigned int crc = crc_cal_value(req, 6);
    req[6] = (uint8_t)(crc & 0xFF);
    req[7] = (uint8_t)((crc >> 8) & 0xFF);
    
    /* Cevap buffer'ı: 3 + (quantity * 2) + 2 byte */
    size_t expected_bytes = 3 + (quantity * 2) + 2;
    uint8_t *resp = (uint8_t *)malloc(expected_bytes);
    if (!resp) return -2;
    memset(resp, 0, expected_bytes);
    
    /* Gönder ve cevap al */
    int r = modbus_send_request_and_receive(req, 8, resp, (size_t)expected_bytes);
    if (r < 0) { 
        free(resp); 
        return r; 
    }
    
    /* Cevabı doğrula */
    if (resp[0] != slave_id) { 
        free(resp); 
        return -3;  /* Slave ID mismatch */
    }
    if (resp[1] != 0x03) { 
        free(resp); 
        return -4;  /* Function mismatch */
    }
    
    uint8_t byte_count = resp[2];
    if (byte_count != quantity * 2) { 
        free(resp); 
        return -5;  /* Byte count mismatch */
    }
    
    size_t resp_len = 3 + byte_count + 2;
    if (!modbus_validate_response(resp, resp_len)) { 
        free(resp); 
        return -6;  /* CRC hata */
    }
    
    /* Verileri çıkart */
    for (uint16_t i = 0; i < quantity; i++) {
        uint16_t hi = resp[3 + i * 2];
        uint16_t lo = resp[3 + i * 2 + 1];
        dest[i] = (uint16_t)((hi << 8) | lo);
    }
    
    free(resp);
    return (int)quantity;
}

