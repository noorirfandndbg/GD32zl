/**
  ******************************************************************************
  * @file    bsp_power.h
  * @brief   电源管理模块接口
  * @note    单路 PWR_EN (PC12) 控制 MP2451 DC-DC 使能
  ******************************************************************************
  */
#ifndef BSP_POWER_H
#define BSP_POWER_H

#ifdef __cplusplus
extern "C" {
#endif

/* Includes ------------------------------------------------------------------*/
#include <stdint.h>
#include <stdbool.h>
#include "hal_types.h"

/* Exported functions --------------------------------------------------------*/

/**
 * @brief  初始化电源控制 GPIO (PWR_EN = PC12)
 * @return hal_status_t
 * @note   初始化后默认关闭电源
 */
hal_status_t bsp_power_init(void);

/**
 * @brief  使能外设电源 (PWR_EN 置高)
 * @return hal_status_t
 * @note   上电后等待稳定时间
 */
hal_status_t bsp_power_enable(void);

/**
 * @brief  关闭外设电源 (PWR_EN 置低)
 * @return hal_status_t
 */
hal_status_t bsp_power_disable(void);

/**
 * @brief  查询电源是否已使能
 * @return true=已使能, false=已关闭
 */
bool bsp_power_is_enabled(void);

#ifdef __cplusplus
}
#endif

#endif /* BSP_POWER_H */
