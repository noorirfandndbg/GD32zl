/*!
    \file    main.c
    \brief   lpuart_txd_printf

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
#include <stdio.h>

void lpuart_config()
{
	rcu_periph_clock_enable(RCU_GPIOA); // 使能GPIOA时钟，串口0对应的PA9引脚在GPIOA
	rcu_periph_clock_enable(RCU_LPUART); // 使能低功耗串口0时钟
	
	gpio_mode_set(GPIOA, GPIO_MODE_AF, GPIO_PUPD_PULLUP, GPIO_PIN_2); //PA9配置为复用模式，上拉
    gpio_output_options_set(GPIOA, GPIO_OTYPE_PP, GPIO_OSPEED_50MHZ, GPIO_PIN_2); //PA9配置为推挽输出，最高速率50MHz
	
	gpio_af_set(GPIOA, GPIO_AF_8, GPIO_PIN_2); //PA9 用作复用功能8（LPUART_TX）
	
	lpuart_deinit(); //将低功耗串口恢复为默认配置
    lpuart_word_length_set(USART_WL_8BIT); //将低功耗串口配置 字长 为 8BITS
    lpuart_stop_bit_set(USART_STB_1BIT); //将低功耗串口配置 停止位 为 1BIT
    lpuart_parity_config(USART_PM_NONE); //将低功耗串口配置 校验位 为 不校验
    lpuart_baudrate_set(115200U); //将低功耗串口配置 波特率 为 115200
    lpuart_transmit_config(USART_TRANSMIT_ENABLE); // 使能低功耗串口的发送功能

    lpuart_enable(); // 使能低功耗串口
}

int main(void)
{
	lpuart_config();
	
	printf("GD32L233CCT6 LPUART TEST.\n");
	
    while(1);
	
	return 0;
}

int fputc(int ch, FILE *f)
{
    lpuart_data_transmit((uint8_t)ch);
    while(RESET == lpuart_flag_get(LPUART_FLAG_TBE));

    return ch;
}
