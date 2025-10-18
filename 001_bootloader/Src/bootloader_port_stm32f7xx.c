/*
 * bootloader_port_stm32f7xx.c
 *
 *  Created on: Oct 17, 2025
 *      Author: krasz
 */

#include "stm32f7xx.h"

typedef void(*func_ptr)(void);

void autoboot(uint32_t app_flash_origin)
{
	//uint32_t app_flash_origin =0x08008000;
	uint32_t app_start_address;
	func_ptr jump_to_app;

	/*Get application jump address*/
	/*First 4 bytes of memory store stack pointer so jump address is 4 bytes further*/
	app_start_address = *(uint32_t *)(app_flash_origin + 4);
	jump_to_app = (func_ptr) app_start_address;

	/*Set application interrupt vector*/
	SCB->VTOR = app_flash_origin;
	__DSB();
	__ISB();

	/*Set application stack pointer*/
	__set_MSP(*(uint32_t*)app_flash_origin);

	jump_to_app();
}
