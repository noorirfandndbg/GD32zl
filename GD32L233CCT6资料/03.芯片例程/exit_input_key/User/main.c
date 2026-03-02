/*!
    \file    main.c
    \brief   exit_input_key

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

int key_count;

void key_gpio_init()
{
	rcu_periph_clock_enable(RCU_GPIOA); //打开GPIOA时钟
	gpio_mode_set(GPIOA, GPIO_MODE_INPUT, GPIO_PUPD_PULLUP, GPIO_PIN_8); //将PA8配置为上拉输入
}

void key_exit_init()
{
	rcu_periph_clock_enable(RCU_SYSCFG);
	
    syscfg_exti_line_config(EXTI_SOURCE_GPIOA, EXTI_SOURCE_PIN8); //将PA8配置到中断向量中

    exti_init(EXTI_8, EXTI_INTERRUPT, EXTI_TRIG_FALLING); //配置中断向量8为下降沿触发、中断模式
    exti_interrupt_flag_clear(EXTI_8); //清空中断向量8对应的标志位
}

void nvic_init()
{
    nvic_irq_enable(EXTI5_9_IRQn, 1U); //使能中断向量EXTI5_9_IRQn，配置为优先级1 
}

int main(void)
{
	systick_config(); // 初始化systick计时器
	key_gpio_init();
	key_exit_init();
	nvic_init();
	
    while(1); //处理按键输入EXIT函数在 gd32l23x_it.c中
	
    return 0;
}
