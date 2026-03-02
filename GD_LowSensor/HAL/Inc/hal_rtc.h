/**
  ******************************************************************************
  * @file    hal_rtc.h
  * @brief   RTC 硬件抽象层接口
  * @note    纯头文件接口，实现由 Platform 层提供
  ******************************************************************************
  */
#ifndef HAL_RTC_H
#define HAL_RTC_H

#ifdef __cplusplus
extern "C" {
#endif

/* Includes ------------------------------------------------------------------*/
#include "hal_types.h"

/* Exported types ------------------------------------------------------------*/

/** @brief RTC 日期时间结构 */
typedef struct {
    uint16_t  year;     /**< 年 (2000-2099) */
    uint8_t   month;    /**< 月 (1-12)      */
    uint8_t   day;      /**< 日 (1-31)      */
    uint8_t   hour;     /**< 时 (0-23)      */
    uint8_t   minute;   /**< 分 (0-59)      */
    uint8_t   second;   /**< 秒 (0-59)      */
    uint8_t   weekday;  /**< 星期 (1-7, 1=Mon) */
} hal_rtc_datetime_t;

/** @brief RTC 不透明实例句柄 */
typedef struct hal_rtc_inst hal_rtc_inst_t;

/* Exported functions --------------------------------------------------------*/

/**
 * @brief  初始化 RTC 外设
 * @param  inst  RTC 实例 (不可为 NULL)
 * @return hal_status_t
 */
hal_status_t hal_rtc_init(hal_rtc_inst_t *inst);

/**
 * @brief  设置 RTC 日期时间
 * @param  inst  RTC 实例 (不可为 NULL)
 * @param  dt    日期时间 (不可为 NULL)
 * @return hal_status_t
 */
hal_status_t hal_rtc_set_datetime(hal_rtc_inst_t *inst,
                                   const hal_rtc_datetime_t *dt);

/**
 * @brief  获取 RTC 日期时间
 * @param  inst  RTC 实例 (不可为 NULL)
 * @param  dt    输出日期时间 (不可为 NULL)
 * @return hal_status_t
 */
hal_status_t hal_rtc_get_datetime(hal_rtc_inst_t *inst,
                                   hal_rtc_datetime_t *dt);

/**
 * @brief  设置 RTC 闹钟 (单次)
 * @param  inst  RTC 实例 (不可为 NULL)
 * @param  dt    闹钟时间 (不可为 NULL)
 * @param  cb    闹钟回调 (不可为 NULL)
 * @param  ctx   用户上下文 (可为 NULL)
 * @return hal_status_t
 */
hal_status_t hal_rtc_set_alarm(hal_rtc_inst_t *inst,
                                const hal_rtc_datetime_t *dt,
                                hal_callback_t cb,
                                void *ctx);

/**
 * @brief  取消 RTC 闹钟
 * @param  inst  RTC 实例 (不可为 NULL)
 * @return hal_status_t
 */
hal_status_t hal_rtc_cancel_alarm(hal_rtc_inst_t *inst);

/**
 * @brief  设置 RTC 唤醒定时器
 * @param  inst          RTC 实例 (不可为 NULL)
 * @param  interval_sec  唤醒间隔 (秒)
 * @param  cb            唤醒回调 (可为 NULL, 仅计时)
 * @param  ctx           用户上下文 (可为 NULL)
 * @return hal_status_t
 */
hal_status_t hal_rtc_set_wakeup(hal_rtc_inst_t *inst,
                                 uint32_t interval_sec,
                                 hal_callback_t cb,
                                 void *ctx);

/**
 * @brief  停止 RTC 唤醒定时器
 * @param  inst  RTC 实例 (不可为 NULL)
 * @return hal_status_t
 */
hal_status_t hal_rtc_stop_wakeup(hal_rtc_inst_t *inst);

#ifdef __cplusplus
}
#endif

#endif /* HAL_RTC_H */
