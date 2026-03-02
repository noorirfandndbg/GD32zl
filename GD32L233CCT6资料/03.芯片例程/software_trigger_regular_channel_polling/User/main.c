/*!
    \file    main.c
    \brief   adc_software_trigger_regular_channel_polling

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

uint16_t adc_value[4];

void gpio_config(void)
{
	rcu_periph_clock_enable(RCU_GPIOA);
    gpio_mode_set(GPIOA, GPIO_MODE_ANALOG, GPIO_PUPD_NONE, GPIO_PIN_0 | GPIO_PIN_1 | GPIO_PIN_2 | GPIO_PIN_3);
}

void adc_config(void)
{
	rcu_periph_clock_enable(RCU_ADC); //打开ADC0时钟
    rcu_adc_clock_config(RCU_ADCCK_APB2_DIV6); //将ADC时钟配置位APB2/8=13.5MHz，ADC最大时钟支持14MHz
	
	adc_deinit(); //将ADC0所有寄存器恢复至默认值

    adc_channel_length_config(ADC_REGULAR_CHANNEL, 1U); //单通道采集

    adc_external_trigger_source_config(ADC_REGULAR_CHANNEL, ADC_EXTTRIG_REGULAR_NONE); //外部触发源配置为软件触发
	
    adc_external_trigger_config(ADC_REGULAR_CHANNEL, ENABLE); //使能ADC的注入组通道

    adc_enable(); //使能ADC0
	
    delay_1ms(1U);
    
    adc_calibration_enable(); //进行ADC内部校准
}

uint16_t adc_channel_sample(uint8_t channel)
{
    adc_regular_channel_config(0U, channel, ADC_SAMPLETIME_239POINT5);
	
    adc_software_trigger_enable(ADC_REGULAR_CHANNEL);
	
    while(!adc_flag_get(ADC_FLAG_EOC));
	
    adc_flag_clear(ADC_FLAG_EOC);
	
    return (adc_regular_data_read());
}

int main(void)
{
    /* systick configuration */
    systick_config();
    /* GPIO configuration */
    gpio_config();

    adc_config();

    while(1) 
	{
        adc_value[0] = adc_channel_sample(ADC_CHANNEL_0);
        adc_value[1] = adc_channel_sample(ADC_CHANNEL_1);
        adc_value[2] = adc_channel_sample(ADC_CHANNEL_2);
        adc_value[3] = adc_channel_sample(ADC_CHANNEL_3);
    }
}



