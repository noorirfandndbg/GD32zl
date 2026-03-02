/**
  ******************************************************************************
  * @file    hal_gpio.h
  * @brief   GPIO 硬件抽象层接口
  * @note    纯头文件接口，实现由 Platform 层提供
  ******************************************************************************
  */
#ifndef HAL_GPIO_H
#define HAL_GPIO_H

#ifdef __cplusplus
extern "C" {
#endif

/* Includes ------------------------------------------------------------------*/
#include "hal_types.h"
#include "gd32l23x_gpio.h"
/* Exported types ------------------------------------------------------------*/

/** @brief GPIO 方向 */
typedef enum {
    HAL_GPIO_DIR_INPUT  = 0,    /**< 输入模式 */
    HAL_GPIO_DIR_OUTPUT         /**< 输出模式 */
} hal_gpio_dir_t;

/** @brief GPIO 上拉/下拉 */
typedef enum {
    HAL_GPIO_PULL_NONE = 0,     /**< 无上下拉     */
    HAL_GPIO_PULL_UP,           /**< 上拉         */
    HAL_GPIO_PULL_DOWN          /**< 下拉         */
} hal_gpio_pull_t;

/** @brief GPIO 输出模式 */
typedef enum {
    HAL_GPIO_OTYPE_PP = 0,      /**< 推挽输出     */
    HAL_GPIO_OTYPE_OD           /**< 开漏输出     */
} hal_gpio_otype_t;

/** @brief GPIO 中断触发类型 */
typedef enum {
    HAL_GPIO_INT_RISING = 0,    /**< 上升沿触发   */
    HAL_GPIO_INT_FALLING,       /**< 下降沿触发   */
    HAL_GPIO_INT_BOTH           /**< 双沿触发     */
} hal_gpio_int_type_t;

/** @brief GPIO 引脚配置 */
typedef struct {
    uint32_t          port;        /**< GPIO 端口标识（平台定义） */
    uint32_t          pin;         /**< GPIO 引脚号               */
    hal_gpio_dir_t    direction;   /**< 方向                      */
    hal_gpio_pull_t   pull;        /**< 上下拉                    */
    hal_gpio_otype_t  otype;       /**< 输出模式                  */
} hal_gpio_config_t;

/** @brief GPIO 不透明实例句柄 */
typedef struct hal_gpio_inst hal_gpio_inst_t;

/* Exported functions --------------------------------------------------------*/

/**
 * @brief  初始化 GPIO 引脚
 * @param  inst  GPIO 实例 (不可为 NULL)
 * @param  cfg   引脚配置 (不可为 NULL)
 * @return hal_status_t
 */
hal_status_t hal_gpio_init(hal_gpio_inst_t *inst, const hal_gpio_config_t *cfg);

/**
 * @brief  设置 GPIO 输出电平
 * @param  inst   GPIO 实例 (不可为 NULL)
 * @param  value  true=高电平, false=低电平
 * @return hal_status_t
 */
hal_status_t hal_gpio_write(hal_gpio_inst_t *inst, bool value);

/**
 * @brief  读取 GPIO 引脚电平
 * @param  inst  GPIO 实例 (不可为 NULL)
 * @return true=高电平, false=低电平
 */
bool         hal_gpio_read(hal_gpio_inst_t *inst);

/**
 * @brief  翻转 GPIO 输出电平
 * @param  inst  GPIO 实例 (不可为 NULL)
 * @return hal_status_t
 */
hal_status_t hal_gpio_toggle(hal_gpio_inst_t *inst);

/**
 * @brief  将 GPIO 设为模拟输入模式（低功耗）
 * @param  inst  GPIO 实例 (不可为 NULL)
 * @return hal_status_t
 */
hal_status_t hal_gpio_set_analog(hal_gpio_inst_t *inst);

/**
 * @brief  注册 GPIO 中断回调
 * @param  inst  GPIO 实例 (不可为 NULL)
 * @param  type  中断触发类型
 * @param  cb    回调函数 (不可为 NULL)
 * @param  ctx   用户上下文 (可为 NULL)
 * @return hal_status_t
 */
hal_status_t hal_gpio_register_interrupt(hal_gpio_inst_t *inst,
                                          hal_gpio_int_type_t type,
                                          hal_callback_t cb,
                                          void *ctx);

#ifdef __cplusplus
}
#endif

#endif /* HAL_GPIO_H */
