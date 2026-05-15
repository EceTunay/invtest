/* retarget.c
 * Redirect printf/_write to huart_rs485 so printf appears on UART
 */

#ifndef ARDUINO
#include "stm32f1xx_hal.h"
#include <sys/types.h>
#include "inverter_config.h"

/* Use macro-defined UART handle for RS485 */
extern UART_HandleTypeDef RS485_UART;

/* Newlib syscalls: implement _write to route to HAL UART */
int _write(int fd, char *ptr, int len)
{
    (void)fd;
    if (len <= 0) return 0;
    HAL_StatusTypeDef st = HAL_UART_Transmit(&RS485_UART, (uint8_t*)ptr, (uint16_t)len, HAL_MAX_DELAY);
    return (st == HAL_OK) ? len : -1;
}
#endif
