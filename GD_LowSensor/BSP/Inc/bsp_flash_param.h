/**
  ******************************************************************************
  * @file    bsp_flash_param.h
  * @brief   片内 Flash 参数存储模块接口
  * @note    双区冗余存储 + CRC32 校验, 掉电安全
  ******************************************************************************
  */
#ifndef BSP_FLASH_PARAM_H
#define BSP_FLASH_PARAM_H

#ifdef __cplusplus
extern "C" {
#endif

/* Includes ------------------------------------------------------------------*/
#include "hal_types.h"
#include "sys_config.h"

/* Exported variables --------------------------------------------------------*/

/** @brief 全局系统配置实例 (RAM 缓存) */
extern sys_config_t g_sys_config;

/* Exported functions --------------------------------------------------------*/

/**
 * @brief  初始化参数管理器 (从 Flash 加载)
 * @return HAL_OK        — 主区加载成功
 * @return HAL_ERR_CRC   — 主区/备份区修复后加载成功
 * @return HAL_ERR_IO    — 两区均损坏, 已恢复默认值
 */
hal_status_t bsp_flash_param_init(void);

/**
 * @brief  保存参数到 Flash (先备份区, 再主区)
 * @return HAL_OK 成功, 其他失败
 * @note   调用前应在 g_sys_config 中修改好参数
 */
hal_status_t bsp_flash_param_save(void);

/**
 * @brief  恢复出厂默认参数并保存到 Flash
 * @return HAL_OK 成功, 其他失败
 */
hal_status_t bsp_flash_param_restore_default(void);

/**
 * @brief  校验指定参数结构有效性
 * @param  p_cfg  待校验的参数 (不可为 NULL)
 * @return HAL_OK 有效, HAL_ERR_CRC CRC 不匹配
 */
hal_status_t bsp_flash_param_validate(const sys_config_t *p_cfg);

/**
 * @brief  读取启动计数器
 * @return 启动次数
 */
uint32_t     bsp_flash_param_get_boot_count(void);

/**
 * @brief  递增启动计数器并保存
 * @return HAL_OK 成功
 */
hal_status_t bsp_flash_param_inc_boot_count(void);

/* ==================== 测试接口 ==================== */

/**
 * @brief  Flash 参数读写自检
 * @return HAL_OK 全部通过, 其他失败
 * @note   仅用于调试/出厂测试, 会擦写 Flash 参数区
 */
hal_status_t bsp_flash_param_self_test(void);

#ifdef __cplusplus
}
#endif

#endif /* BSP_FLASH_PARAM_H */
