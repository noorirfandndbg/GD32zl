/**
  ******************************************************************************
  * @file    sys_clock.h
  * @brief   系统时钟配置接口
  * @note    管理 GD32L23x 时钟树、低功耗后时钟恢复
  ******************************************************************************
  */
#ifndef SYS_CLOCK_H
#define SYS_CLOCK_H

#ifdef __cplusplus
extern "C" {
#endif

/* Includes ------------------------------------------------------------------*/
#include <stdint.h>

/* Exported define -----------------------------------------------------------*/

/** @brief 系统时钟频率 (Hz) */
#define SYS_CLOCK_FREQ_HZ       (64000000U)

/** @brief AHB 时钟频率 (Hz) */
#define SYS_AHB_FREQ_HZ        (64000000U)

/** @brief APB1 时钟频率 (Hz) */
#define SYS_APB1_FREQ_HZ       (64000000U)

/** @brief APB2 时钟频率 (Hz) */
#define SYS_APB2_FREQ_HZ       (64000000U)

/* Exported functions --------------------------------------------------------*/

/**
 * @brief  配置系统时钟为 64MHz (PLL ← HXTAL 8MHz)
 * @return None
 * @note   由 board.c 的 rt_hw_board_init() 调用
 */
void sys_clock_init(void);

/**
 * @brief  深度睡眠唤醒后恢复系统时钟
 * @return None
 * @note   唤醒后 MCU 默认运行在 IRC16M，需重新配置 PLL
 */
void sys_clock_restore(void);

/**
 * @brief  获取当前系统时钟频率
 * @return 系统时钟频率 (Hz)
 */
uint32_t sys_clock_get_freq(void);

#ifdef __cplusplus
}
#endif

#endif /* SYS_CLOCK_H */
