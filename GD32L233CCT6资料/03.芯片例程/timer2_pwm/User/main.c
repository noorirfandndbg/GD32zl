/*!
    \file    main.c
    \brief   timer2_pwm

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

void timer2_pwm_config()
{
	rcu_periph_clock_enable(RCU_GPIOA); //打开GPIOA时钟
	rcu_periph_clock_enable(RCU_GPIOB); //打开GPIOB时钟
	
	// 配置PA6/PA7/PB0/PB1为复用输出（定时器2对应的输出通道）
	
	gpio_mode_set(GPIOA, GPIO_MODE_AF, GPIO_PUPD_NONE, GPIO_PIN_6); //将PA6配置为服用模式，没有上拉下拉
    gpio_output_options_set(GPIOA, GPIO_OTYPE_PP, GPIO_OSPEED_50MHZ, GPIO_PIN_6); //将PA6配置为推挽输出模式，最高速率50MHz
    gpio_af_set(GPIOA, GPIO_AF_1, GPIO_PIN_6); //将PA6配置为AF_1(TIMER2_CH0)
	
    gpio_mode_set(GPIOA, GPIO_MODE_AF, GPIO_PUPD_NONE, GPIO_PIN_7); //将PA7配置为服用模式，没有上拉下拉
    gpio_output_options_set(GPIOA, GPIO_OTYPE_PP, GPIO_OSPEED_50MHZ, GPIO_PIN_7); //将PA7配置为推挽输出模式，最高速率50MHz
    gpio_af_set(GPIOA, GPIO_AF_1, GPIO_PIN_7); //将PA6配置为AF_1(TIMER2_CH1)
	
	gpio_mode_set(GPIOB, GPIO_MODE_AF, GPIO_PUPD_NONE, GPIO_PIN_0); //将PB0配置为服用模式，没有上拉下拉
    gpio_output_options_set(GPIOB, GPIO_OTYPE_PP, GPIO_OSPEED_50MHZ, GPIO_PIN_0); //将PB0配置为推挽输出模式，最高速率50MHz
    gpio_af_set(GPIOB, GPIO_AF_1, GPIO_PIN_0); //将PB0配置为AF_1(TIMER2_CH2)
	
	gpio_mode_set(GPIOB, GPIO_MODE_AF, GPIO_PUPD_NONE, GPIO_PIN_1); //将PB0配置为服用模式，没有上拉下拉
    gpio_output_options_set(GPIOB, GPIO_OTYPE_PP, GPIO_OSPEED_50MHZ, GPIO_PIN_1); //将PB0配置为推挽输出模式，最高速率50MHz
    gpio_af_set(GPIOB, GPIO_AF_1, GPIO_PIN_1); //将PB0配置为AF_1(TIMER2_CH3)
	
    timer_parameter_struct timer_initpara; //计时器基础配置结构体timer_initpara
	timer_oc_parameter_struct timer_ocinitpara; //计时器输出配置结构体timer_ocinitpara

    rcu_periph_clock_enable(RCU_TIMER2); //打开计时器2时钟
    timer_deinit(TIMER2); //将计时器2的所有配置初始化为默认配置
    timer_struct_para_init(&timer_initpara); //初始化结构体timer_initpara为0
    timer_initpara.prescaler = 64-1; //计时器预分频数 64-1，预分频后，计时器的频率等于SystemCoreClock(64MHz)/64 = 1MHz
    timer_initpara.alignedmode = TIMER_COUNTER_EDGE; //计时器对其模式：数时钟边沿
    timer_initpara.counterdirection = TIMER_COUNTER_UP; //计时器计数方向：向上计时
    timer_initpara.period = 1000-1; //计时器溢出周期100-1，因此计时器的溢出频率为 1MHz/1000=1kHz
    timer_initpara.clockdivision = TIMER_CKDIV_DIV1; //计时器时钟分频因子0
    timer_init(TIMER2, &timer_initpara); //用timer_initpara结构体初始化计时器2

    timer_channel_output_struct_para_init(&timer_ocinitpara); //初始化结构体timer_ocinitpara为0

    timer_ocinitpara.outputstate = TIMER_CCX_ENABLE; //使能输出通道
	timer_ocinitpara.ocpolarity = TIMER_OC_POLARITY_HIGH; //pwm极性为高电平

    timer_channel_output_config(TIMER2, TIMER_CH_0, &timer_ocinitpara); //用timer_ocintpara结构体初始化计时器2通道0
    timer_channel_output_config(TIMER2, TIMER_CH_1, &timer_ocinitpara); //用timer_ocintpara结构体初始化计时器2通道1
    timer_channel_output_config(TIMER2, TIMER_CH_2, &timer_ocinitpara); //用timer_ocintpara结构体初始化计时器2通道2
	timer_channel_output_config(TIMER2, TIMER_CH_3, &timer_ocinitpara); //用timer_ocintpara结构体初始化计时器2通道3

    timer_channel_output_pulse_value_config(TIMER2, TIMER_CH_0, 199); //将定时器2的通道0的高电平时间设置为0-199个计数值(200/1000=20%)，生成20%为高电平的PWM信号
    timer_channel_output_mode_config(TIMER2, TIMER_CH_0, TIMER_OC_MODE_PWM0); //将定时器2的通道0配置为PWM0模式

    timer_channel_output_pulse_value_config(TIMER2, TIMER_CH_1, 399); //将定时器2的通道1的高电平时间设置为0-199个计数值(400/1000=20%)，生成40%为高电平的PWM信号
    timer_channel_output_mode_config(TIMER2, TIMER_CH_1, TIMER_OC_MODE_PWM0); //将定时器2的通道1配置为PWM0模式

    timer_channel_output_pulse_value_config(TIMER2, TIMER_CH_2, 599); //将定时器2的通道2的高电平时间设置为0-199个计数值(600/1000=20%)，生成60%为高电平的PWM信号
    timer_channel_output_mode_config(TIMER2, TIMER_CH_2, TIMER_OC_MODE_PWM0); //将定时器2的通道2配置为PWM0模式
	
    timer_channel_output_pulse_value_config(TIMER2, TIMER_CH_3, 799); //将定时器2的通道3的高电平时间设置为0-199个计数值(800/1000=20%)，生成80%为高电平的PWM信号
    timer_channel_output_mode_config(TIMER2, TIMER_CH_3, TIMER_OC_MODE_PWM0); //将定时器2的通道3配置为PWM0模式

    timer_enable(TIMER2); //使能定时器2
}

int main(void)
{
	timer2_pwm_config();

    while(1);
	
    return 0;
}