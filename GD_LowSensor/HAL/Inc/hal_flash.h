/**
  ******************************************************************************
  * @file    hal_flash.h
  * @brief   片内 Flash 硬件抽象层接口
  * @note    纯头文件接口，实现由 Platform 层提供
  ******************************************************************************
  */
#ifndef HAL_FLASH_H
#define HAL_FLASH_H

#ifdef __cplusplus
extern "C" {
#endif

/* Includes ------------------------------------------------------------------*/
#include "hal_types.h"

/* Exported types ------------------------------------------------------------*/

/** @brief Flash 不透明实例句柄 */
typedef struct hal_flash_inst hal_flash_inst_t;

/* Exported functions --------------------------------------------------------*/

/**
 * @brief  初始化片内 Flash 模块
 * @param  inst  Flash 实例 (不可为 NULL)
 * @return hal_status_t
 */
hal_status_t hal_flash_init(hal_flash_inst_t *inst);

/**
 * @brief  擦除指定页
 * @param  inst      Flash 实例 (不可为 NULL)
 * @param  address   页起始地址 (必须对齐到页边界)
 * @return hal_status_t
 */
hal_status_t hal_flash_erase_page(hal_flash_inst_t *inst,
                                   uint32_t address);

/**
 * @brief  按字 (4 字节) 写入 Flash
 * @param  inst      Flash 实例 (不可为 NULL)
 * @param  address   目标地址 (必须 4 字节对齐)
 * @param  p_data    数据缓冲区 (不可为 NULL)
 * @param  len       数据长度 (字节, 必须为 4 的倍数)
 * @return hal_status_t
 */
hal_status_t hal_flash_write(hal_flash_inst_t *inst,
                              uint32_t address,
                              const uint8_t *p_data,
                              uint32_t len);

/**
 * @brief  读取 Flash 数据
 * @param  inst      Flash 实例 (不可为 NULL)
 * @param  address   源地址
 * @param  p_data    接收缓冲区 (不可为 NULL)
 * @param  len       读取长度 (字节)
 * @return hal_status_t
 */
hal_status_t hal_flash_read(hal_flash_inst_t *inst,
                             uint32_t address,
                             uint8_t *p_data,
                             uint32_t len);

/**
 * @brief  获取 Flash 页大小
 * @param  inst  Flash 实例 (不可为 NULL)
 * @return 页大小 (字节), 0 表示实例无效
 */
uint32_t     hal_flash_get_page_size(hal_flash_inst_t *inst);

/**
 * @brief  获取 Flash 总大小
 * @param  inst  Flash 实例 (不可为 NULL)
 * @return Flash 总大小 (字节), 0 表示实例无效
 */
uint32_t     hal_flash_get_total_size(hal_flash_inst_t *inst);

#ifdef __cplusplus
}
#endif

#endif /* HAL_FLASH_H */
