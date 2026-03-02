/*!
    \file    main.c
    \brief   adc_inserted_software_trigger_temperature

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

void adc_config(void)
{
    rcu_periph_clock_enable(RCU_ADC); //打开ADC时钟
    rcu_adc_clock_config(RCU_ADCCK_APB2_DIV6); //将ADC时钟配置位APB2 / 6=12MHz，ADC最大时钟支持14MHz
	
    adc_deinit(); //将ADC0所有寄存器恢复至默认值
	
    adc_data_alignment_config(ADC_DATAALIGN_RIGHT); //设置AD采集数据格式为右对齐（LSB对齐）
	
	adc_channel_16_to_19(ADC_TEMP_CHANNEL_SWITCH, ENABLE); //使能内部温度传感器
    
    adc_channel_length_config(ADC_INSERTED_CHANNEL, 1); //配置注入式通道长度为1

    adc_inserted_channel_config(0, ADC_CHANNEL_16, ADC_SAMPLETIME_239POINT5); //注入式通道配置：ADC_CH0 -> ADC_CHANNEL_16，采样周期为239.5个周期

    adc_external_trigger_source_config(ADC_INSERTED_CHANNEL, ADC_EXTTRIG_INSERTED_NONE); //外部触发源配置为软件触发
 
    adc_external_trigger_config(ADC_INSERTED_CHANNEL, ENABLE); //使能ADC0的注入式通道
    
    adc_enable(); //使能ADC0
	
    delay_1ms(1); //等待一段时间，ADC初始时需要进行内部校准，手册中标明需要等待14个ADCCLK以上
    
    adc_calibration_enable(); //进行ADC内部校准
}

#define ADC_TEMP_CALIBRATION_VALUE          REG16(0x1FFFF7F8)
float temperature;
int32_t value;

int main(void)
{
	systick_config();
	adc_config();
	
    while(1)
	{
		delay_1ms(1000); //每隔1秒进行一次ADC采集
		
        adc_software_trigger_enable(ADC_INSERTED_CHANNEL); //对ADC0的注入式通道进行采集

		value = (int32_t)ADC_TEMP_CALIBRATION_VALUE;
        temperature = ((float)((int32_t)ADC_IDATA0 - value) * 3.3f / 4095 * 1000 / 3.3f) + 30; //将采集到的数据换算为芯片内部温度值
	}
	
    return 0;
}
