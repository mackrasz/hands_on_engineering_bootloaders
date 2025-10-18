/*
 * console.h
 *
 *  Created on: Oct 4, 2025
 *      Author: krasz
 */

#ifndef CONSOLE_H_
#define CONSOLE_H_

#include "bsp_common.h"
#include <stdint.h>

Dev_Status_t console_write_ch(char c);
Dev_Status_t console_write(char* c);
Dev_Status_t console_read(char* dst, uint32_t timeout_ms);
Dev_Status_t console_read_str(char* dst, uint32_t timeout_ms);

void uart_init();
void uart_disable();

#endif /* CONSOLE_H_ */
