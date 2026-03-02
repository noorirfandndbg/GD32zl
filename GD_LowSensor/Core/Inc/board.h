/**
  ******************************************************************************
  * @file    board.h
  * @brief   RT-Thread 板级初始化接口
  ******************************************************************************
  */
#ifndef BOARD_H
#define BOARD_H

#ifdef __cplusplus
extern "C" {
#endif

/* Includes ------------------------------------------------------------------*/
#include "gd32l23x.h"

/* Exported define -----------------------------------------------------------*/

/** @brief RT-Thread 堆大小 (字节) */
#define RT_HEAP_SIZE            (15U * 1024U)

/* Exported functions --------------------------------------------------------*/

/**
 * @brief  RT-Thread 板级硬件初始化
 * @return None
 * @note   由 rtthread_startup() 自动调用
 */
void rt_hw_board_init(void);

#ifdef __cplusplus
}
#endif

#endif /* BOARD_H */
