/**
  ******************************************************************************
  * @file    hal_types.h
  * @brief   HAL 通用类型定义 - 状态码、回调、平台宏
  * @note    本文件为纯接口定义，不包含任何平台相关头文件
  ******************************************************************************
  */
#ifndef HAL_TYPES_H
#define HAL_TYPES_H

#ifdef __cplusplus
extern "C" {
#endif

/* Includes ------------------------------------------------------------------*/
#include <stdint.h>
#include <stddef.h>

/* bool 类型兼容:
 * GD32 SDK 在 gd32l23x.h 中以 enum 定义 bool 并定义 TRUE 宏,
 * 与 C99 stdbool.h 的 #define bool _Bool 冲突.
 * 若已包含 gd32l23x.h (TRUE 已定义), 跳过 stdbool.h. */
#if !defined(TRUE) && !defined(__cplusplus)
#include <stdbool.h>
#endif

/* ==================== 统一状态码 ==================== */
typedef enum {
    HAL_OK            =  0,     /**< 操作成功       */
    HAL_ERR_INVALID   = -1,     /**< 参数无效       */
    HAL_ERR_TIMEOUT   = -2,     /**< 操作超时       */
    HAL_ERR_BUSY      = -3,     /**< 设备忙         */
    HAL_ERR_IO        = -4,     /**< IO 错误        */
    HAL_ERR_NOMEM     = -5,     /**< 内存不足       */
    HAL_ERR_NOTSUP    = -6,     /**< 不支持的操作   */
    HAL_ERR_NOT_INIT  = -7,     /**< 未初始化       */
    HAL_ERR_CRC       = -8,     /**< CRC 校验错误   */
    HAL_ERR_PARAM     = -9      /**< 参数错误       */
    
} hal_status_t;

/* ==================== 通用回调类型 ==================== */
typedef void (*hal_callback_t)(void *ctx);

/* ==================== 平台属性宏（各平台在 hal_platform_defs.h 中覆盖） ===== */
#ifndef HAL_ISR
  #define HAL_ISR
#endif

#ifndef HAL_RAMFUNC
  #define HAL_RAMFUNC
#endif

#ifndef HAL_WEAK
  #define HAL_WEAK        __attribute__((weak))
#endif

#ifndef HAL_PACKED
  #define HAL_PACKED      __attribute__((packed))
#endif

/* ==================== 通用延时（平台实现） ==================== */

/**
 * @brief  微秒级延时
 * @param  us  延时微秒数 (不可为 0)
 * @return None
 */
void hal_delay_us(uint32_t us);

/**
 * @brief  毫秒级延时
 * @param  ms  延时毫秒数
 * @return None
 */
void hal_delay_ms(uint32_t ms);

#ifdef __cplusplus
}
#endif

#endif /* HAL_TYPES_H */
