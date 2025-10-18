/*
 * min_bsp.h
 *
 *  Created on: Sep 28, 2025
 *      Author: krasz
 */

#ifndef BSP_H_
#define BSP_H_

#include <stdint.h>

#define CONFIG_UART_BAUDRATE		115200

typedef enum{
	OK = 0,
	TIMEOUT = 1
} consoleStatus_t;

consoleStatus_t console_write_ch(char c);
consoleStatus_t console_write(char* c);
consoleStatus_t console_read(char* dst, uint32_t timeout_ms);
void bsp_init();
void delay_ms(uint32_t num);


#endif /* BSP_H_ */
