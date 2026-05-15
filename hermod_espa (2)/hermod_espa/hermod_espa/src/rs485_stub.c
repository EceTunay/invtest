/* rs485_stub.c
 * Weak stub UART handle to satisfy linker when the real HAL UART
 * handle is provided elsewhere by the user's board/STM32 code.
 *
 * The symbol name is created via the `RS485_UART` macro in
 * `include/inverter_config.h` (defaults to `huart_rs485`).
 */

#ifndef ARDUINO
#include "inverter_config.h"
#include "stm32f1xx_hal.h"

/* Provide a weak default instance; user HAL code should define the
 * real UART handle (same symbol) to override this weak definition.
 */
#if defined(__GNUC__)
__attribute__((weak)) UART_HandleTypeDef RS485_UART;
#else
/* Fallback: non-weak definition (may cause duplicate symbol if user defines it) */
UART_HandleTypeDef RS485_UART;
#endif
#endif
