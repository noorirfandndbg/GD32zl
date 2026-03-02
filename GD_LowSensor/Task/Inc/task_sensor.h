/**
  ******************************************************************************
  * @file    task_sensor.h
  * @brief   传感器采集线程接口
  * @note    事件驱动: 等待 EVENT_START_CYCLE, 完成后发 EVENT_SENSOR_DONE
  ******************************************************************************
  */
#ifndef TASK_SENSOR_H
#define TASK_SENSOR_H

#ifdef __cplusplus
extern "C" {
#endif

/* Includes ------------------------------------------------------------------*/
#include <rtthread.h>

/* Exported functions --------------------------------------------------------*/

/**
 * @brief  传感器采集线程入口函数
 * @param  parameter  线程参数 (未使用)
 * @return None
 */
void task_sensor_entry(void *parameter);

#ifdef __cplusplus
}
#endif

#endif /* TASK_SENSOR_H */
