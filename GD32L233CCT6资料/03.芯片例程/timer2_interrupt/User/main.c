/*!
    \file    main.c
    \brief   timer2_interrupt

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

// 定时器2初始化函数
void timer2_config(void)
{
    timer_parameter_struct timer_initpara; //计时器基础结构体

    rcu_periph_clock_enable(RCU_TIMER2); //打开计时器1时钟

    timer_deinit(TIMER2); //将计时器1的所有配置初始化为默认配置
	
    timer_initpara.prescaler = 6400 - 1; //计时器预分频数 6400-1，预分频后，计时器的频率等于SystemCoreClock(64MHz)/6400 = 10KHz.
    timer_initpara.alignedmode = TIMER_COUNTER_EDGE; //计时器对其模式：数时钟边沿
    timer_initpara.counterdirection = TIMER_COUNTER_UP; //计时器计数方向：向上计时
    timer_initpara.period = 9999; //计时器溢出周期1000-1，因此计时器的溢出频率为 10KHz/10000=1Hz
    timer_initpara.clockdivision = TIMER_CKDIV_DIV1; //计时器时钟分频因子0
    timer_init(TIMER2, &timer_initpara); //用timer_initpara结构体初始化计时器2
	
	timer_interrupt_flag_clear(TIMER2, TIMER_INT_FLAG_UP); //清除定时器2向上计数溢出标志位
	timer_interrupt_enable(TIMER2, TIMER_INT_UP); //使能定时器2向上计数溢出标志位
	nvic_irq_enable(TIMER2_IRQn, 0); //配置TIMER2_IRQN中断到中断向量表
}

void led_config()
{
	rcu_periph_clock_enable(RCU_GPIOC); //打开GPIOC时钟
	gpio_mode_set(GPIOC, GPIO_MODE_OUTPUT, GPIO_PUPD_PULLUP, GPIO_PIN_13); //将PC13输出模式，设置上拉
	gpio_output_options_set(GPIOC, GPIO_OTYPE_PP, GPIO_OSPEED_50MHZ, GPIO_PIN_13); // 将PC13配置为推挽输出，最高支持50MHz
}

int main(void)
{
	systick_config(); // 初始化systick计时器
	
	led_config();
	
	timer2_config();
	
	timer_enable(TIMER2); //使能TIMER2计数
	
    while(1); //TIMER2计数溢出后进入中断，在gd32e23x_it.c中TIMER2_IRQHandler()实现具体内容
	
    return 0;
}
