/**
  ******************************************************************************
  * @file    board.c
  * @brief   RT-Thread Nano 板级初始化
  * @note    实现 rt_hw_board_init()，配置时钟、SysTick、堆
  ******************************************************************************
  */

/* Private includes ----------------------------------------------------------*/
#include <rthw.h>
#include <rtthread.h>
#include "hal_types.h"
#include "gd32l23x.h"
#include "board.h"
#include "sys_clock.h"

/* Private define ------------------------------------------------------------*/

/** @brief SysTick 频率 — 与 RT-Thread RT_TICK_PER_SECOND 一致 */
#define BOARD_SYSTICK_FREQ      RT_TICK_PER_SECOND

/* Private variables ---------------------------------------------------------*/

#if defined(RT_USING_USER_MAIN) && defined(RT_USING_HEAP)
/** @brief RT-Thread 堆内存区 */
static rt_uint8_t s_rt_heap[RT_HEAP_SIZE];

RT_WEAK void *rt_heap_begin_get(void)
{
    return s_rt_heap;
}

RT_WEAK void *rt_heap_end_get(void)
{
    return s_rt_heap + RT_HEAP_SIZE;
}
#endif

/* Private function prototypes -----------------------------------------------*/
static void board_systick_init(void);

#ifdef RT_USING_CONSOLE
static int board_uart_init(void);
#endif

/* Private user code ---------------------------------------------------------*/

/**
 * @brief  RT-Thread OS Tick 回调
 * @note   在 SysTick_Handler 中调用
 */
void rt_os_tick_callback(void)
{
    rt_interrupt_enter();
    rt_tick_increase();
    rt_interrupt_leave();
}

/**
 * @brief  SysTick 中断服务函数
 * @note   覆盖 weak 定义，驱动 RT-Thread 时基
 */
void SysTick_Handler(void)
{
    rt_os_tick_callback();
}

/**
 * @brief  RT-Thread 板级硬件初始化
 * @note   在调度器启动前执行
 *
 * 初始化顺序:
 *   1. 系统时钟 (64MHz PLL ← HXTAL 8MHz)
 *   2. SysTick  (1kHz, 驱动 RT-Thread 调度)
 *   3. 堆内存   (RT-Thread 动态内存管理)
 */
void rt_hw_board_init(void)
{
    /* ---- 1. 系统时钟配置 ---- */
    sys_clock_init();

    /* ---- 2. SysTick 配置 ---- */
    board_systick_init();

    /* ---- 3. 组件板级初始化 ---- */
#ifdef RT_USING_COMPONENTS_INIT
    rt_components_board_init();
#endif

    /* ---- 4. 堆初始化 ---- */
#if defined(RT_USING_USER_MAIN) && defined(RT_USING_HEAP)
    rt_system_heap_init(rt_heap_begin_get(), rt_heap_end_get());
#endif
}

/**
 * @brief  配置 SysTick 定时器
 * @note   产生 1ms 中断 (1000Hz)
 */
static void board_systick_init(void)
{
    /* SysTick = SystemCoreClock / RT_TICK_PER_SECOND */
    SysTick_Config(SystemCoreClock / BOARD_SYSTICK_FREQ);

    /* SysTick 中断优先级设为最低 (利于 PendSV 切换) */
    NVIC_SetPriority(SysTick_IRQn, 0xFFU);
}

/* ==================== 控制台输出 ==================== */

#ifdef RT_USING_CONSOLE

/** @brief 调试串口波特率 */
#define CONSOLE_BAUDRATE        115200U

/** @brief LPUART TX GPIO (PB10, AF2) */
#define CONSOLE_TX_PORT         GPIOB
#define CONSOLE_TX_PIN          GPIO_PIN_10
#define CONSOLE_TX_RCU          RCU_GPIOB
#define CONSOLE_TX_AF           GPIO_AF_2

/** @brief LPUART RX GPIO (PB11, AF2) */
#define CONSOLE_RX_PORT         GPIOB
#define CONSOLE_RX_PIN          GPIO_PIN_11
#define CONSOLE_RX_RCU          RCU_GPIOB
#define CONSOLE_RX_AF           GPIO_AF_2

/**
 * @brief  初始化调试串口 LPUART
 * @return 0-成功
 * @note   PB10(TX) PB11(RX), 115200-8-N-1
 */
static int board_uart_init(void)
{
    /* 使能时钟 */
    rcu_periph_clock_enable(CONSOLE_TX_RCU);
    rcu_periph_clock_enable(CONSOLE_RX_RCU);
    rcu_periph_clock_enable(RCU_LPUART);

    /* TX: PB10 复用推挽 */
    gpio_af_set(CONSOLE_TX_PORT, CONSOLE_TX_AF, CONSOLE_TX_PIN);
    gpio_mode_set(CONSOLE_TX_PORT, GPIO_MODE_AF,
                  GPIO_PUPD_PULLUP, CONSOLE_TX_PIN);
    gpio_output_options_set(CONSOLE_TX_PORT, GPIO_OTYPE_PP,
                            GPIO_OSPEED_10MHZ, CONSOLE_TX_PIN);

    /* RX: PB11 复用 */
    gpio_af_set(CONSOLE_RX_PORT, CONSOLE_RX_AF, CONSOLE_RX_PIN);
    gpio_mode_set(CONSOLE_RX_PORT, GPIO_MODE_AF,
                  GPIO_PUPD_PULLUP, CONSOLE_RX_PIN);

    /* LPUART 配置: 115200-8-N-1 */
    lpuart_deinit();
    lpuart_baudrate_set(CONSOLE_BAUDRATE);
    lpuart_word_length_set(LPUART_WL_8BIT);
    lpuart_stop_bit_set(LPUART_STB_1BIT);
    lpuart_parity_config(LPUART_PM_NONE);
    lpuart_receive_config(LPUART_RECEIVE_ENABLE);
    lpuart_transmit_config(LPUART_TRANSMIT_ENABLE);
    lpuart_enable();

    return 0;
}
INIT_BOARD_EXPORT(board_uart_init);

/**
 * @brief  RT-Thread 控制台输出
 * @param  str  要输出的字符串 (不可为 NULL)
 * @note   阻塞发送，逐字符等待 TBE 标志
 */
void rt_hw_console_output(const char *str)
{
    if (NULL == str) {
        return;
    }

    while ('\0' != *str) {
        /* 等待发送数据寄存器为空 */
        while (RESET == lpuart_flag_get(LPUART_FLAG_TBE)) {
            /* 等待 */
        }
        lpuart_data_transmit((uint32_t)*str);
        str++;
    }

    /* 等待最后一个字节发送完成 */
    while (RESET == lpuart_flag_get(LPUART_FLAG_TC)) {
        /* 等待 */
    }
}

#endif /* RT_USING_CONSOLE */
