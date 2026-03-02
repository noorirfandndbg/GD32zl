/**
  ******************************************************************************
  * @file    hal_pwr.h
  * @brief   电源管理硬件抽象层接口
  * @note    纯头文件接口，实现由 Platform 层提供
  ******************************************************************************
  */
#ifndef HAL_PWR_H
#define HAL_PWR_H

#ifdef __cplusplus
extern "C" {
#endif

/* Includes ------------------------------------------------------------------*/
#include "hal_types.h"

/* Exported types ------------------------------------------------------------*/

/** @brief 低功耗模式 */
typedef enum {
    HAL_PWR_MODE_SLEEP      = 0,    /**< Sleep 模式 (CPU 停止, 外设运行)     */
    HAL_PWR_MODE_DEEPSLEEP  = 1,    /**< Deep-Sleep 模式                     */
    HAL_PWR_MODE_DEEPSLEEP1 = 2,    /**< Deep-Sleep 1 模式 (更低功耗)        */
    HAL_PWR_MODE_DEEPSLEEP2 = 3,    /**< Deep-Sleep 2 模式 (最低功耗)        */
    HAL_PWR_MODE_STANDBY    = 4     /**< Standby 模式 (仅唤醒引脚/RTC 可唤醒) */
} hal_pwr_mode_t;

/** @brief 唤醒源 */
typedef enum {
    HAL_PWR_WAKEUP_PIN0 = 0,       /**< WKUP0 (PA0)  */
    HAL_PWR_WAKEUP_PIN1,           /**< WKUP1 (PC13) */
    HAL_PWR_WAKEUP_PIN2,           /**< WKUP2 (PA2)  */
    HAL_PWR_WAKEUP_PIN3,           /**< WKUP3 (PB2)  */
    HAL_PWR_WAKEUP_PIN4,           /**< WKUP4 (PC6)  */
    HAL_PWR_WAKEUP_RTC             /**< RTC 闹钟唤醒  */
} hal_pwr_wakeup_src_t;

/** @brief 电源域标识 */
typedef enum {
    HAL_PWR_DOMAIN_SENSOR  = 0,    /**< 传感器电源域 */
    HAL_PWR_DOMAIN_LORA    = 1,    /**< LoRa 电源域  */
    HAL_PWR_DOMAIN_DISPLAY = 2     /**< 显示电源域   */
} hal_pwr_domain_t;

/** @brief 电源管理不透明实例句柄 */
typedef struct hal_pwr_inst hal_pwr_inst_t;

/* Exported functions --------------------------------------------------------*/

/**
 * @brief  初始化电源管理模块
 * @param  inst  电源管理实例 (不可为 NULL)
 * @return hal_status_t
 */
hal_status_t hal_pwr_init(hal_pwr_inst_t *inst);

/**
 * @brief  进入低功耗模式
 * @param  inst  电源管理实例 (不可为 NULL)
 * @param  mode  目标低功耗模式
 * @return hal_status_t (唤醒后返回)
 */
hal_status_t hal_pwr_enter_low_power(hal_pwr_inst_t *inst,
                                      hal_pwr_mode_t mode);

/**
 * @brief  使能唤醒源
 * @param  inst  电源管理实例 (不可为 NULL)
 * @param  src   唤醒源
 * @return hal_status_t
 */
hal_status_t hal_pwr_enable_wakeup(hal_pwr_inst_t *inst,
                                    hal_pwr_wakeup_src_t src);

/**
 * @brief  禁用唤醒源
 * @param  inst  电源管理实例 (不可为 NULL)
 * @param  src   唤醒源
 * @return hal_status_t
 */
hal_status_t hal_pwr_disable_wakeup(hal_pwr_inst_t *inst,
                                     hal_pwr_wakeup_src_t src);

/**
 * @brief  使能指定电源域
 * @param  inst    电源管理实例 (不可为 NULL)
 * @param  domain  电源域标识
 * @return hal_status_t
 */
hal_status_t hal_pwr_domain_enable(hal_pwr_inst_t *inst,
                                    hal_pwr_domain_t domain);

/**
 * @brief  关断指定电源域
 * @param  inst    电源管理实例 (不可为 NULL)
 * @param  domain  电源域标识
 * @return hal_status_t
 */
hal_status_t hal_pwr_domain_disable(hal_pwr_inst_t *inst,
                                     hal_pwr_domain_t domain);

#ifdef __cplusplus
}
#endif

#endif /* HAL_PWR_H */
