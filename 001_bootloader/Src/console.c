/*
 * console.c
 *
 *  Created on: Oct 4, 2025
 *      Author: krasz
 */


#include "console.h"
#include "timebase.h"
#include "stm32f7xx.h"
#include "cmsis_helpers.h"
#include <stddef.h>


static uint16_t compute_uart_bd(uint32_t periph_clk, uint32_t baudrate)
{
	return((periph_clk + (baudrate/2U))/baudrate);
}

static void uart_set_baudrate(uint32_t periph_clk,uint32_t baudrate)
{
	USART3->BRR = compute_uart_bd(periph_clk,baudrate);
}

void uart_init()
{
	/*Enable clock access to GPIOD*/
	RCC->AHB1ENR |= RCC_AHB1ENR_GPIODEN;

	/*Set the mode of PD8 (TX) and PD9 (RX) to alternate function mode*/
	FILL_REG(GPIOD->MODER, GPIO_MODER_MODER8, GPIO_MODER_AF);
	FILL_REG(GPIOD->MODER, GPIO_MODER_MODER9, GPIO_MODER_AF);

	/*Set alternate function type to AF7 (USART3_TX, USART3_RX)*/
	FILL_REG(GPIOD->AFR[1], GPIO_AFRH_AFRH0, 7); // PD8
	FILL_REG(GPIOD->AFR[1], GPIO_AFRH_AFRH1, 7); // PD9

	/*Enable clock access to UART3*/
    RCC->APB1ENR |= RCC_APB1ENR_USART3EN;

	/*Configure uart baudrate*/
     uart_set_baudrate(APB1_CLK, CONFIG_UART_BAUDRATE);

	/*Configure transfer direction*/
     USART3->CR1 = USART_CR1_TE | USART_CR1_RE;

	/*Enable UART Module*/
     USART3->CR1 |= USART_CR1_UE;
}

void uart_disable()
{
	/*Turn-off UART*/
	USART3->CR1 = 0;

	/*Disable clock access to UART3*/
	RCC->APB1ENR &= ~RCC_APB1ENR_USART3EN;

	/*Set the mode of PD8 (TX) and PD9 (RX) to input*/
	FILL_REG(GPIOD->MODER, GPIO_MODER_MODER8, GPIO_MODER_INPUT);
	FILL_REG(GPIOD->MODER, GPIO_MODER_MODER9, GPIO_MODER_INPUT);


	/*Enable clock access to GPIOD*/
	RCC->AHB1ENR |= RCC_AHB1ENR_GPIODEN;
}

static void uart_write(int ch)
{
	/*Make sure transmit data register is empty*/
	while(!(USART3->ISR & USART_ISR_TXE)){}

	/*Write to transmit data register*/
	USART3->TDR =(ch & 0xFF);
}

Dev_Status_t console_write_ch(char c)
{
	uart_write(c);
	return DEV_OK;
}

Dev_Status_t console_write(char* c)
{
	while (*c)
	{
		uart_write(*c);
		c++;
	}
	return DEV_OK;
}

Dev_Status_t console_read(char* dst, uint32_t timeout_ms)
{
	uint32_t start_tick = get_tick();

    /* Wait until receive data register is not empty */
    while(!(USART3->ISR & USART_ISR_RXNE))
    {
    	if (timeout_ms>0)
    	{
    		uint32_t current_tick = get_tick();
    		if (current_tick - start_tick > timeout_ms)
    		{
    			return DEV_TIMEOUT;
    		}
    	}
    }

    /* Read received data */
    if (dst!=NULL)
    {
    	*dst=(USART3->RDR & 0xFF);
    }
    return DEV_OK;
}

Dev_Status_t console_read_str(char* dst, uint32_t timeout_ms)
{
	int cnt = 0;
	while(1)
	{
		Dev_Status_t status = console_read(dst+cnt, timeout_ms);
		if (status!=DEV_OK)
		{
			return status;
		}

		if (*dst==0)
		{
			break;
		}

		dst++;
	}

	return DEV_OK;
}
