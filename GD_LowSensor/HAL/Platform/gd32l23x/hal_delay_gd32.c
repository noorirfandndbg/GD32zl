/**
  ******************************************************************************
  * @file    hal_delay_gd32.c
  * @brief   延时函数 HAL 实现 — GD32L23x 平台
  * @note    使用 SysTick 实现精确延时
  ******************************************************************************
  */

/* Private includes ----------------------------------------------------------*/
#include "gd32l23x.h"
#include "hal_types.h"

/* Private define ------------------------------------------------------------*/

/** @brief 系统时钟频率 (Hz) */
#define SYSTEM_CLK_HZ       (64000000UL)

/* Private variables ---------------------------------------------------------*/

/** @brief us 延时计数标志 */
static volatile uint32_t s_delay_cnt = 0U;

/* Private user code ---------------------------------------------------------*/

/**
 * @brief  微秒级延时
 * @param  us  延时微秒数 (不可为 0)
 * @return None
 */
void hal_delay_us(uint32_t us)
{
    if (0U == us) { return; }

    /* 使用 SysTick 实现 us 延时 */
    uint32_t ticks = (SYSTEM_CLK_HZ / 1000000U) * us;

    /* 避免溢出: SysTick 为 24 位计数器 */
    while (ticks > 0U) {
        uint32_t chunk = (ticks > 0xFFFFFFU) ? 0xFFFFFFU : ticks;

        SysTick->LOAD = chunk - 1U;
        SysTick->VAL  = 0U;
        SysTick->CTRL = SysTick_CTRL_CLKSOURCE_Msk |
                         SysTick_CTRL_ENABLE_Msk;

        /* 等待 COUNTFLAG 置位 */
        while (0U == (SysTick->CTRL & SysTick_CTRL_COUNTFLAG_Msk)) {}

        SysTick->CTRL = 0U;  /* 停止 SysTick */

        ticks -= chunk;
    }
}

/**
 * @brief  毫秒级延时
 * @param  ms  延时毫秒数
 * @return None
 */
void hal_delay_ms(uint32_t ms)
{
    for (uint32_t i = 0U; i < ms; i++) {
        hal_delay_us(1000U);
    }
}
