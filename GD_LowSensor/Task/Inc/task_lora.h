/**
  ******************************************************************************
  * @file    task_lora.h
  * @brief   LoRa 通信线程接口
  * @note    等待传感器数据邮箱, 打包发送, 开 RX 窗口接收下行
  ******************************************************************************
  */
#ifndef TASK_LORA_H
#define TASK_LORA_H

#ifdef __cplusplus
extern "C" {
#endif

/* Includes ------------------------------------------------------------------*/
#include <rtthread.h>

/* Exported functions --------------------------------------------------------*/

/**
 * @brief  LoRa 通信线程入口函数
 * @param  parameter  线程参数 (未使用)
 * @return None
 */
void task_lora_entry(void *parameter);

#ifdef __cplusplus
}
#endif

#endif /* TASK_LORA_H */
