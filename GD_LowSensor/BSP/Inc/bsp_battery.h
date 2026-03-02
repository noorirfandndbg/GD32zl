/**
  ******************************************************************************
  * @file    bsp_battery.h
  * @brief   电池电压采集 BSP — ADC_CHANNEL_8 (PB0)
  * @note    通过分压电阻网络采集锂电池电压，LUT 映射为百分比
  ******************************************************************************
  */

#ifndef BSP_BATTERY_H
#define BSP_BATTERY_H

#ifdef __cplusplus
extern "C" {
#endif

/* Includes ------------------------------------------------------------------*/
#include "hal_types.h"

/* Exported types ------------------------------------------------------------*/

/** @brief 电池信息结构体 */
typedef struct {
    uint32_t voltage_mv;    /**< 电池电压 (mV) */
    uint8_t  percentage;    /**< 剩余电量百分比 0-100 */
} bsp_battery_info_t;

/* Exported functions --------------------------------------------------------*/

/**
 * @brief  初始化电池 ADC 采集
 * @return HAL_OK 成功
 */
hal_status_t bsp_battery_init(void);

/**
 * @brief  读取电池电压与电量
 * @param  info [out] 结果
 * @return HAL_OK 成功
 */
hal_status_t bsp_battery_read(bsp_battery_info_t *info);

/**
 * @brief  反初始化，关闭 ADC
 */
void bsp_battery_deinit(void);

#ifdef __cplusplus
}
#endif

#endif /* BSP_BATTERY_H */
