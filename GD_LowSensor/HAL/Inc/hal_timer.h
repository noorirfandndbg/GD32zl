/**
  ******************************************************************************
  * @file    hal_timer.h
  * @brief   通用定时器硬件抽象层接口
  * @note    纯头文件接口，实现由 Platform 层提供
  ******************************************************************************
  */
#ifndef HAL_TIMER_H
#define HAL_TIMER_H

#ifdef __cplusplus
extern "C" {
#endif

/* Includes ------------------------------------------------------------------*/
#include "hal_types.h"

/* Exported types ------------------------------------------------------------*/

/** @brief 定时器配置 */
typedef struct {
    uint32_t  period_us;    /**< 定时周期 (微秒)               */
    bool      auto_reload;  /**< true=周期模式, false=单次模式  */
} hal_timer_config_t;

/** @brief 定时器不透明实例句柄 */
typedef struct hal_timer_inst hal_timer_inst_t;

/* Exported functions --------------------------------------------------------*/

/**
 * @brief  初始化定时器
 * @param  inst  定时器实例 (不可为 NULL)
 * @param  cfg   定时器配置 (不可为 NULL)
 * @return hal_status_t
 */
hal_status_t hal_timer_init(hal_timer_inst_t *inst,
                             const hal_timer_config_t *cfg);

/**
 * @brief  反初始化定时器
 * @param  inst  定时器实例 (不可为 NULL)
 * @return hal_status_t
 */
hal_status_t hal_timer_deinit(hal_timer_inst_t *inst);

/**
 * @brief  启动定时器
 * @param  inst  定时器实例 (不可为 NULL)
 * @return hal_status_t
 */
hal_status_t hal_timer_start(hal_timer_inst_t *inst);

/**
 * @brief  停止定时器
 * @param  inst  定时器实例 (不可为 NULL)
 * @return hal_status_t
 */
hal_status_t hal_timer_stop(hal_timer_inst_t *inst);

/**
 * @brief  注册定时器溢出/更新中断回调
 * @param  inst  定时器实例 (不可为 NULL)
 * @param  cb    回调函数 (不可为 NULL)
 * @param  ctx   用户上下文 (可为 NULL)
 * @return hal_status_t
 */
hal_status_t hal_timer_register_callback(hal_timer_inst_t *inst,
                                          hal_callback_t cb,
                                          void *ctx);

/**
 * @brief  获取定时器当前计数值
 * @param  inst     定时器实例 (不可为 NULL)
 * @param  p_count  输出计数值 (不可为 NULL)
 * @return hal_status_t
 */
hal_status_t hal_timer_get_count(hal_timer_inst_t *inst,
                                  uint32_t *p_count);

#ifdef __cplusplus
}
#endif

#endif /* HAL_TIMER_H */
