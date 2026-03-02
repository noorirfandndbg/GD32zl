/**
  ******************************************************************************
  * @file    hal_wdg.h
  * @brief   看门狗硬件抽象层接口 (独立看门狗 FWDGT)
  * @note    纯头文件接口，实现由 Platform 层提供
  ******************************************************************************
  */
#ifndef HAL_WDG_H
#define HAL_WDG_H

#ifdef __cplusplus
extern "C" {
#endif

/* Includes ------------------------------------------------------------------*/
#include "hal_types.h"

/* Exported types ------------------------------------------------------------*/

/** @brief 看门狗配置 */
typedef struct {
    uint32_t  timeout_ms;    /**< 超时时间 (毫秒) */
} hal_wdg_config_t;

/** @brief 看门狗不透明实例句柄 */
typedef struct hal_wdg_inst hal_wdg_inst_t;

/* Exported functions --------------------------------------------------------*/

/**
 * @brief  初始化看门狗
 * @param  inst  看门狗实例 (不可为 NULL)
 * @param  cfg   看门狗配置 (不可为 NULL)
 * @return hal_status_t
 */
hal_status_t hal_wdg_init(hal_wdg_inst_t *inst,
                           const hal_wdg_config_t *cfg);

/**
 * @brief  启动看门狗（一旦启动不可停止）
 * @param  inst  看门狗实例 (不可为 NULL)
 * @return hal_status_t
 */
hal_status_t hal_wdg_start(hal_wdg_inst_t *inst);

/**
 * @brief  喂狗 (重载计数器)
 * @param  inst  看门狗实例 (不可为 NULL)
 * @return hal_status_t
 */
hal_status_t hal_wdg_feed(hal_wdg_inst_t *inst);

/**
 * @brief  检查上次复位是否为看门狗复位
 * @param  inst  看门狗实例 (不可为 NULL)
 * @return true=看门狗复位, false=非看门狗复位
 */
bool         hal_wdg_is_reset_by_wdg(hal_wdg_inst_t *inst);

#ifdef __cplusplus
}
#endif

#endif /* HAL_WDG_H */
