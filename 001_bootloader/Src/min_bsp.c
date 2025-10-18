/*
 * min_bsp.c
 *
 *  Created on: Sep 28, 2025
 *      Author: krasz
 */
#include "min_bsp.h"
#include "timebase.h"
#include "cmsis_helpers.h"
#include <stddef.h>


void bsp_init()
{
	timebase_init();
	uart_init();
	flash_init();
}

void bsp_disable()
{
	flash_clean();
	uart_disable();
	timebase_clean();
}
