/*!
    \file    main.c
    \brief   timer2_capture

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

void timer1_pwm_config()
{
	rcu_periph_clock_enable(RCU_GPIOA); //打开GPIOA时钟
	
	gpio_mode_set(GPIOA, GPIO_MODE_AF, GPIO_PUPD_NONE, GPIO_PIN_1); //将PA1配置为服用模式，没有上拉下拉
    gpio_output_options_set(GPIOA, GPIO_OTYPE_PP, GPIO_OSPEED_50MHZ, GPIO_PIN_1); //将PA1配置为推挽输出模式，最高速率50MHz
    gpio_af_set(GPIOA, GPIO_AF_1, GPIO_PIN_1); //将PA1配置为AF_1(TIMER2_CH0)
	
    timer_parameter_struct timer_initpara; //计时器基础配置结构体timer_initpara
	timer_oc_parameter_struct timer_ocinitpara; //计时器输出配置结构体timer_ocinitpara

    rcu_periph_clock_enable(RCU_TIMER1); //打开计时器1时钟
    timer_deinit(TIMER1); //将计时器2的所有配置初始化为默认配置
    timer_struct_para_init(&timer_initpara); //初始化结构体timer_initpara为0
    timer_initpara.prescaler = 640-1; //计时器预分频数 64-1，预分频后，计时器的频率等于SystemCoreClock(64MHz)/640 = 100k
    timer_initpara.alignedmode = TIMER_COUNTER_EDGE; //计时器对其模式：数时钟边沿
    timer_initpara.counterdirection = TIMER_COUNTER_UP; //计时器计数方向：向上计时
    timer_initpara.period = 20-1; //计时器溢出周期100-1，因此计时器的溢出频率为 100kHz/20=5kHz
    timer_initpara.clockdivision = TIMER_CKDIV_DIV1; //计时器时钟分频因子0
    timer_init(TIMER1, &timer_initpara); //用timer_initpara结构体初始化计时器2

    timer_channel_output_struct_para_init(&timer_ocinitpara); //初始化结构体timer_ocinitpara为0

    timer_ocinitpara.outputstate = TIMER_CCX_ENABLE; //使能输出通道
	timer_ocinitpara.ocpolarity = TIMER_OC_POLARITY_HIGH; //pwm极性为高电平

    timer_channel_output_config(TIMER1, TIMER_CH_1, &timer_ocinitpara); //用timer_ocintpara结构体初始化计时器2通道1

    timer_channel_output_pulse_value_config(TIMER1, TIMER_CH_1, 4); //将定时器1的通道1的高电平时间设置为0-199个计数值(400/1000=20%)，生成40%为高电平的PWM信号
    timer_channel_output_mode_config(TIMER1, TIMER_CH_1, TIMER_OC_MODE_PWM0); //将定时器1的通道1配置为PWM0模式

    timer_enable(TIMER1); //使能定时器1
}

void timer2_capture()
{
/* TIMER2 configuration: PWM input mode ------------------------
     the external signal is connected to TIMER2 CH0 pin(PA6)
     the rising edge is used as active edge
     the TIMER2 CH0CV is used to compute the frequency value 
     the TIMER2 CH1CV is used to compute the duty cycle value
------------------------------------------------------------ */
	rcu_periph_clock_enable(RCU_GPIOA); //打开GPIOA时钟
	
	gpio_mode_set(GPIOA, GPIO_MODE_AF, GPIO_PUPD_NONE, GPIO_PIN_6); //将PA6配置为复用模式，没有上拉下拉
    gpio_output_options_set(GPIOA, GPIO_OTYPE_PP, GPIO_OSPEED_50MHZ, GPIO_PIN_6); //将PA6配置为推挽模式，最高速率50MHz
    gpio_af_set(GPIOA, GPIO_AF_1, GPIO_PIN_6); //将PA6配置为AF_1(TIMER2_CH0)
	
	timer_ic_parameter_struct timer_icinitpara; //计时器基础配置结构体timer_initpara
    timer_parameter_struct timer_initpara; //计时器输出配置结构体timer_ocinitpara

    rcu_periph_clock_enable(RCU_TIMER2); //打开计时器2时钟
    timer_deinit(TIMER2); //将计时器2的所有配置初始化为默认配置
    timer_struct_para_init(&timer_initpara); //初始化结构体timer_initpara为0

    timer_initpara.prescaler = 64 - 1; //计时器预分频数 72-1，预分频后，计时器的频率等于SystemCoreClock(72MHz)/72 = 72MHz
    timer_initpara.alignedmode = TIMER_COUNTER_EDGE; // 对齐模式：边沿计数模式
    timer_initpara.counterdirection = TIMER_COUNTER_UP; //计数方向：向上计数
    timer_initpara.period = 65535; //定时器溢出时间65536
    timer_initpara.clockdivision = TIMER_CKDIV_DIV1; //定时器时钟分频，不分频
    timer_init(TIMER2, &timer_initpara); //用timer_initpara结构体初始化TIMER2寄存器

    timer_channel_input_struct_para_init(&timer_icinitpara); //初始化结构体timer_icinitpara为0
    timer_icinitpara.icpolarity  = TIMER_IC_POLARITY_RISING; //通道输入极性：采集上升沿输入
    timer_icinitpara.icselection = TIMER_IC_SELECTION_DIRECTTI; //通道输入模式：直接将输入信号进行捕获
    timer_icinitpara.icprescaler = TIMER_IC_PSC_DIV1; // 通道输入捕获预分频：不分频
    timer_icinitpara.icfilter = 0x0; //通道输入捕获滤波：0
    timer_input_pwm_capture_config(TIMER2, TIMER_CH_0, &timer_icinitpara); //用timer_icinitpara结构体初始化TIMER2_CH0的输入捕获寄存器

    timer_input_trigger_source_select(TIMER2, TIMER_SMCFG_TRGSEL_CI0FE0); //TIMER2输入触发源选择：CI0FE0（从定时器结构框图可以看出外部触发源）
    timer_slave_mode_select(TIMER2, TIMER_SLAVE_MODE_RESTART); //TIMER2从模式：从复位模式

    timer_master_slave_mode_config(TIMER2, TIMER_MASTER_SLAVE_MODE_ENABLE); //TIMER2主从模式：使能主从模式
    timer_auto_reload_shadow_enable(TIMER2); //使能TIMER2自动重载影子
    timer_interrupt_flag_clear(TIMER2, TIMER_INT_FLAG_CH0); //清空TIMER2_CH0的中断标志位
    timer_interrupt_enable(TIMER2, TIMER_INT_CH0); //使能TIMER2_CH0中断标志位
	
	nvic_irq_enable(TIMER2_IRQn, 0); //配置TIMER2_IRQn中断等级

    timer_enable(TIMER2); //使能TIMER2
}

int main(void)
{

	timer1_pwm_config();
	
	timer2_capture();

    while(1);
	
    return 0;
}
