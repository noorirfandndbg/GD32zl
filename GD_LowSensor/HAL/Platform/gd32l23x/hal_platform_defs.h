/**
  ******************************************************************************
  * @file    hal_platform_defs.h
  * @brief   GD32L23x 平台宏定义
  * @note    在编译器 Include Path 中加入 Platform/gd32l23x/
  *          以使 hal_types.h 中的 #ifndef 宏被本文件覆盖
  ******************************************************************************
  */
#ifndef HAL_PLATFORM_DEFS_H
#define HAL_PLATFORM_DEFS_H

/* ==================== 编译器属性宏 ==================== */
/* 使用 #undef 确保覆盖 hal_types.h 中的默认定义, 避免重定义警告 */

/** @brief 中断服务程序标记（ARM Cortex-M 无特殊关键字） */
#undef  HAL_ISR
#define HAL_ISR

/** @brief 放置到 RAM 执行的函数（用于 Flash 编程时） */
#undef  HAL_RAMFUNC
#define HAL_RAMFUNC     __attribute__((section(".ramfunc")))

/** @brief 弱符号（允许上层覆盖） */
#undef  HAL_WEAK
#define HAL_WEAK        __attribute__((weak))

/** @brief 紧凑结构体（无填充） */
#undef  HAL_PACKED
#define HAL_PACKED      __attribute__((packed))

/* ==================== 平台参数 ==================== */

/** @brief 系统时钟频率 (Hz) — GD32L233 默认 IRC16M / PLL 64MHz */
#define HAL_SYSTEM_CLOCK_HZ     (64000000UL)

/** @brief APB1 时钟频率 (Hz) */
#define HAL_APB1_CLOCK_HZ       (64000000UL)

/** @brief APB2 时钟频率 (Hz) */
#define HAL_APB2_CLOCK_HZ       (64000000UL)

/** @brief 片内 Flash 页大小 (字节) — GD32L233: 4KB per page */
#define HAL_FLASH_PAGE_SIZE     (4096U)

/** @brief 片内 Flash 总大小 (字节) — GD32L233CCT6: 256KB */
#define HAL_FLASH_TOTAL_SIZE    (256U * 1024U)

/** @brief 片内 Flash 起始地址 */
#define HAL_FLASH_BASE_ADDR     (0x08000000UL)

/** @brief IRC32K 频率 (Hz) — 独立看门狗时钟源 */
#define HAL_IRC32K_CLOCK_HZ     (32000UL)

#endif /* HAL_PLATFORM_DEFS_H */
