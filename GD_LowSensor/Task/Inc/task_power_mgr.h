/**
  ******************************************************************************
  * @file    task_power_mgr.h
  * @brief   电源管理线程接口
  * @note    最高优先级, 负责周期调度和低功耗模式切换
  ******************************************************************************
  */
#ifndef TASK_POWER_MGR_H
#define TASK_POWER_MGR_H

#ifdef __cplusplus
extern "C" {
#endif

/* Includes ------------------------------------------------------------------*/
#include <rtthread.h>

/* Exported functions --------------------------------------------------------*/

/**
 * @brief  电源管理线程入口函数
 * @param  parameter  线程参数 (未使用)
 * @return None
 */
void task_power_mgr_entry(void *parameter);

#ifdef __cplusplus
}
#endif

#endif /* TASK_POWER_MGR_H */
