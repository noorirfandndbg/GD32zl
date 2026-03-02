/*!
    \file    main.c
    \brief   fwdgt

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
#include "stdio.h"

void usart0_config()
{
	rcu_periph_clock_enable(RCU_GPIOA); // 使能GPIOA时钟，串口0对应的PA9引脚在GPIOA
	rcu_periph_clock_enable(RCU_USART0); // 使能串口0时钟
	
	gpio_mode_set(GPIOA, GPIO_MODE_AF, GPIO_PUPD_PULLUP, GPIO_PIN_9); //PA9配置为复用模式，上拉
    gpio_output_options_set(GPIOA, GPIO_OTYPE_PP, GPIO_OSPEED_50MHZ, GPIO_PIN_9); //PA9配置为推挽输出，最高速率50MHz
	
	gpio_af_set(GPIOA, GPIO_AF_7, GPIO_PIN_9); //PA9 用作复用功能1（USART0_TX）
	
	usart_deinit(USART0); //将串口0恢复为默认配置
    usart_word_length_set(USART0, USART_WL_8BIT); //将串口0配置 字长 为 8BITS
    usart_stop_bit_set(USART0, USART_STB_1BIT); //将串口0配置 停止位 为 1BIT
    usart_parity_config(USART0, USART_PM_NONE); //将串口0配置 校验位 为 不校验
    usart_baudrate_set(USART0, 115200U); //将串口0配置 波特率 为 115200
    usart_transmit_config(USART0, USART_TRANSMIT_ENABLE); // 使能串口0的发送功能

    usart_enable(USART0); // 使能串口0
}

void fwdgt_init()
{
	rcu_osci_on(RCU_IRC32K); // 使能内部32K时钟，独立看门狗定时器时钟依赖于内部32K时钟
	
	while(SUCCESS != rcu_osci_stab_wait(RCU_IRC32K)); // 等待振荡器稳定标志成功
	
	fwdgt_config(500, FWDGT_PSC_DIV64); // 将FWDGT时钟设置为内部振荡器(IRC)时钟的64分频，32KHz(IRC40K) / 64 = 0.5 KHz，周期为2ms，定时器溢出值为500，周期为1000ms
	
	fwdgt_enable();
}

int main(void)
{
	systick_config();
	
    usart0_config();
	
    if(RESET != rcu_flag_get(RCU_FLAG_FWDGTRST))
	{
		printf("the system has resumed from FWDGT reset");
	}
	
	fwdgt_init();
	
    while(1)
	{
		delay_1ms(999);
		fwdgt_counter_reload();
		printf("Feed FWDGT.\n");
	}
	
    return 0;
}

int fputc(int ch, FILE *f)
{
    usart_data_transmit(USART0, (uint8_t) ch);
    while(RESET == usart_flag_get(USART0, USART_FLAG_TBE));
    return ch;
}
