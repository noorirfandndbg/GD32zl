# API 纠错与修改记录

## 1. 概述

本文档记录项目开发过程中发现并纠正的 API 命名错误、驱动调用差异等问题。
每条记录包含：错误位置、错误写法、正确写法、修正原因。

> **目的**：为后续移植和代码审查提供参考，避免同类错误再次出现。

---

## 2. 纠错记录表

### 2.1 GD32L23x SDK API 命名纠正

| 序号 | 文件 | 错误写法 | 正确写法 | 说明 | 修正日期 |
|:----:|------|---------|---------|------|:-------:|
| 1 | `HAL/Platform/gd32l23x/hal_adc_gd32.c` | `ADC_VREFINT_CHANNEL_SWITCH` | `ADC_INTERNAL_CHANNEL_SWITCH` | GD32L23x SDK 中内部参考电压通道开关宏名为 `ADC_INTERNAL_CHANNEL_SWITCH`，而非 STM32 风格的 `ADC_VREFINT_CHANNEL_SWITCH`。涉及 `hal_adc_read_vrefint()` 函数中的使能/禁用两处调用。 | 2025-07 |

### 2.2 前序开发阶段修正 (HAL 平台层)

以下为 HAL 平台层首次编译时发现并修正的 SDK API 差异（M1 阶段批量修复）：

| 序号 | 文件 | 错误/差异 | 正确写法 | 说明 |
|:----:|------|----------|---------|------|
| 2 | `hal_adc_gd32.c` | `adc_routine_channel_config()` 参数 2 传 `ADC_INSERTED_CHANNEL` | 改用 `ADC_ROUTINE_CHANNEL` | GD32L23x 仅有单 ADC 实例，常规通道转换使用 `ADC_ROUTINE_CHANNEL` |
| 3 | `hal_gpio_gd32.c` | `EXTI5_9_IRQn` | `EXTI5_9_IRQn` → 部分引脚映射到 `EXTI4_15_IRQn` | GD32L23x 的 EXTI 中断分组与 STM32F1 不同，4~15 共用 `EXTI4_15_IRQn` |
| 4 | `hal_rtc_gd32.c` | `rtc_parameter_struct.display_format` | `rtc_parameter_struct.display_format` → `rtc_parameter_struct.rtc_display_format` | GD32L23x SDK 成员名带 `rtc_` 前缀 |
| 5 | `hal_rtc_gd32.c` | `rtc_parameter_struct.factor_asyn` | `rtc_parameter_struct.rtc_factor_asyn` | 同上 |
| 6 | `hal_rtc_gd32.c` | `rtc_parameter_struct.factor_syn` | `rtc_parameter_struct.rtc_factor_syn` | 同上 |
| 7 | `hal_pwr_gd32.c` | `pmu_to_deepsleepmode(PMU_LDO_LOWPOWER, ...)` 参数格式 | `pmu_to_deepsleepmode(WFI_CMD)` 仅 1 个参数 | GD32L23x PMU 深度睡眠 API 参数与 STM32 HAL 不同 |
| 8 | `hal_timer_gd32.c` | `timer_init.repetitioncounter` 成员 | 移除该成员赋值 | GD32L23x `timer_parameter_struct` 无 `repetitioncounter` 字段 |
| 9 | `hal_i2c_gd32.c` | `I2C_TIMING(reg)` 宏不存在 | 直接写 `I2C_TIMING0(i2cx)` 寄存器 | GD32L23x I2C 使用 timing 寄存器地址宏 `I2C_TIMING0(i2cx)` |
| 10 | `hal_flash_gd32.c` | `fmc_page_erase()` 返回无需转换 | API 已直接返回 `fmc_state_enum` | 确认无差异，但需统一错误码映射 |
| 11 | 多文件 | `#include <stdbool.h>` 与 HAL `bool` 冲突 | `hal_types.h` 中增加 `#ifndef __cplusplus` + `#ifndef bool` 条件编译 | 防止重定义 |

### 2.3 M2/M3 阶段修正 (引脚 + 外设 + LoRa芯片变更)

| 序号 | 文件 | 变更前 | 变更后 | 说明 | 修正日期 |
|:----:|------|-------|-------|------|:-------:|
| 12 | `BSP/Src/bsp_led.c`, `BSP/Inc/bsp_led.h` | LED_RUN=PA7, LED_LINK=PB0, LED_FAULT=PB1 | LED_BLE=PB5, LED_ERR=PB6, LED_WAKEUP=PB7 | 按实际硬件引脚分配表修正，枚举改名: BSP_LED_RUN→BLE, LINK→ERR, FAULT→WAKEUP | 2025-07 |
| 13 | `BSP/Src/bsp_power.c`, `BSP/Inc/bsp_power.h` | 3 电源域 PB12/PB13/PB14 | 单 PWR_EN=PC12 (MP2451 DC-DC) | 实际硬件只有一路电源使能，移除 domain 枚举，简化为 enable/disable | 2025-07 |
| 14 | `Core/Src/board.c` | USART0 PA9(TX AF1)/PA10(RX AF1) | LPUART PB10(TX AF2)/PB11(RX AF2) | 控制台改用 LPUART 外设，所有 usart_* 调用替换为 lpuart_* | 2025-07 |
| 15 | `Project/RTE/RTOS/rtconfig.h` | EVENT/MUTEX/CONSOLE 被注释 | 取消注释启用 | M3 任务框架需要 EVENT 和 MUTEX; main stack 256→512 | 2025-07 |
| 16 | Docs 及代码 | LoRa 芯片 SX127x | PAN3029 (磐启微电子) | 实际使用 PAN3029，创建专用移植层 pan3029_port.h/c 替代 SX127x 驱动 | 2025-07 |
| 17 | `BSP/Src/pan3029_port.c` | — | SPI0 Mode 0, PSC_16 (4MHz), MSB | PAN3029 SPI 协议: `(addr << 1) \| R/W_bit`, ≤6MHz, 4 寄存器页 | 2025-07 |
| 18 | `System/Src/sys_clock.c` | `HXTAL_STARTUP_TIMEOUT` | <移除重定义> | `gd32l23x.h` 已定义该宏，移除源文件中的重复定义 | 2025-07 |
| 19 | `System/Src/sys_clock.c` | `RCU_PLLSRC_HXTAL_IRC48M` | `RCU_PLLSRC_HXTAL` | GD32L23x SDK 中 PLL 时钟源宏名为 `RCU_PLLSRC_HXTAL` | 2025-07 |
| 20 | `Middlewares/rt-thread/bsp/_template/rtconfig.h` | `//#define RT_USING_EVENT` | `#define RT_USING_EVENT` | Keil 工程优先包含了 `check` 目录下的 rtconfig.h，需在此文件中开启 EVENT/MUTEX 组件 | 2025-07 |
| 21 | `Task/Inc/app_event.h` | `uint32_t` 未定义 | `#include <stdint.h>` | 标准类型 `uint32_t` 依赖 `<stdint.h>` 头文件 | 2026-03 |
| 22 | `Project/LowSensor.uvprojx` | `RT_Thread_Nano/board.c` 参与编译 | `<IncludeInBuild>0</IncludeInBuild>` 排除出编译 | RT-Thread 模板 `bsp/_template/board.c` 与 `Core/board.c` 重复定义 `SysTick_Handler`/`rt_hw_board_init`/`rt_hw_console_output` 等符号，链接报 L6200E | 2026-03 |
| 23 | `Project/LowSensor.uvprojx` | PAN3029 SDK `pan3029_rf.c` 未加入工程 | 在 BSP 组添加 `pan3029_rf.c`; Include Path 增加 `Radio/inc` | 所有 `rf_*` 符号均定义在 SDK 的 `pan3029_rf.c` 中，未加入工程导致 22 个 L6218E 未定义符号错误 | 2026-03 |

---

## 3. 常见 API 差异总结

### 3.1 GD32L23x vs STM32 常见差异

| 类别 | STM32 风格 | GD32L23x 实际 | 注意事项 |
|------|-----------|--------------|---------|
| ADC 通道开关 | `ADC_VREFINT_CHANNEL_SWITCH` | `ADC_INTERNAL_CHANNEL_SWITCH` | GD32 统一为 "INTERNAL" |
| ADC 温度通道 | `ADC_TEMPSENSOR_CHANNEL_SWITCH` | `ADC_TEMP_CHANNEL_SWITCH` | 简写 "TEMP" |
| EXTI 中断分组 | 5~9 和 10~15 分开 | 4~15 共用 `EXTI4_15_IRQn` | M23 内核中断合并 |
| RTC 结构体成员 | `factor_asyn` | `rtc_factor_asyn` | 带 `rtc_` 前缀 |
| PMU 深睡参数 | 多参数 (LDO, 模式, 命令) | 单参数 `(WFI_CMD)` | 简化 API |
| I2C 时序寄存器 | `I2C_TIMING(reg)` | `I2C_TIMING0(i2cx)` | 直接寄存器宏 |
| Timer 结构体 | 有 `repetitioncounter` | 无该字段 | 基础定时器无重复计数 |

### 3.2 开发建议

1. **移植新平台时**，先对照目标 SDK 头文件验证所有宏/函数/结构体成员
2. **API 命名习惯不同时**，以实际 SDK 头文件中的 `#define` 和函数声明为准
3. **编译首次报错**时，优先在 `Driver/inc/` 中搜索正确符号名
4. **维护本文档**，每次修正后及时追加记录

---

## 4. 验证方法

- **编译验证**: KEIL MDK 编译 0 Error
- **符号交叉检查**: 定期用脚本或手动对比 `HAL/Platform/` 中引用的所有宏/函数与 `Driver/inc/` 头文件中的定义
- **代码审查**: PR 时重点审查平台相关文件中的 SDK API 调用

---

*最后更新: 2025-07*
