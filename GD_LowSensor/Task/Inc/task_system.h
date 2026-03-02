/**
  ******************************************************************************
  * @file    task_system.h
  * @brief   系统监控线程接口
  * @note    电池检测、看门狗喂狗、参数持久化、LED 状态更新
  ******************************************************************************
  */
#ifndef TASK_SYSTEM_H
#define TASK_SYSTEM_H

#ifdef __cplusplus
extern "C" {
#endif

/* Includes ------------------------------------------------------------------*/
#include <rtthread.h>

/* Exported functions --------------------------------------------------------*/

/**
 * @brief  系统监控线程入口函数
 * @param  parameter  线程参数 (未使用)
 * @return None
 */
void task_system_entry(void *parameter);

#ifdef __cplusplus
}
#endif

#endif /* TASK_SYSTEM_H */
