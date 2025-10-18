/*
 * bsp_common.h
 *
 *  Created on: Oct 4, 2025
 *      Author: krasz
 */

#ifndef BSP_COMMON_H_
#define BSP_COMMON_H_

#include <stdint.h>

typedef enum
{
	DEV_OK = 0x00U,
	DEV_ERROR = 0x01U,
	DEV_BUSY = 0x02U,
	DEV_TIMEOUT = 0x03U
} Dev_Status_t;

#define SYS_FREQ				16000000
#define APB1_CLK				SYS_FREQ

#define CONFIG_UART_BAUDRATE		115200

#endif /* BSP_COMMON_H_ */
