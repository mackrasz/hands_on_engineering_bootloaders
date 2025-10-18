/*
 * flash.h
 *
 *  Created on: Oct 4, 2025
 *      Author: krasz
 */

#ifndef FLASH_H_
#define FLASH_H_

#include "bsp_common.h"

Dev_Status_t flash_init();
Dev_Status_t flash_clean();

Dev_Status_t flash_write(uint32_t addr, uint32_t data[], uint16_t noWords);
Dev_Status_t flash_read(uint32_t addr, uint32_t buff[], uint16_t noWords);
Dev_Status_t flash_erase(uint32_t startAddr, uint32_t noWords);

#endif /* FLASH_H_ */
