/*!
    \file    main.c
    \brief   adc_regular_continuous_dma_multi_channel

    \version 2021-08-04, V1.0.0, firmware for GD32L23x
*/

/*
    Copyright (c) 2021, GigaDevice Semiconductor Inc.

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

uint16_t adc_value[8];

void gpio_config(void)
{
	rcu_periph_clock_enable(RCU_GPIOA); //打开GPIOA时钟
    gpio_mode_set(GPIOA, GPIO_MODE_ANALOG, GPIO_PUPD_NONE, GPIO_PIN_0|GPIO_PIN_1|GPIO_PIN_2|GPIO_PIN_3|GPIO_PIN_4|GPIO_PIN_5|GPIO_PIN_6|GPIO_PIN_7); //将PA0至PA7初始化为模拟输入模式
}

void dma_config(void)
{
	rcu_periph_clock_enable(RCU_DMA); //使能DMA时钟

    dma_parameter_struct dma_data_parameter; // DMA初始化结构体
    
    dma_deinit(DMA_CH0); // 初始化DMA结构体为默认值
    
	dma_data_parameter.direction = DMA_PERIPHERAL_TO_MEMORY; //DMA方向：外设（ADC）到内存（adc_value数组）
    dma_data_parameter.periph_addr = (uint32_t)(&ADC_RDATA); // 外设地址：ADC规则组的采集数据存储在ADC_RDATA(X)中
    dma_data_parameter.periph_inc = DMA_PERIPH_INCREASE_DISABLE; //ADC_RDATA(X)地址不会变动，因此不需要外设地址不需要自增
	dma_data_parameter.periph_width = DMA_PERIPHERAL_WIDTH_16BIT; //外设数据长度：16Bits = ADC采集数据长度
    dma_data_parameter.memory_addr = (uint32_t)(adc_value);  // 内存地址：adc_value数组的地址
    dma_data_parameter.memory_inc = DMA_MEMORY_INCREASE_ENABLE; //adc_value数组每次填充1个元素，需要设置为地址自增
    dma_data_parameter.memory_width = DMA_MEMORY_WIDTH_16BIT;  //内存数据长度：16Bits = adc_value[]每个元素的长度
	dma_data_parameter.request = DMA_REQUEST_ADC;
    
    dma_data_parameter.number = 8; //8通道采集ADC存到长度为8的数组
	
    dma_data_parameter.priority = DMA_PRIORITY_HIGH; //设置DMA优先级
	
    dma_init(DMA_CH0, &dma_data_parameter); //使用DMA初始化结构体对DMA0的通道CH0进行初始化

    dma_circulation_enable(DMA_CH0); // 使能DMA循环模式

    dma_channel_enable(DMA_CH0); // 使能DMA的通道CH0
}

void adc_config(void)
{
	rcu_periph_clock_enable(RCU_ADC); //打开ADC时钟
	rcu_adc_clock_config(RCU_ADCCK_APB2_DIV6); //将ADC时钟配置位APB2 / 6 = 12MHz，ADC最大时钟支持14MHz

    adc_deinit(); //将ADC0所有寄存器恢复至默认值

    adc_data_alignment_config(ADC_DATAALIGN_RIGHT); //设置AD采集数据格式为右对齐（LSB对齐）

    adc_channel_length_config(ADC_REGULAR_CHANNEL, 8); //配置规则组通道长度为8
	
	adc_special_function_config(ADC_SCAN_MODE, ENABLE); //开启扫描模式，软件触发一次，自动扫描CH0->CH7
	adc_special_function_config(ADC_CONTINUOUS_MODE, ENABLE); //开启循环模式，软件手动触发一次后，后续会自动重复触发
 
    adc_regular_channel_config(0, ADC_CHANNEL_0, ADC_SAMPLETIME_55POINT5); //规则组通道配置：ADC_CH0 -> ADC_CHANNEL_0，采样周期为239.5个周期
    adc_regular_channel_config(1, ADC_CHANNEL_1, ADC_SAMPLETIME_55POINT5); //规则组通道配置：ADC_CH1 -> ADC_CHANNEL_1，采样周期为239.5个周期
    adc_regular_channel_config(2, ADC_CHANNEL_2, ADC_SAMPLETIME_55POINT5); //规则组通道配置：ADC_CH2 -> ADC_CHANNEL_2，采样周期为239.5个周期
    adc_regular_channel_config(3, ADC_CHANNEL_3, ADC_SAMPLETIME_55POINT5); //规则组通道配置：ADC_CH3 -> ADC_CHANNEL_3，采样周期为239.5个周期
    adc_regular_channel_config(4, ADC_CHANNEL_4, ADC_SAMPLETIME_55POINT5); //规则组通道配置：ADC_CH4 -> ADC_CHANNEL_4，采样周期为239.5个周期
    adc_regular_channel_config(5, ADC_CHANNEL_5, ADC_SAMPLETIME_55POINT5); //规则组通道配置：ADC_CH5 -> ADC_CHANNEL_5，采样周期为239.5个周期
    adc_regular_channel_config(6, ADC_CHANNEL_6, ADC_SAMPLETIME_55POINT5); //规则组通道配置：ADC_CH6 -> ADC_CHANNEL_6，采样周期为239.5个周期
    adc_regular_channel_config(7, ADC_CHANNEL_7, ADC_SAMPLETIME_55POINT5); //规则组通道配置：ADC_CH7 -> ADC_CHANNEL_7，采样周期为239.5个周期

    adc_external_trigger_source_config(ADC_REGULAR_CHANNEL, ADC_EXTTRIG_REGULAR_NONE); //外部触发源配置为软件触发
	
    adc_external_trigger_config(ADC_REGULAR_CHANNEL, ENABLE); //使能ADC0的规则组通道

    adc_enable(); //使能ADC
	
    delay_1ms(1); //等待一段时间，ADC初始时需要进行内部校准，手册中标明需要等待14个ADCCLK以上

    adc_calibration_enable(); //进行ADC内部校准

    adc_dma_mode_enable(); //使能ADC的DMA模式
}

int main(void)
{
	systick_config();  
    gpio_config();
    dma_config();
    adc_config();
	adc_software_trigger_enable(ADC_REGULAR_CHANNEL); //对ADC0的规则组通道进行采集

    while(1);
}
