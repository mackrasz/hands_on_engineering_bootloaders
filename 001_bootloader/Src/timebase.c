/*
 * timebase.c
 *
 *  Created on: Oct 4, 2025
 *      Author: krasz
 */


#include "timebase.h"
#include "stm32f7xx.h"
#include "cmsis_helpers.h"

#define CTRL_ENABLE		(1U<<0)
#define CTRL_TICKINT	(1U<<1)
#define CTRL_CLCKSRC	(1U<<2)
#define CTRL_COUNTFLAG	(1U<<16)

#define MAX_DELAY		 0xFFFFFFFF

volatile static uint32_t g_curr_tick;
volatile static uint32_t g_curr_tick_p;


/*Delay in milliseconds*/
void delay_ms(uint32_t delay)
{
	uint32_t tickstart =  get_tick();

    while((get_tick() - tickstart) < delay)
    {

    }
}

uint32_t get_tick(void)
{
	__disable_irq();
	g_curr_tick_p = g_curr_tick;
	__enable_irq();

	return g_curr_tick_p;

}
static void tick_increment(void)
{
	g_curr_tick ++;
}

void timebase_init(void)
{

	/*Disable global interrupts*/
	__disable_irq();

    /*Load the timer with number of clock cycles per millisecond*/
	SysTick->LOAD =  SYS_FREQ/1000 - 1;

    /*Clear SysTick current value register*/
	SysTick->VAL = 0;

    /*Select internal clock source*/
	SysTick->CTRL |= SysTick_CTRL_CLKSOURCE_Msk;

    /*Enable interrupt*/
	SysTick->CTRL |= SysTick_CTRL_TICKINT_Msk;

	/*Enable SysTick*/
	SysTick->CTRL |= SysTick_CTRL_ENABLE_Msk;

	/*Enable global interrupts*/
	__enable_irq();
}

void timebase_clean()
{
	SysTick->CTRL = 0;
}

void SysTick_Handler(void)
{
	tick_increment();

}
