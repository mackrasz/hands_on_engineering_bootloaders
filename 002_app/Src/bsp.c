/*
 * min_bsp.c
 *
 *  Created on: Sep 28, 2025
 *      Author: krasz
 */
#include <bsp.h>
#include "stm32f7xx.h"
#include "cmsis_helpers.h"
#include <stddef.h>

#define SYS_FREQ				16000000
#define APB1_CLK				SYS_FREQ

static uint16_t compute_uart_bd(uint32_t periph_clk, uint32_t baudrate)
{
	return((periph_clk + (baudrate/2U))/baudrate);
}

static void uart_set_baudrate(uint32_t periph_clk,uint32_t baudrate)
{
	USART3->BRR = compute_uart_bd(periph_clk,baudrate);
}

static void uart_init()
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

static void uart_write(int ch)
{
	/*Make sure transmit data register is empty*/
	while(!(USART3->ISR & USART_ISR_TXE)){}

	/*Write to transmit data register*/
	USART3->TDR =(ch & 0xFF);
}

__attribute__((always_inline, optimize("O2")))
static inline void delay_cycles(uint32_t cycles)
{
    if (!cycles) return;

    if (cycles) {
        __asm volatile(
            "1:             \n"
            "   subs %0,%0,#1 \n"
            "   bne  1b      \n"
            : "+r"(cycles)
            :
            : "cc"
        );
    }
}

void delay_ms(uint32_t num)
{
	delay_cycles(SYS_FREQ/1000*num);
}

consoleStatus_t console_write_ch(char c)
{
	uart_write(c);
	return OK;
}

consoleStatus_t console_write(char* c)
{
	while (*c)
	{
		uart_write(*c);
		c++;
	}
	return OK;
}

consoleStatus_t console_read(char* dst, uint32_t timeout_ms)
{
	uint32_t cnt = 0;
    /* Wait until receive data register is not empty */
    while(!(USART3->ISR & USART_ISR_RXNE))
    {
    	delay_ms(100);
    	if (timeout_ms>0)
    	{
    		cnt++;
    		if (cnt>=timeout_ms/100)
    		{
    			return TIMEOUT;
    		}
    	}
    }

    /* Read received data */
    if (dst!=NULL)
    {
    	*dst=(USART3->RDR & 0xFF);
    }
    return OK;
}

int __io_putchar(int ch)
{
	uart_write(ch);
	return ch;
}

void bsp_init()
{
	uart_init();
}
