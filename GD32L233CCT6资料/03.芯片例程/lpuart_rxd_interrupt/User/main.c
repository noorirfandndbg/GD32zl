/*!
    \file    main.c
    \brief   lpuart_rxd_interrupt

    \version 2022-09-20, V1.0.21, firmware for GD32L23X
	
	\author  广州市元芯电子有限公司
	\site    www.meta-mcu.cn
	\site    meta-mcu.taobao.com/
*/

/*
    Copyright (c) 2022, META-MCU Inc.

    Redistribution and use in source and binary forms, with or without modification,
are permitted provided that the following conditions are met:

    1. Redistributions of source code must retain the above copyright notice, this
       list of conditions and the following disclaimer.
    2. Redistributions in binary form must reproduce the above copyright notice,
       this list of conditions and the following disclaimer in the documentation
       and/or other materials provided with the distribution.
    3. Neither the name of the copyright holder nor the names of its contributors
       may be used to endorse or promote products derived from this software without
       specific prior written permission.

    THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS"
AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE IMPLIED
WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE ARE DISCLAIMED.
IN NO EVENT SHALL THE COPYRIGHT HOLDER OR CONTRIBUTORS BE LIABLE FOR ANY DIRECT,
INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT
NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR
PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY,
WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR OTHERWISE)
ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED OF THE POSSIBILITY
OF SUCH DAMAGE.
*/

#include "gd32l23x.h"
#include "systick.h"

void lpuart_config()
{
	rcu_periph_clock_enable(RCU_GPIOA); // 使能GPIOA时钟，低功耗串口对应的PA2/PA3引脚在GPIOA
	rcu_periph_clock_enable(RCU_LPUART); // 使能低功耗串口时钟
	
	gpio_mode_set(GPIOA, GPIO_MODE_AF, GPIO_PUPD_PULLUP, GPIO_PIN_2); //PA2配置为复用模式，上拉
    gpio_output_options_set(GPIOA, GPIO_OTYPE_PP, GPIO_OSPEED_50MHZ, GPIO_PIN_2); //PA2配置为推挽输出，最高速率50MHz
	
	gpio_mode_set(GPIOA, GPIO_MODE_AF, GPIO_PUPD_PULLUP, GPIO_PIN_3); //PA3配置为复用模式，上拉
	gpio_output_options_set(GPIOA, GPIO_OTYPE_PP, GPIO_OSPEED_10MHZ, GPIO_PIN_3); //PA2配置为推挽输出，最高速率50MHz
	
	gpio_af_set(GPIOA, GPIO_AF_8, GPIO_PIN_2); //PA2 用作复用功能8（LPUART_TX）
	gpio_af_set(GPIOA, GPIO_AF_8, GPIO_PIN_3); //PA3 用作复用功能8（LPUART_RX）
	
	lpuart_deinit(); //将低功耗串口恢复为默认配置
    lpuart_word_length_set(USART_WL_8BIT); //将低功耗串口配置 字长 为 8BITS
    lpuart_stop_bit_set(USART_STB_1BIT); //将低功耗串口配置 停止位 为 1BIT
    lpuart_parity_config(USART_PM_NONE); //将低功耗串口配置 校验位 为 不校验
    lpuart_baudrate_set(115200U); //将低功耗串口配置 波特率 为 115200
    lpuart_transmit_config(USART_TRANSMIT_ENABLE); // 使能低功耗串口的发送功能
	lpuart_receive_config(LPUART_RECEIVE_ENABLE); // 使能低功耗串口的接收功能

    lpuart_enable(); // 使能低功耗串口
	
	lpuart_interrupt_enable(LPUART_INT_RBNE);
	
	nvic_irq_enable(LPUART_IRQn, 0);
}

int main(void)
{
	lpuart_config();
	
    while(1); //lpuart接收到数据进入中断，具体在gd32l23x_it.c中LPUART_IRQHandler()实现
	
	return 0;
}
