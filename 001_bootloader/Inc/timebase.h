/*
 * timebase.h
 *
 *  Created on: Oct 4, 2025
 *      Author: krasz
 */

#ifndef TIMEBASE_H_
#define TIMEBASE_H_

#include <stdint.h>
#include "bsp_common.h"

uint32_t get_tick();
void delay_ms(uint32_t delay);
void timebase_init();
void timebase_clean();

#endif /* TIMEBASE_H_ */
