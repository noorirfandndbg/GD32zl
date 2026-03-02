# HAL 硬件抽象层设计

## 1. 概述

HAL（Hardware Abstraction Layer）是实现**跨芯片可移植性**的核心层。HAL 层仅包含纯头文件接口定义，不包含任何实现代码——实现由 `HAL/Platform/` 目录下的芯片特定文件提供。

### 1.1 设计原则

| 原则 | 说明 |
|------|------|
| **纯接口** | HAL 目录下仅有 `.h` 文件，无 `.c` 文件 |
| **零平台依赖** | 仅包含 `<stdint.h>`、`<stddef.h>`，条件包含 `<stdbool.h>`（避免与 GD32 SDK 的 `bool` enum 冲突），绝不引入厂商头文件 |
| **通用类型** | 所有枚举、结构体使用平台无关的名称 |
| **不透明句柄** | 实例结构体通过 `typedef struct xxx xxx_t;` 前向声明，具体定义在 Platform 层 |
| **统一状态码** | 所有接口返回 `hal_status_t` |
| **MISRA C 风格** | 遵循类型安全和可移植性规范 |

### 1.2 文件清单

| 文件 | 用途 | 必选 |
|------|------|:----:|
| `hal_types.h` | 通用类型、状态码、平台宏 | ✓ |
| `hal_spi.h` | SPI 接口（LoRa + SPI 传感器） | ✓ |
| `hal_i2c.h` | I2C 接口（I2C 传感器） | ✓ |
| `hal_uart.h` | UART 接口（UART 传感器 + 调试） | ✓ |
| `hal_adc.h` | ADC 接口（ADC 传感器 + 电池检测） | ✓ |
| `hal_gpio.h` | GPIO 接口（LED/电源控制/传感器ID） | ✓ |
| `hal_rtc.h` | RTC 接口（定时唤醒） | ✓ |
| `hal_pwr.h` | 电源管理接口（Sleep/Stop/Standby） | ✓ |
| `hal_flash.h` | 内部 Flash 接口（参数存储） | ✓ |
| `hal_wdg.h` | 看门狗接口（IWDG） | ✓ |
| `hal_timer.h` | 定时器接口 | 可选 |

## 2. 通用类型定义 (`hal_types.h`)

```c
#ifndef HAL_TYPES_H
#define HAL_TYPES_H

#ifdef __cplusplus
extern "C" {
#endif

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
    HAL_OK            =  0,     /* 操作成功 */
    HAL_ERR_INVALID   = -1,     /* 参数无效 */
    HAL_ERR_TIMEOUT   = -2,     /* 操作超时 */
    HAL_ERR_BUSY      = -3,     /* 设备忙 */
    HAL_ERR_IO        = -4,     /* IO 错误 */
    HAL_ERR_NOMEM     = -5,     /* 内存不足 */
    HAL_ERR_NOTSUP    = -6,     /* 不支持的操作 */
    HAL_ERR_NOT_INIT  = -7,     /* 未初始化 */
    HAL_ERR_PARAM     = -8      /* 参数错误 */
} hal_status_t;

/* ==================== 通用回调类型 ==================== */
typedef void (*hal_callback_t)(void *ctx);

/* ==================== 平台属性宏（各平台在 hal_platform_defs.h 中覆盖） ===== */

/*
 * 以下宏在 HAL/Platform/xxx/hal_platform_defs.h 中重定义：
 *
 * GD32:  #define HAL_ISR     /* 无特殊关键字 */
 * TI:    #define HAL_ISR     __interrupt
 * RISCV: #define HAL_ISR     __attribute__((interrupt))
 */
#ifndef HAL_ISR
  #define HAL_ISR
#endif

#ifndef HAL_RAMFUNC
  #define HAL_RAMFUNC     /* GD32: __attribute__((section(".ramfunc"))) */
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
 * @retval None
 */
void hal_delay_us(uint32_t us);

/**
 * @brief  毫秒级延时
 * @param  ms  延时毫秒数
 * @retval None
 */
void hal_delay_ms(uint32_t ms);

#endif /* HAL_TYPES_H */
```

## 3. HAL SPI 接口 (`hal_spi.h`)

```c
#ifndef HAL_SPI_H
#define HAL_SPI_H

#include "hal_types.h"

/* ==================== SPI 模式枚举 ==================== */
typedef enum {
    HAL_SPI_MODE_0 = 0,    /* CPOL=0, CPHA=0 */
    HAL_SPI_MODE_1,        /* CPOL=0, CPHA=1 */
    HAL_SPI_MODE_2,        /* CPOL=1, CPHA=0 */
    HAL_SPI_MODE_3         /* CPOL=1, CPHA=1 */
} hal_spi_mode_t;

/* ==================== SPI 角色 ==================== */
typedef enum {
    HAL_SPI_ROLE_MASTER = 0,
    HAL_SPI_ROLE_SLAVE
} hal_spi_role_t;

/* ==================== SPI 配置 ==================== */
typedef struct {
    uint32_t        clock_hz;       /* SPI 时钟频率 (Hz) */
    hal_spi_mode_t  mode;           /* 时钟极性/相位 */
    hal_spi_role_t  role;           /* 主/从 */
    uint8_t         data_bits;      /* 数据位宽: 8 或 16 */
    bool            lsb_first;      /* true: LSB先发, false: MSB先发 */
} hal_spi_config_t;

/* ==================== 不透明实例句柄 ==================== */
typedef struct hal_spi_inst hal_spi_inst_t;

/* ==================== 接口函数 ==================== */

/**
 * @brief  初始化 SPI 实例
 * @param  inst    SPI 实例句柄 (不可为 NULL)
 * @param  cfg     SPI 配置参数 (不可为 NULL)
 * @retval hal_status_t
 */
hal_status_t hal_spi_init(hal_spi_inst_t *inst, const hal_spi_config_t *cfg);

/**
 * @brief  SPI 全双工传输
 * @param  inst    SPI 实例 (不可为 NULL)
 * @param  tx_buf  发送缓冲区 (可为 NULL, 则发送 0xFF)
 * @param  rx_buf  接收缓冲区 (可为 NULL, 则丢弃接收数据)
 * @param  len     传输字节数
 * @retval hal_status_t
 */
hal_status_t hal_spi_transfer(hal_spi_inst_t *inst,
                               const uint8_t *tx_buf,
                               uint8_t *rx_buf,
                               uint16_t len);

/**
 * @brief  SPI 仅发送
 * @param  inst    SPI 实例 (不可为 NULL)
 * @param  data    发送数据缓冲区 (不可为 NULL)
 * @param  len     数据长度 (字节)
 * @retval hal_status_t
 */
hal_status_t hal_spi_transmit(hal_spi_inst_t *inst,
                               const uint8_t *data,
                               uint16_t len);

/**
 * @brief  SPI 仅接收
 * @param  inst    SPI 实例 (不可为 NULL)
 * @param  data    接收数据缓冲区 (不可为 NULL)
 * @param  len     接收长度 (字节)
 * @retval hal_status_t
 */
hal_status_t hal_spi_receive(hal_spi_inst_t *inst,
                              uint8_t *data,
                              uint16_t len);

/**
 * @brief  SPI 传输单字节
 * @param  inst    SPI 实例 (不可为 NULL)
 * @param  tx      发送字节
 * @retval 接收到的字节
 */
uint8_t hal_spi_transfer_byte(hal_spi_inst_t *inst, uint8_t tx);

/**
 * @brief  控制 SPI CS 引脚（手动模式）
 * @param  inst    SPI 实例 (不可为 NULL)
 * @param  active  true=拉低CS, false=释放CS
 * @retval hal_status_t
 */
hal_status_t hal_spi_cs_control(hal_spi_inst_t *inst, bool active);

#endif /* HAL_SPI_H */
```

## 4. HAL I2C 接口 (`hal_i2c.h`)

```c
#ifndef HAL_I2C_H
#define HAL_I2C_H

#include "hal_types.h"

/* ==================== I2C 速率 ==================== */
typedef enum {
    HAL_I2C_SPEED_100K  = 100000,     /* 标准模式 */
    HAL_I2C_SPEED_400K  = 400000,     /* 快速模式 */
    HAL_I2C_SPEED_1M    = 1000000     /* 快速Plus */
} hal_i2c_speed_t;

/* ==================== I2C 配置 ==================== */
typedef struct {
    hal_i2c_speed_t  speed;           /* I2C 速率 */
    uint8_t          addr_bits;       /* 地址位数: 7 或 10 */
} hal_i2c_config_t;

/* ==================== 不透明实例句柄 ==================== */
typedef struct hal_i2c_inst hal_i2c_inst_t;

/* ==================== 接口函数 ==================== */

hal_status_t hal_i2c_init(hal_i2c_inst_t *inst, const hal_i2c_config_t *cfg);

/**
 * @brief  I2C 写数据到从设备
 * @param  inst      I2C 实例 (不可为 NULL)
 * @param  dev_addr  从设备7位地址
 * @param  data      发送数据 (不可为 NULL)
 * @param  len       数据长度
 * @param  timeout   超时 (ms), 0=不超时
 * @retval hal_status_t
 */
hal_status_t hal_i2c_write(hal_i2c_inst_t *inst, uint8_t dev_addr,
                            const uint8_t *data, uint16_t len+
                            uint32_t timeout);

/**
 * @brief  I2C 从从设备读数据
 */
hal_status_t hal_i2c_read(hal_i2c_inst_t *inst, uint8_t dev_addr,
                           uint8_t *data, uint16_t len,
                           uint32_t timeout);

/**
 * @brief  I2C 写寄存器地址后读数据 (常用于传感器)
 * @param  inst      I2C 实例 (不可为 NULL)
 * @param  dev_addr  从设备地址
 * @param  reg_addr  寄存器地址
 * @param  reg_size  寄存器地址字节数 (1 或 2)
 * @param  data      接收缓冲区 (不可为 NULL)
 * @param  len       读取长度
 * @param  timeout   超时 (ms)
 * @retval hal_status_t
 */
hal_status_t hal_i2c_mem_read(hal_i2c_inst_t *inst, uint8_t dev_addr,
                               uint16_t reg_addr, uint8_t reg_size,
                               uint8_t *data, uint16_t len,
                               uint32_t timeout);

/**
 * @brief  I2C 写寄存器地址后写数据
 */
hal_status_t hal_i2c_mem_write(hal_i2c_inst_t *inst, uint8_t dev_addr,
                                uint16_t reg_addr, uint8_t reg_size,
                                const uint8_t *data, uint16_t len,
                                uint32_t timeout);

#endif /* HAL_I2C_H */
```

## 5. HAL UART 接口 (`hal_uart.h`)

```c
#ifndef HAL_UART_H
#define HAL_UART_H

#include "hal_types.h"

/* ==================== 校验位 ==================== */
typedef enum {
    HAL_UART_PARITY_NONE = 0,
    HAL_UART_PARITY_ODD,
    HAL_UART_PARITY_EVEN
} hal_uart_parity_t;

/* ==================== 停止位 ==================== */
typedef enum {
    HAL_UART_STOP_1 = 0,
    HAL_UART_STOP_2
} hal_uart_stop_t;

/* ==================== UART 配置 ==================== */
typedef struct {
    uint32_t            baudrate;     /* 波特率 */
    uint8_t             data_bits;    /* 数据位: 8 或 9 */
    hal_uart_stop_t     stop_bits;    /* 停止位 */
    hal_uart_parity_t   parity;       /* 校验位 */
} hal_uart_config_t;

typedef struct hal_uart_inst hal_uart_inst_t;

/* ==================== 接口函数 ==================== */

hal_status_t hal_uart_init(hal_uart_inst_t *inst, const hal_uart_config_t *cfg);

hal_status_t hal_uart_send(hal_uart_inst_t *inst,
                            const uint8_t *data, uint16_t len,
                            uint32_t timeout);

hal_status_t hal_uart_recv(hal_uart_inst_t *inst,
                            uint8_t *data, uint16_t *len,
                            uint32_t timeout);

/**
 * @brief  注册 UART 接收回调 (中断模式)
 * @param  inst  UART 实例 (不可为 NULL)
 * @param  cb    回调函数, 参数为接收到的字节
 * @param  ctx   用户上下文 (可为 NULL)
 * @retval hal_status_t
 */
hal_status_t hal_uart_register_rx_callback(hal_uart_inst_t *inst,
                                            void (*cb)(uint8_t byte, void *ctx),
                                            void *ctx);

/**
 * @brief  注册 UART 空闲中断回调 (帧检测)
 */
hal_status_t hal_uart_register_idle_callback(hal_uart_inst_t *inst,
                                              hal_callback_t cb,
                                              void *ctx);

bool hal_uart_is_tx_busy(hal_uart_inst_t *inst);

#endif /* HAL_UART_H */
```

## 6. HAL ADC 接口 (`hal_adc.h`)

```c
#ifndef HAL_ADC_H
#define HAL_ADC_H

#include "hal_types.h"

/* ==================== ADC 分辨率 ==================== */
typedef enum {
    HAL_ADC_RES_12BIT = 0,
    HAL_ADC_RES_10BIT,
    HAL_ADC_RES_8BIT
} hal_adc_resolution_t;

/* ==================== ADC 通道 ==================== */
typedef uint8_t hal_adc_channel_t;   /* 0~15 */

/* ==================== ADC 配置 ==================== */
typedef struct {
    hal_adc_resolution_t  resolution;
    uint32_t              sample_time_ns;    /* 采样时间 (纳秒) */
} hal_adc_config_t;

typedef struct hal_adc_inst hal_adc_inst_t;

/* ==================== 接口函数 ==================== */

hal_status_t hal_adc_init(hal_adc_inst_t *inst, const hal_adc_config_t *cfg);

/**
 * @brief  读取单通道 ADC 值 (阻塞)
 * @param  inst     ADC 实例 (不可为 NULL)
 * @param  channel  ADC 通道号
 * @param  value    输出原始 ADC 值 (不可为 NULL)
 * @retval hal_status_t
 */
hal_status_t hal_adc_read(hal_adc_inst_t *inst,
                           hal_adc_channel_t channel,
                           uint16_t *value);

/**
 * @brief  读取 MCU 内部温度传感器 (已转换为 ℃)
 */
hal_status_t hal_adc_read_temperature(hal_adc_inst_t *inst, float *temp_c);

/**
 * @brief  读取内部参考电压 (用于校准)
 */
hal_status_t hal_adc_read_vrefint(hal_adc_inst_t *inst, uint16_t *vref_mv);

#endif /* HAL_ADC_H */
```

## 7. HAL GPIO 接口 (`hal_gpio.h`)

```c
#ifndef HAL_GPIO_H
#define HAL_GPIO_H

#include "hal_types.h"

/* ==================== GPIO 方向 ==================== */
typedef enum {
    HAL_GPIO_DIR_INPUT = 0,
    HAL_GPIO_DIR_OUTPUT
} hal_gpio_dir_t;

/* ==================== GPIO 上拉/下拉 ==================== */
typedef enum {
    HAL_GPIO_PULL_NONE = 0,
    HAL_GPIO_PULL_UP,
    HAL_GPIO_PULL_DOWN
} hal_gpio_pull_t;

/* ==================== GPIO 输出模式 ==================== */
typedef enum {
    HAL_GPIO_OTYPE_PP = 0,     /* 推挽 */
    HAL_GPIO_OTYPE_OD          /* 开漏 */
} hal_gpio_otype_t;

/* ==================== GPIO 中断触发类型 ==================== */
typedef enum {
    HAL_GPIO_INT_RISING = 0,
    HAL_GPIO_INT_FALLING,
    HAL_GPIO_INT_BOTH
} hal_gpio_int_type_t;

/* ==================== GPIO 引脚配置 ==================== */
typedef struct {
    uint32_t          port;        /* GPIO 端口标识（平台定义） */
    uint32_t          pin;         /* GPIO 引脚号 */
    hal_gpio_dir_t    direction;   /* 方向 */
    hal_gpio_pull_t   pull;        /* 上下拉 */
    hal_gpio_otype_t  otype;       /* 输出模式 */
} hal_gpio_config_t;

typedef struct hal_gpio_inst hal_gpio_inst_t;

/* ==================== 接口函数 ==================== */

hal_status_t hal_gpio_init(hal_gpio_inst_t *inst, const hal_gpio_config_t *cfg);
hal_status_t hal_gpio_write(hal_gpio_inst_t *inst, bool value);
bool         hal_gpio_read(hal_gpio_inst_t *inst);
hal_status_t hal_gpio_toggle(hal_gpio_inst_t *inst);

/**
 * @brief  注册 GPIO 中断回调
 * @param  inst   GPIO 实例 (不可为 NULL)
 * @param  type   中断触发类型
 * @param  cb     回调函数 (不可为 NULL)
 * @param  ctx    用户上下文 (可为 NULL)
 * @retval hal_status_t
 */
hal_status_t hal_gpio_register_interrupt(hal_gpio_inst_t *inst,
                                          hal_gpio_int_type_t type,
                                          hal_callback_t cb,
                                          void *ctx);

#endif /* HAL_GPIO_H */
```

## 8. HAL RTC 接口 (`hal_rtc.h`)

```c
#ifndef HAL_RTC_H
#define HAL_RTC_H

#include "hal_types.h"

/* ==================== RTC 时间结构体 ==================== */
typedef struct {
    uint16_t  year;       /* 2000~2099 */
    uint8_t   month;      /* 1~12 */
    uint8_t   day;        /* 1~31 */
    uint8_t   hour;       /* 0~23 */
    uint8_t   minute;     /* 0~59 */
    uint8_t   second;     /* 0~59 */
} hal_rtc_time_t;

typedef struct hal_rtc_inst hal_rtc_inst_t;

/* ==================== 接口函数 ==================== */

hal_status_t hal_rtc_init(hal_rtc_inst_t *inst);
hal_status_t hal_rtc_set_time(hal_rtc_inst_t *inst, const hal_rtc_time_t *time);
hal_status_t hal_rtc_get_time(hal_rtc_inst_t *inst, hal_rtc_time_t *time);

/**
 * @brief  设置 RTC 闹钟唤醒 (用于周期性从低功耗模式唤醒)
 * @param  inst       RTC 实例 (不可为 NULL)
 * @param  seconds    闹钟间隔秒数
 * @param  cb         闹钟回调 (可为 NULL)
 * @param  ctx        用户上下文 (可为 NULL)
 * @retval hal_status_t
 */
hal_status_t hal_rtc_set_alarm(hal_rtc_inst_t *inst,
                                uint32_t seconds,
                                hal_callback_t cb,
                                void *ctx);

/**
 * @brief  获取 RTC 计数器值（单调递增，用于时间戳）
 * @param  inst  RTC 实例 (不可为 NULL)
 * @retval 从某个基准时刻起的秒数
 */
uint32_t hal_rtc_get_counter(hal_rtc_inst_t *inst);

#endif /* HAL_RTC_H */
```

## 9. HAL 电源管理接口 (`hal_pwr.h`)

```c
#ifndef HAL_PWR_H
#define HAL_PWR_H

#include "hal_types.h"

/* ==================== 低功耗模式 ==================== */
typedef enum {
    HAL_PWR_MODE_SLEEP    = 0,     /* Sleep 模式: CPU 停止，外设运行 */
    HAL_PWR_MODE_STOP     = 1,     /* Stop/DeepSleep 模式: 大部分时钟关闭 */
    HAL_PWR_MODE_STANDBY  = 2      /* Standby 模式: 仅 RTC/IWDG/唤醒引脚保持 */
} hal_pwr_mode_t;

/* ==================== 唤醒源 ==================== */
typedef enum {
    HAL_WAKEUP_RTC    = 0x01,      /* RTC 闹钟唤醒 */
    HAL_WAKEUP_PIN    = 0x02,      /* 外部引脚唤醒 */
    HAL_WAKEUP_WDG    = 0x04,      /* 看门狗复位 */
    HAL_WAKEUP_RESET  = 0x08       /* 外部复位 */
} hal_wakeup_source_t;

typedef struct hal_pwr_inst hal_pwr_inst_t;

/* ==================== 接口函数 ==================== */

/**
 * @brief  进入低功耗模式
 * @param  inst  电源管理实例 (不可为 NULL)
 * @param  mode  目标低功耗模式
 * @retval hal_status_t (唤醒后返回)
 */
hal_status_t hal_pwr_enter_low_power(hal_pwr_inst_t *inst, hal_pwr_mode_t mode);

/**
 * @brief  获取上次唤醒源
 * @param  inst  电源管理实例 (不可为 NULL)
 * @retval hal_wakeup_source_t 唤醒源标志位
 */
hal_wakeup_source_t hal_pwr_get_wakeup_source(hal_pwr_inst_t *inst);

/**
 * @brief  清除唤醒标志
 */
hal_status_t hal_pwr_clear_wakeup_flags(hal_pwr_inst_t *inst);

/**
 * @brief  配置唤醒引脚
 * @param  inst  电源管理实例 (不可为 NULL)
 * @param  pin   唤醒引脚编号 (平台相关)
 * @param  enable 使能/禁用
 */
hal_status_t hal_pwr_config_wakeup_pin(hal_pwr_inst_t *inst,
                                        uint8_t pin,
                                        bool enable);

#endif /* HAL_PWR_H */
```

## 10. HAL 内部 Flash 接口 (`hal_flash.h`)

```c
#ifndef HAL_FLASH_H
#define HAL_FLASH_H

#include "hal_types.h"

typedef struct hal_flash_inst hal_flash_inst_t;

/* ==================== 接口函数 ==================== */

/**
 * @brief  解锁 Flash 写操作
 */
hal_status_t hal_flash_unlock(hal_flash_inst_t *inst);

/**
 * @brief  锁定 Flash 写操作
 */
hal_status_t hal_flash_lock(hal_flash_inst_t *inst);

/**
 * @brief  擦除指定页
 * @param  inst     Flash 实例 (不可为 NULL)
 * @param  address  页起始地址
 * @retval hal_status_t
 */
hal_status_t hal_flash_erase_page(hal_flash_inst_t *inst, uint32_t address);

/**
 * @brief  写数据到 Flash
 * @param  inst     Flash 实例 (不可为 NULL)
 * @param  address  目标地址 (必须对齐)
 * @param  data     数据缓冲区 (不可为 NULL)
 * @param  len      数据长度 (字节)
 * @retval hal_status_t
 */
hal_status_t hal_flash_write(hal_flash_inst_t *inst,
                              uint32_t address,
                              const uint8_t *data,
                              uint32_t len);

/**
 * @brief  从 Flash 读数据
 * @param  inst     Flash 实例 (不可为 NULL)
 * @param  address  源地址
 * @param  data     接收缓冲区 (不可为 NULL)
 * @param  len      读取长度 (字节)
 * @retval hal_status_t
 */
hal_status_t hal_flash_read(hal_flash_inst_t *inst,
                             uint32_t address,
                             uint8_t *data,
                             uint32_t len);

/**
 * @brief  获取 Flash 页大小
 */
uint32_t hal_flash_get_page_size(hal_flash_inst_t *inst);

#endif /* HAL_FLASH_H */
```

## 11. HAL 看门狗接口 (`hal_wdg.h`)

```c
#ifndef HAL_WDG_H
#define HAL_WDG_H

#include "hal_types.h"

typedef struct hal_wdg_inst hal_wdg_inst_t;

/**
 * @brief  初始化独立看门狗
 * @param  inst        看门狗实例 (不可为 NULL)
 * @param  timeout_ms  超时时间 (毫秒)
 * @retval hal_status_t
 */
hal_status_t hal_wdg_init(hal_wdg_inst_t *inst, uint32_t timeout_ms);

/**
 * @brief  喂狗（刷新计数器）
 */
hal_status_t hal_wdg_refresh(hal_wdg_inst_t *inst);

/**
 * @brief  检查上次复位是否由看门狗触发
 * @retval true=看门狗复位, false=其他原因
 */
bool hal_wdg_was_reset(hal_wdg_inst_t *inst);

#endif /* HAL_WDG_H */
```

## 12. Platform 层实现规范

### 12.1 实现文件结构

每个芯片平台在 `HAL/Platform/` 目录下创建子文件夹，实现所有 HAL 接口：

```
HAL/Platform/
└── gd32l23x/
    ├── hal_platform_defs.h      // 平台宏定义 (HAL_ISR, HAL_RAMFUNC 等)
    ├── hal_spi_gd32.c           // SPI HAL 实现
    ├── hal_i2c_gd32.c           // I2C HAL 实现
    ├── hal_uart_gd32.c          // UART HAL 实现
    ├── hal_adc_gd32.c           // ADC HAL 实现
    ├── hal_gpio_gd32.c          // GPIO HAL 实现
    ├── hal_rtc_gd32.c           // RTC HAL 实现
    ├── hal_pwr_gd32.c           // 电源管理 HAL 实现
    ├── hal_flash_gd32.c         // 内部 Flash HAL 实现
    ├── hal_wdg_gd32.c           // 看门狗 HAL 实现
    └── hal_delay_gd32.c         // 延时函数实现
```

### 12.2 实例结构体定义示例

```c
/* hal_spi_gd32.c 内部 */
#include "gd32l23x.h"
#include "gd32l23x_spi.h"
#include "hal_spi.h"

/* 定义不透明句柄的具体结构 */
struct hal_spi_inst {
    uint32_t    spi_periph;         /* GD32 SPI 外设: SPI0 / SPI1 */
    uint32_t    cs_port;            /* CS GPIO 端口 */
    uint32_t    cs_pin;             /* CS GPIO 引脚 */
    bool        initialized;        /* 初始化标志 */
};

/* 预定义实例（全局静态变量） */
static struct hal_spi_inst g_spi0_inst = {
    .spi_periph = SPI0,
    .cs_port    = GPIOA,
    .cs_pin     = GPIO_PIN_4,
    .initialized = false
};

/* 对外暴露实例指针 */
hal_spi_inst_t *const g_hal_spi0 = &g_spi0_inst;
```

### 12.3 切换芯片的步骤

1. 创建 `HAL/Platform/stm32l4/` 目录
2. 实现所有 `hal_xxx_stm32.c` 文件
3. 提供 `hal_platform_defs.h`
4. 修改 Keil Include Path 指向新平台目录
5. 替换 `Startup/` 和 `CMSIS/` 文件
6. **BSP / Sensor / Task / Application 层代码完全不用修改**

## 13. 移植性保证清单

| 检查项 | 标准 |
|--------|------|
| HAL 头文件无平台 include | ✓ 仅 stdint/stdbool/stddef |
| BSP 层不调用厂商库函数 | ✓ 仅通过 HAL 接口 |
| Sensor 层不包含 RTOS 头文件 | ✓ RTOS 无关 |
| Task 层不包含芯片头文件 | ✓ 无 gd32l23x.h |
| 无硬件地址常量上浮 | ✓ 集中在 Platform 层 |
| 无编译器指令上浮 | ✓ `#pragma` `__attribute__` 仅在 Platform |
