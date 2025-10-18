/*
 * flash.c
 *
 *  Created on: Oct 4, 2025
 *      Author: krasz
 */


#include "flash.h"
#include "timebase.h"
#include "stm32f7xx.h"
#include "cmsis_helpers.h"


#define FLASH_PSIZE_BYTE		0						/*Maximal flash parallelism size: 8 bits*/
#define FLASH_PSIZE_HWORD		1						/*Maximal flash parallelism size: 16 bits*/
#define FLASH_PSIZE_WORD		2						/*Maximal flash parallelism size: 32 bits*/
#define FLASH_PSIZE_DWORD		3						/*Maximal flash parallelism size: 64 bits*/
#define FLASH_PSIZE				FLASH_PSIZE_WORD

#define MAX_DELAY_MS 50000

#define FLASH_KEY1	0x45670123
#define FLASH_KEY2	0xCDEF89AB

typedef enum
{
	FLASH_PROC_NONE = 0U,
	FLASH_PROC_SECTERASE,
	FLASH_PROC_MASSERASE,
	FLASH_PROC_PROGRAM
} Flash_Procedure_t;

typedef struct
{
	__IO Flash_Procedure_t ongoingProcedure;
	__IO uint32_t noSectorsToErase;
	__IO uint32_t sector;
	__IO uint32_t address;
	__IO uint32_t errorCode;

} Flash_Process_t;

typedef struct
{
	uint32_t typeErase;
	uint32_t sector;
	uint32_t noSectors;
	uint32_t voltageRange;
} Flash_EraseInit_t;

static volatile Flash_Process_t pFlash;

static Dev_Status_t wait_for_flash_ready()
{
	uint32_t tick = 0;

	pFlash.errorCode = 0;

	while (FLASH->SR & FLASH_SR_BSY)
	{
		delay_ms(1);
		tick++;

		if (tick>MAX_DELAY_MS)
		{
			return DEV_TIMEOUT;
		}
	}

	__DSB(); __ISB();

	if (FLASH->SR & FLASH_SR_EOP)
	{
		FLASH->SR &= ~FLASH_SR_EOP;
	}

	return DEV_OK;
}

static void flash_sector_erase(uint32_t sector)
{
	FILL_REG(FLASH->CR, FLASH_CR_PSIZE, FLASH_PSIZE);
	FLASH->CR |= FLASH_CR_SER;
	FILL_REG(FLASH->CR, FLASH_CR_SNB, sector);
	FLASH->CR |= FLASH_CR_STRT;
}

static void flash_mass_erase()
{
	FILL_REG(FLASH->CR, FLASH_CR_PSIZE, FLASH_PSIZE);
	FLASH->CR |= FLASH_CR_MER;
	FLASH->CR |= FLASH_CR_STRT;

}

static void flash_program_byte(uint32_t address, uint8_t data)
{
	FILL_REG(FLASH->CR, FLASH_CR_PSIZE, FLASH_PSIZE_BYTE);
	FLASH->CR |= FLASH_CR_PG;
	*(__IO uint8_t *)address = data;
}

static void flash_program_hword(uint32_t address, uint16_t data)
{
	FILL_REG(FLASH->CR, FLASH_CR_PSIZE, FLASH_PSIZE_HWORD);
	FLASH->CR |= FLASH_CR_PG;
	*(__IO uint16_t *)address = data;
}

static void flash_program_word(uint32_t address, uint32_t data)
{
	FILL_REG(FLASH->CR, FLASH_CR_PSIZE, FLASH_PSIZE_WORD);
	FLASH->CR |= FLASH_CR_PG;
	*(__IO uint32_t *)address = data;
}

static void flash_program_dword(uint32_t address, uint64_t data)
{
	FILL_REG(FLASH->CR, FLASH_CR_PSIZE, FLASH_PSIZE_DWORD);

	FLASH->CR |= FLASH_CR_PG;
	*(__IO uint32_t *)address = (uint32_t)data;
	__ISB();
	*(__IO uint32_t *)(address+4) = (uint32_t)(data>>32);
}

static void flash_cache_flush()
{
	wait_for_flash_ready();

	 SCB_InvalidateICache();
	SCB_InvalidateDCache();
	__DSB(); __ISB();

}

static Dev_Status_t flash_ex_erase(Flash_EraseInit_t *pEraseInit, uint32_t *sectErr)
{
	Dev_Status_t status = DEV_ERROR;
	status = wait_for_flash_ready();


	if (status == DEV_OK)
	{
		*sectErr = 0xFFFFFFFFU;
		if (pEraseInit->typeErase == FLASH_PROC_MASSERASE)
		{
			flash_mass_erase();
			status = wait_for_flash_ready();
			FLASH->CR &= ~FLASH_CR_MER;
		}
		else
		{
			for (int i = 0; i < pEraseInit->noSectors; i++)
			{
				flash_sector_erase(pEraseInit->sector+i);
				status = wait_for_flash_ready();
				FLASH->CR &= ~(FLASH_CR_SER | FLASH_CR_SNB);

				if (status != DEV_OK)
				{
					*sectErr = pEraseInit->sector + i;
					break;
				}
			}
		}
	}

	flash_cache_flush();
	return status;
}

static Dev_Status_t flash_program(uint32_t data_type, uint32_t address, uint64_t data)
{
	Dev_Status_t status = DEV_ERROR;
	status = wait_for_flash_ready();
	if (status == DEV_OK)
	{
		switch (data_type)
		{
			case FLASH_PSIZE_BYTE:	flash_program_byte(address, data); break;
			case FLASH_PSIZE_HWORD:	flash_program_hword(address, data); break;
			case FLASH_PSIZE_WORD:	flash_program_word(address, data); break;
			case FLASH_PSIZE_DWORD:	flash_program_dword(address, data); break;
			default: status = DEV_ERROR; break;
		}

		status = wait_for_flash_ready();
		FLASH->CR &= ~FLASH_CR_PG;
	}
	return status;
}

static Dev_Status_t flash_unlock(void)
{
	Dev_Status_t status = DEV_OK;

	if (FLASH->CR & FLASH_CR_LOCK)
	{
		FLASH->KEYR = FLASH_KEY1;
		FLASH->KEYR = FLASH_KEY2;

		if (FLASH->CR & FLASH_CR_LOCK)
		{
			status = DEV_ERROR;
		}
	}

	return status;
}

static Dev_Status_t flash_lock(void)
{
	Dev_Status_t status = DEV_OK;
	FILL_REG(FLASH->ACR, FLASH_ACR_LATENCY, FLASH_ACR_LATENCY_0WS);
	FILL_REG(FLASH->CR, FLASH_CR_PSIZE, 0);
	FLASH->CR |= FLASH_CR_LOCK;

	return status;
}


static uint32_t flash_get_sector(uint32_t address)
{
	if (address<0x8008000)
		return 0;
	if (address<0x8010000)
		return 1;
	if (address<0x8018000)
		return 2;
	if (address<0x8020000)
		return 3;
	if (address<0x8040000)
		return 4;
	if (address<0x8080000)
		return 5;
	if (address<0x80C0000)
		return 6;
	if (address<0x8100000)
		return 7;
	if (address<0x8140000)
		return 8;
	if (address<0x8180000)
		return 9;
	if (address<0x81C0000)
		return 10;
	else
		return 11;
}

Dev_Status_t flash_erase(uint32_t startAddr, uint32_t noWords)
{
	Flash_EraseInit_t eraseInit;

	uint32_t sectErr;

	uint32_t startSector = flash_get_sector(startAddr);
	uint32_t endAddr = startAddr + noWords*4;
	uint32_t endSector = flash_get_sector(endAddr);

	eraseInit.noSectors = (endSector - startSector +1 );
	eraseInit.sector = startSector;
	eraseInit.typeErase = FLASH_PROC_SECTERASE;

	if (flash_ex_erase(&eraseInit, &sectErr) != DEV_OK)
	{
		return DEV_ERROR;
	}

	return DEV_OK;
}

Dev_Status_t flash_write(uint32_t startAddr, uint32_t dataStart[], uint16_t noWords)
{
	uint32_t addr = startAddr;
	uint32_t *data = dataStart;

	uint16_t writeCount = 0;

	while (writeCount < noWords)
	{
		if (flash_program(FLASH_PSIZE_WORD, addr, *data) == DEV_OK)
		{
			addr+=4;
			data++;
			writeCount++;
		}
		else
		{
			return DEV_ERROR;
		}
	}

	return DEV_OK;
}

Dev_Status_t flash_read(uint32_t startAddr, uint32_t buff[], uint16_t noWords)
{
	for (int addr = startAddr; addr<startAddr+noWords*4; addr+=4)
	{
		*buff = *(__IO uint32_t*)addr;
	}

	return DEV_OK;
}

Dev_Status_t flash_init()
{
	FILL_REG(FLASH->ACR, FLASH_ACR_LATENCY, FLASH_ACR_LATENCY_5WS);
	Dev_Status_t status=flash_unlock();

	return status;
}

Dev_Status_t flash_clean()
{
	flash_lock();
	return DEV_OK;
}
