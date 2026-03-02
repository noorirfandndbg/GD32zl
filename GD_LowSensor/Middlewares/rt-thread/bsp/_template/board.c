/*
 * Copyright (c) 2006-2019, RT-Thread Development Team
 *
 * SPDX-License-Identifier: Apache-2.0
 *
 * Change Logs:
 * Date           Author       Notes
 * 2021-05-24                  the first version
 */

#include <rthw.h>
#include <rtthread.h>

#include "gd32l23x.h"
#include "systick.h"

//#define TICK_PRIORITY 0x0FU /* 设置 Systick 为最低优先级 */

#if defined(RT_USING_USER_MAIN) && defined(RT_USING_HEAP)
/*
 * Please modify RT_HEAP_SIZE if you enable RT_USING_HEAP
 * the RT_HEAP_SIZE max value = (sram size - ZI size), 1024 means 1024 bytes
 */
#define RT_HEAP_SIZE (2*1024)
static rt_uint8_t rt_heap[RT_HEAP_SIZE];

RT_WEAK void *rt_heap_begin_get(void)
{
    return rt_heap;
}

RT_WEAK void *rt_heap_end_get(void)
{
    return rt_heap + RT_HEAP_SIZE;
}
#endif

void rt_os_tick_callback(void)
{
    rt_interrupt_enter();
    
    rt_tick_increase();

    rt_interrupt_leave();
}

/* cortex-m 架构使用 SysTick_Handler() */
void SysTick_Handler()
{
    rt_os_tick_callback();
}

/**
 * This function will initial your board.
 */
void rt_hw_board_init(void)
{
//#error "TODO 1: OS Tick Configuration."
    /* 
     * TODO 1: OS Tick Configuration
     * Enable the hardware timer and call the rt_os_tick_callback function
     * periodically with the frequency RT_TICK_PER_SECOND. 
     */
		/* 使能滴答定时器作为RT-Thread系统时钟 */
    SysTick_Config(SystemCoreClock / RT_TICK_PER_SECOND);
    /* Call components board initial (use INIT_BOARD_EXPORT()) */
#ifdef RT_USING_COMPONENTS_INIT
    rt_components_board_init();
#endif

#if defined(RT_USING_USER_MAIN) && defined(RT_USING_HEAP)
    rt_system_heap_init(rt_heap_begin_get(), rt_heap_end_get());
#endif
}

#ifdef RT_USING_CONSOLE
#include "gd32l23x_usart.h"
#endif
#ifdef RT_USING_CONSOLE
static int uart_init(void)
{
//    /* 使能GPIO和UART时钟 */
//    rcu_periph_clock_enable(RCU_GPIOB);
//    rcu_periph_clock_enable(RCU_USART2);
//    
//    /* 配置USART2 Tx (PB10)为复用推挽输出 */
//    gpio_init(GPIOB, GPIO_MODE_AF_PP, GPIO_OSPEED_50MHZ, GPIO_PIN_10);
//    /* 配置USRT2 Rx (PB11)为浮空输入 */
//    gpio_init(GPIOB, GPIO_MODE_IN_FLOATING, GPIO_OSPEED_50MHZ, GPIO_PIN_11);
//    
//    /* 配置USART2参数 */
//    usart_deinit(USART2);
//    usart_baudrate_set(USART2, 115200U);
//    usart_word_length_set(USART2, USART_WL_8BIT);
//    usart_stop_bit_set(USART2, USART_STB_1BIT);
//    usart_parity_config(USART2, USART_PM_NONE);
//    usart_hardware_flow_rts_config(USART2, USART_RTS_DISABLE);
//    usart_hardware_flow_cts_config(USART2, USART_CTS_DISABLE);
//    usart_receive_config(USART2, USART_RECEIVE_ENABLE);
//    usart_transmit_config(USART2, USART_TRANSMIT_ENABLE);
//    
//    /* 使能USART2 */
//    usart_enable(USART2);
    
    return 0;
}
INIT_BOARD_EXPORT(uart_init);

void rt_hw_console_output(const char *str)
{
//    rt_size_t i = 0;
////    rt_base_t level;
//    
// //   level = rt_hw_interrupt_disable();
//    
//    while (str[i] != '\0')
//    {
//        if (str[i] == '\n')
//        {
//					  usart_data_transmit(USART2, (uint8_t)'\r');
//            while (RESET == usart_flag_get(USART2, USART_FLAG_TBE));
//            
//        }
//        usart_data_transmit(USART2, (uint8_t)str[i]);
//        while (RESET == usart_flag_get(USART2, USART_FLAG_TBE));       
//        i++;
//    }
//    
//    while (RESET == usart_flag_get(USART2, USART_FLAG_TC));
}

#endif

