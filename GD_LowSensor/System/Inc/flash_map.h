/**
  ******************************************************************************
  * @file    flash_map.h
  * @brief   片内 Flash 分区地址定义
  * @note    GD32L233CCT6: 256KB Flash, 4KB/Page
  ******************************************************************************
  */
#ifndef FLASH_MAP_H
#define FLASH_MAP_H

#ifdef __cplusplus
extern "C" {
#endif

/* ==================== Flash 基本参数 ==================== */

/** @brief Flash 基地址 */
#define FLASH_BASE_ADDR             (0x08000000UL)

/** @brief Flash 页大小 (字节) */
#define FLASH_PAGE_SIZE             (4096U)

/* ==================== 应用代码区 ==================== */

/** @brief 应用代码起始地址 (Page 0 ~ Page 6, 28KB) */
#define FLASH_APP_BASE              (FLASH_BASE_ADDR)
#define FLASH_APP_SIZE              (28U * 1024U)

/* ==================== 参数存储区 ==================== */

/** @brief 参数主区 — Page 14 (4KB) */
#define FLASH_PARAM_BASE            (0x0800E000UL)
#define FLASH_PARAM_SIZE            (FLASH_PAGE_SIZE)

/** @brief 参数备份区 — Page 15 (4KB) */
#define FLASH_PARAM_BACKUP_BASE     (0x0800F000UL)
#define FLASH_PARAM_BACKUP_SIZE     (FLASH_PAGE_SIZE)

/* ==================== 参数区内偏移 ==================== */

/** @brief sys_config_t 偏移 (0 起始, 56 字节) */
#define PARAM_OFFSET_CONFIG         (0U)

/** @brief boot_count 偏移 (紧随 sys_config_t, 4 字节) */
#define PARAM_OFFSET_BOOTCNT        (56U)

/** @brief 异常日志偏移 (可选, 环形缓冲 32 条 × 8B) */
#define PARAM_OFFSET_ERROR_LOG      (64U)

#ifdef __cplusplus
}
#endif

#endif /* FLASH_MAP_H */
