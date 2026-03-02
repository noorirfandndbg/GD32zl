/*!
    \file    main.c
    \brief   dma_memory_to_memory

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

#define DATA_NUM (8)
unsigned char src_array[DATA_NUM] = {0x00, 0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07}; //源数组数组
unsigned char dst_array[DATA_NUM]; //目标数组

int main(void)
{
	systick_config(); // 初始化Systick时钟
	
	dma_parameter_struct dma_init_struct; // DMA初始化结构体
	
	rcu_periph_clock_enable(RCU_DMA); // 使能DMA时钟
	dma_struct_para_init(&dma_init_struct); // 初始化DMA结构体为默认值
	dma_init_struct.direction = DMA_PERIPHERAL_TO_MEMORY; // GD32没有MEMORY_TO_MEMORY模式，故使用DMA_PERIPHERAL_TO_MEMORY代替，下面通过dma_memory_to_memory_enable设置MEMORY_TO_MEMORY模式
	dma_init_struct.memory_addr = (uint32_t)dst_array; // memory地址（外设->内存，目标地址是memory地址）
	dma_init_struct.memory_inc = DMA_MEMORY_INCREASE_ENABLE; //memory地址增量模式
	dma_init_struct.memory_width = DMA_MEMORY_WIDTH_8BIT; // DMA位宽 8位
	dma_init_struct.number = DATA_NUM; // DMA一共要传输的数量
	dma_init_struct.periph_addr = (uint32_t)src_array; // 外设地址（外设->内存，目标地址是外设地址）
	dma_init_struct.periph_inc = DMA_PERIPH_INCREASE_ENABLE; //外设地址增量模式
	dma_init_struct.periph_width = DMA_PERIPHERAL_WIDTH_8BIT; // DMA位宽 8位
	dma_init_struct.priority = DMA_PRIORITY_ULTRA_HIGH; //设置DMA优先级
	dma_init(DMA_CH1, &dma_init_struct); //使用DMA初始化结构体对DMA的通道CH1进行初始化
	
	dma_circulation_disable(DMA_CH1); // 禁用DMA循环模式
	dma_memory_to_memory_enable(DMA_CH1); // 使能MEMORY_TO_MEMORY模式
	
	dma_channel_enable(DMA_CH1); // 使能DMA的通道CH1
	
    while(1);
    return 0;
}
