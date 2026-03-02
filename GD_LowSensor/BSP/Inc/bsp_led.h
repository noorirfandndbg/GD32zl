/**
  ******************************************************************************
  * @file    bsp_led.h
  * @brief   三色 LED 状态指示模块接口
  * @note    支持常亮、慢闪、快闪、SOS 闪烁模式
  ******************************************************************************
  */
#ifndef BSP_LED_H
#define BSP_LED_H

#ifdef __cplusplus
extern "C" {
#endif

/* Includes ------------------------------------------------------------------*/
#include <stdint.h>
#include "hal_types.h"

/* Exported types ------------------------------------------------------------*/

/** @brief LED 标识枚举 */
typedef enum {
    BSP_LED_BLE    = 0,     /**< PB5: BLE 状态指示    */
    BSP_LED_ERR    = 1,     /**< PB6: 错误/故障指示   */
    BSP_LED_WAKEUP = 2,     /**< PB7: 唤醒状态指示    */
    BSP_LED_MAX
} bsp_led_id_t;

/** @brief LED 闪烁模式 */
typedef enum {
    BSP_LED_MODE_OFF        = 0,    /**< 关闭           */
    BSP_LED_MODE_ON,                /**< 常亮           */
    BSP_LED_MODE_BLINK_SLOW,        /**< 慢闪 (1Hz)     */
    BSP_LED_MODE_BLINK_FAST,        /**< 快闪 (5Hz)     */
    BSP_LED_MODE_BLINK_SOS          /**< SOS 闪烁       */
} bsp_led_mode_t;

/* Exported functions --------------------------------------------------------*/

/**
 * @brief  初始化所有 LED GPIO
 * @return hal_status_t
 * @note   初始化后所有 LED 默认关闭
 */
hal_status_t bsp_led_init(void);

/**
 * @brief  设置指定 LED 的闪烁模式
 * @param  id    LED 标识 (不可超出 BSP_LED_MAX)
 * @param  mode  闪烁模式
 * @return hal_status_t
 */
hal_status_t bsp_led_set(bsp_led_id_t id, bsp_led_mode_t mode);

/**
 * @brief  关闭所有 LED
 * @return None
 * @note   睡眠前调用
 */
void         bsp_led_all_off(void);

/**
 * @brief  LED 周期处理函数
 * @return None
 * @note   需在定时器回调或主循环中以 10ms 间隔调用
 */
void         bsp_led_tick(void);

#ifdef __cplusplus
}
#endif

#endif /* BSP_LED_H */
