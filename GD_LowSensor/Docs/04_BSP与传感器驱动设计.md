# BSP 与传感器驱动设计

## 1. 概述

本文档描述 BSP 层（板级支持包）和 Sensor 层（传感器抽象框架）的设计。BSP 层封装板上外设的应用级操作；Sensor 层通过工厂模式 + 虚函数表实现多种传感器类型的统一管理。

## 2. BSP 层设计

### 2.1 BSP 模块列表

| 模块 | 文件 | 职责 | 依赖 HAL | 状态 |
|------|------|------|---------|:----:|
| LoRa 模块 | `bsp_lora.c/h` | **PAN3029** 驱动（SPI 通信、收发控制） | hal_spi, hal_gpio | ✅ |
| PAN3029 移植层 | `pan3029_port.c/h` | PAN3029 SDK 移植接口 (rf_port_t) | GD32 SPI0 | ✅ |
| 电源控制 | `bsp_power.c/h` | 单路 PWR_EN=PC12 (MP2451 DC-DC) | hal_gpio | ✅ |
| 电池监测 | `bsp_battery.c/h` | 电池电压 ADC 采样 (PB0=ADC_IN8)、LUT 电量估算 | hal_adc | ✅ |
| LED 状态灯 | `bsp_led.c/h` | 3 LED: BLE(PB5)/ERR(PB6)/WAKEUP(PB7)，闪烁模式管理 | hal_gpio | ✅ |
| 传感器管理 | `sensor_manager.c/h` | 虚函数表 + 注册表 + 自动探测框架 | hal_i2c | ✅ |
| 显示屏 | `bsp_display.c/h` | I2C OLED 显示屏驱动（0.96寸 128×64 SSD1306） | hal_i2c, hal_gpio | 🔲 |
| 霍尔开关 | `bsp_hall.c/h` | 磁铁检测、EXTI 中断唤醒显示模块 | hal_gpio | 🔲 |

### 2.2 LoRa 模块驱动 (`bsp_lora`)

LoRa 模块使用 **PAN3029** (磐启微电子) 射频芯片，通过 SPI0 与 MCU 连接。

> **注意**: 原设计文档写 SX1278 / SX1262，实际硬件为 PAN3029。
> 移植层 `pan3029_port.c/h` 实现了 `rf_port_t` 全部 11 个函数指针。

#### 2.2.1 硬件连接

| PAN3029 引脚 | MCU 引脚 | 功能 |
|-------------|---------|------|
| MOSI | PA7 (SPI0_MOSI AF0) | SPI 数据输入 |
| MISO | PA6 (SPI0_MISO AF0) | SPI 数据输出 |
| SCK | PA5 (SPI0_SCK AF0) | SPI 时钟 (4 MHz) |
| NSS | PA4 (GPIO Output) | 片选 (软件控制) |
| NRST | PA8 (GPIO Output) | 硬件复位 (低有效) |
| IRQ/DIO0 | PB1 (EXTI Input) | TxDone / RxDone 中断 |

#### 2.2.2 LoRa 配置结构体

```c
typedef struct {
    hal_spi_inst_t   *p_spi;        /* SPI 实例 */
    hal_gpio_inst_t  *p_cs;         /* CS 引脚 */
    hal_gpio_inst_t  *p_rst;        /* RESET 引脚 */
    hal_gpio_inst_t  *p_dio0;       /* DIO0 中断引脚 */
    hal_gpio_inst_t  *p_dio1;       /* DIO1 引脚 (可为 NULL) */
} bsp_lora_hw_t;

typedef struct {
    uint32_t  frequency_hz;         /* 载波频率 (如 433000000, 868000000) */
    uint8_t   bandwidth;            /* 带宽 (125/250/500 kHz) */
    uint8_t   spreading_factor;     /* 扩频因子 SF7~SF12 */
    uint8_t   coding_rate;          /* 编码率 4/5~4/8 */
    int8_t    tx_power_dbm;         /* 发射功率 dBm */
    uint16_t  preamble_len;         /* 前导码长度 */
    bool      crc_enable;           /* CRC 使能 */
} bsp_lora_rf_config_t;
```

#### 2.2.3 公共接口

| 函数 | 说明 |
|------|------|
| `bsp_lora_init(hw, rf_cfg)` | 初始化 LoRa 模块（SPI 验证 + RF 参数配置） |
| `bsp_lora_send(data, len)` | 发送数据包（阻塞等待 TxDone） |
| `bsp_lora_recv(buf, max_len, timeout_ms)` | 接收数据包（带超时） |
| `bsp_lora_set_rx_mode()` | 进入接收模式 |
| `bsp_lora_sleep()` | LoRa 进入 Sleep 模式（最低功耗） |
| `bsp_lora_wakeup()` | 从 Sleep 唤醒 |
| `bsp_lora_get_rssi()` | 获取上次接收的 RSSI |
| `bsp_lora_get_snr()` | 获取上次接收的 SNR |
| `bsp_lora_set_frequency(freq)` | 动态修改频率 |

#### 2.2.4 LoRa 状态机

```
        ┌──────────┐
        │  SLEEP   │◄──── bsp_lora_sleep()
        └────┬─────┘
  bsp_lora_  │
  wakeup()   │
        ┌────▼─────┐
   ┌────│ STANDBY  │ ◄── bsp_lora_init() 完成后
   │    └────┬─────┘
   │         │
   │    ┌────▼─────┐     ┌──────────┐
   │    │   TX     │────▶│ TX_DONE  │──▶ 回到 STANDBY
   │    └──────────┘     └──────────┘
   │         │
   │    ┌────▼─────┐     ┌──────────┐
   └───▶│   RX     │────▶│ RX_DONE  │──▶ 回到 STANDBY
        └──────────┘     └──────────┘
                              │
                         ┌────▼─────┐
                         │RX_TIMEOUT│──▶ 回到 STANDBY
                         └──────────┘
```

### 2.3 电源控制 (`bsp_power`)

```c
/* 电源域定义 */
typedef enum {
    BSP_POWER_DOMAIN_SENSOR   = 0,   /* 传感器供电 */
    BSP_POWER_DOMAIN_LORA     = 1,   /* LoRa 模块供电 */
    BSP_POWER_DOMAIN_DISPLAY  = 2,   /* 显示模块供电 */
    BSP_POWER_DOMAIN_MAX
} bsp_power_domain_t;

/* 接口 */
hal_status_t bsp_power_init(void);
hal_status_t bsp_power_enable(bsp_power_domain_t domain);
hal_status_t bsp_power_disable(bsp_power_domain_t domain);
bool         bsp_power_is_enabled(bsp_power_domain_t domain);
void         bsp_power_disable_all(void);
```

> **实现说明 (2025-07 已完成)**：
> - GPIO 引脚: Sensor=PB12, LoRa=PB13, Display=PB14 (均为推挽输出, 高电平有效)
> - 电源域使能后有稳定延时: Sensor=50ms, LoRa=10ms, Display=20ms
> - 采用配置表 (`power_domain_cfg_t`) 管理各域的 GPIO/RCU/极性/延时参数
> - 初始化时默认关闭所有电源域
> - 源文件: `BSP/Inc/bsp_power.h` + `BSP/Src/bsp_power.c`

### 2.4 电池监测 (`bsp_battery`)

```c
typedef struct {
    uint16_t  voltage_mv;        /* 电池电压 (mV) */
    uint8_t   percentage;        /* 电量百分比 (0~100) */
    bool      is_low;            /* 低电量标志 (< 阈值) */
    bool      is_critical;       /* 极低电量标志 (< 临界阈值) */
} bsp_battery_info_t;

hal_status_t bsp_battery_init(hal_adc_inst_t *adc);
hal_status_t bsp_battery_read(bsp_battery_info_t *info);

/* 电池电压-电量映射表 (锂电池非线性放电曲线) */
/* 在 bsp_battery.c 中实现查表或线性插值 */
```

### 2.5 LED 状态指示 (`bsp_led`)

本项目使用 3 个独立 LED 表示不同系统状态：

| LED | 颜色 | 功能 | GPIO |
|-----|------|------|------|
| LED_RUN | 绿色 | 正常运行指示 | PA_x |
| LED_LINK | 蓝色 | 网关连接状态 (有ACK回复=已连接) | PB_x |
| LED_FAULT | 红色 | 系统故障指示 | PC_x |

```c
/* LED 标识 */
typedef enum {
    BSP_LED_RUN   = 0,    /* 绿色: 正常运行 */
    BSP_LED_LINK  = 1,    /* 蓝色: 网关连接 */
    BSP_LED_FAULT = 2,    /* 红色: 系统故障 */
    BSP_LED_MAX
} bsp_led_id_t;

typedef enum {
    BSP_LED_MODE_OFF     = 0,    /* 关闭 */
    BSP_LED_MODE_ON,             /* 常亮 */
    BSP_LED_MODE_BLINK_SLOW,     /* 慢闪 (1Hz) — 正常运行 */
    BSP_LED_MODE_BLINK_FAST,     /* 快闪 (5Hz) — 通信中 */
    BSP_LED_MODE_BLINK_SOS       /* SOS 闪烁 — 严重错误 */
} bsp_led_mode_t;

hal_status_t bsp_led_init(void);
hal_status_t bsp_led_set(bsp_led_id_t id, bsp_led_mode_t mode);
void         bsp_led_all_off(void);           /* 睡眠前关闭所有 LED */
void         bsp_led_tick(void);              /* 在定时器或主循环中调用 */
```

**典型 LED 表现逻辑：**

| 系统状态 | LED_RUN | LED_LINK | LED_FAULT |
|---------|---------|----------|-----------|
| 初始化中 | 快闪 | 关 | 关 |
| 正常运行 + 已连接 | 慢闪 | 常亮 | 关 |
| 正常运行 + 未连接 | 慢闪 | 关 | 关 |
| 传感器故障 | 关 | 保持 | 慢闪 |
| 通信失败 | 保持 | 快闪 | 关 |
| 严重故障 | 关 | 关 | SOS闪 |
| 深度睡眠 | 关 | 关 | 关 |

> **实现说明 (2025-07 已完成)**：
> - GPIO 引脚: LED_RUN=PA7, LED_LINK=PB0, LED_FAULT=PB1 (低电平点亮)
> - 闪烁由 `bsp_led_tick()` 驱动, 需以 10ms 间隔调用
> - 慢闪半周期 500ms (1Hz), 快闪半周期 100ms (5Hz)
> - SOS 模式完整实现: 点(100ms) + 划(300ms) + 间隔, 序列长度 18 步
> - 采用配置表 (`led_hw_t`) + 状态机 (`led_state_t`) 架构
> - 源文件: `BSP/Inc/bsp_led.h` + `BSP/Src/bsp_led.c`

### 2.6 I2C OLED 显示屏 (`bsp_display`)

#### 2.6.1 硬件参数

| 参数 | 值 | 说明 |
|------|------|------|
| 驱动芯片 | SSD1306 | 常用低功耗 OLED 驱动 |
| 分辨率 | 128×64 | 0.96寸 |
| 接口 | I2C | 地址 0x3C (7-bit) |
| 显示内存 | 1KB (128×64/8) | MCU 端 GRAM 缓冲 |
| 工作电压 | 3.3V | 由显示电源域 (V_DISP) 提供 |

#### 2.6.2 公共接口

```c
typedef struct {
    hal_i2c_inst_t *p_i2c;        /* I2C 实例 */
    uint8_t         addr;          /* I2C 地址 (0x3C) */
    uint8_t         gram[1024];    /* 显存缓冲 128×64/8 */
    bool            is_on;         /* 显示屏开启状态 */
} bsp_display_t;

hal_status_t bsp_display_init(bsp_display_t *self, hal_i2c_inst_t *p_i2c);
hal_status_t bsp_display_clear(bsp_display_t *self);
hal_status_t bsp_display_refresh(bsp_display_t *self);  /* GRAM 刷新到屏 */
hal_status_t bsp_display_on(bsp_display_t *self);
hal_status_t bsp_display_off(bsp_display_t *self);

/* 文字显示 */
void bsp_display_draw_string(bsp_display_t *self, uint8_t x, uint8_t y,
                              const char *str, uint8_t font_size);
/* 数值显示 (带小数点) */
void bsp_display_draw_float(bsp_display_t *self, uint8_t x, uint8_t y,
                             float value, uint8_t decimals);
/* 图标 */
void bsp_display_draw_icon(bsp_display_t *self, uint8_t x, uint8_t y,
                            const uint8_t *icon, uint8_t w, uint8_t h);
```

#### 2.6.3 显示屏布局设计

```
┌─────────────────────────┐
│   LowSensor  v1.0    │  ← 第1行: 产品名 + 版本
│─────────────────────────│
│ SHT30  [OK]  📡[OK]  │  ← 第2行: 传感器类型 + LoRa状态
│ Temp: 25.3℃         │  ← 第3行: 传感器数据 通道1
│ Humi: 65.2%RH       │  ← 第4行: 传感器数据 通道2
│─────────────────────────│
│ BAT:85% ▓▓▓▓░  Addr:01│  ← 第5行: 电量 + 节点地址
│ Period:60s   14dBm  │  ← 第6行: 采样周期 + 发射功率
└─────────────────────────┘
```

#### 2.6.4 显示刷新策略

- 显示屏仅在霍尔开关触发后开启，不参与常规采集周期
- 开启后首次刷新全屏，之后仅动态数据局部刷新
- 超时断电前发送 `SSD1306_DISPLAYOFF` 命令
- 睡眠模式下显示屏电源域完全关断，0 功耗

### 2.7 霍尔开关 (`bsp_hall`)

霍尔开关用于检测外部磁铁靠近，触发显示模块上电并唤醒屏幕显示。支持在深度睡眠中通过 EXTI 中断唤醒 MCU。

```c
typedef enum {
    BSP_HALL_STATE_OPEN   = 0,   /* 无磁场 → 显示关闭 */
    BSP_HALL_STATE_CLOSED = 1,   /* 磁场靠近 → 显示开启 */
} bsp_hall_state_t;

typedef void (*bsp_hall_callback_t)(bsp_hall_state_t state);

hal_status_t      bsp_hall_init(hal_gpio_inst_t *p_gpio);
bsp_hall_state_t  bsp_hall_get_state(void);
hal_status_t      bsp_hall_set_callback(bsp_hall_callback_t cb);
void              bsp_hall_irq_handler(void);  /* EXTI ISR 中调用 */
```

**显示模块工作流程：**

```
磁铁靠近
    │
    ▼ EXTI 中断 (可在睡眠中唤醒 MCU)
┌───────────────────┐
│ 1. 显示电源域上电  │  ← bsp_power_enable(DISP)
│ 2. SSD1306 初始化   │  ← bsp_display_init()
│ 3. 刷新显示内容     │  ← 显示系统状态+传感器数据
│ 4. 启动超时定时器   │  ← 可配置 10~120 秒
└─────────┬─────────┘
          │
    超时到达 / 磁铁离开
          │
┌─────────▼─────────┐
│ 5. SSD1306 OFF       │
│ 6. 显示电源域断电  │  ← bsp_power_disable(DISP)
│ 7. I2C 引脚设模拟   │  ← 防漏电
└───────────────────┘
```

## 3. Sensor 层设计 — 传感器抽象框架

### 3.1 架构概览

```
                   ┌──────────────────────────┐
                   │  sensor_ops_t            │  虚函数表（接口）
                   ├──────────────────────────┤
                   │ pf_init()                │  初始化传感器
                   │ pf_read_data()           │  采集数据
                   │ pf_get_info()            │  获取传感器信息
                   │ pf_sleep()               │  传感器进入低功耗
                   │ pf_wakeup()              │  传感器唤醒
                   │ pf_self_test()           │  自检
                   └──────────┬───────────────┘
                              │
                   ┌──────────▼───────────────┐
                   │     sensor_t             │  传感器基类
                   ├──────────────────────────┤
                   │ ops (虚函数表指针)        │
                   │ type (传感器类型)         │
                   │ comm_type (通信接口类型)  │
                   │ data (传感器数据)         │
                   │ config (配置参数)         │
                   │ is_inited               │
                   └──────────┬───────────────┘
                              │
          ┌───────────────────┼────────────────────┐
          │                   │                    │
┌─────────▼──────┐  ┌────────▼───────┐  ┌─────────▼──────┐
│  sensor_sht30  │  │ sensor_bmp280  │  │ sensor_adc_    │
│  (温湿度 I2C)  │  │ (气压 SPI)     │  │ generic (模拟) │
│  TYPE = 0x01   │  │ TYPE = 0x02    │  │ TYPE = 0x10    │
└────────────────┘  └────────────────┘  └────────────────┘
```

### 3.2 核心类型定义 (`sensor_types.h`)

```c
#ifndef SENSOR_TYPES_H
#define SENSOR_TYPES_H

#include <stdint.h>
#include <stdbool.h>

/* ==================== 传感器类型枚举 ==================== */
typedef enum {
    SENSOR_TYPE_UNKNOWN       = 0x00,
    
    /* I2C 传感器 */
    SENSOR_TYPE_SHT30         = 0x01,    /* SHT30 温湿度 */
    SENSOR_TYPE_SHT40         = 0x02,    /* SHT40 温湿度 */
    SENSOR_TYPE_BMP280_I2C    = 0x03,    /* BMP280 气压 (I2C) */
    SENSOR_TYPE_AHT20         = 0x04,    /* AHT20 温湿度 */
    
    /* SPI 传感器 */
    SENSOR_TYPE_BMP280_SPI    = 0x10,    /* BMP280 气压 (SPI) */
    SENSOR_TYPE_ADXL345       = 0x11,    /* ADXL345 加速度 */
    
    /* UART 传感器 */
    SENSOR_TYPE_MODBUS_GENERIC = 0x20,   /* 通用 Modbus RTU 传感器 */
    SENSOR_TYPE_GPS            = 0x21,   /* GPS/GNSS 模块 */
    
    /* ADC 传感器 */
    SENSOR_TYPE_ADC_VOLTAGE   = 0x30,    /* 电压传感器 (分压采样) */
    SENSOR_TYPE_ADC_CURRENT   = 0x31,    /* 电流传感器 (如 ACS712) */
    SENSOR_TYPE_ADC_NTC       = 0x32,    /* NTC 热敏电阻 */
    SENSOR_TYPE_ADC_4_20MA    = 0x33,    /* 4-20mA 变送器 */
    
    SENSOR_TYPE_MAX
} sensor_type_t;

/* ==================== 通信接口类型 ==================== */
typedef enum {
    SENSOR_COMM_SPI  = 0,
    SENSOR_COMM_I2C  = 1,
    SENSOR_COMM_UART = 2,
    SENSOR_COMM_ADC  = 3
} sensor_comm_type_t;

/* ==================== 传感器数据（通用容器） ==================== */
typedef struct {
    float     values[8];           /* 最多 8 个数据通道 */
    uint8_t   num_values;          /* 有效通道数 */
    uint32_t  timestamp;           /* 采集时间戳 (RTC 秒) */
    bool      valid;               /* 数据是否有效 */
    uint8_t   error_code;          /* 错误码 (0=正常) */
} sensor_data_t;

/* ==================== 传感器信息 ==================== */
typedef struct {
    sensor_type_t       type;          /* 传感器类型 */
    sensor_comm_type_t  comm_type;     /* 通信接口类型 */
    const char         *name;          /* 传感器名称字符串 */
    uint8_t             data_channels; /* 数据通道数 */
    const char        **channel_names; /* 通道名称数组 */
    const char        **channel_units; /* 通道单位数组 */
} sensor_info_t;

/* ==================== 传感器滤波配置 ==================== */
typedef struct {
    uint8_t   filter_type;           /* 0=无, 1=一阶低通, 2=移动平均 */
    float     alpha;                 /* 一阶低通系数 (0~1, 越小越平滑) */
    uint8_t   window_size;           /* 移动平均窗口大小 */
} sensor_filter_config_t;

/* ==================== 传感器返回状态 ==================== */
typedef enum {
    SENSOR_OK          =  0,
    SENSOR_ERR_INIT    = -1,
    SENSOR_ERR_PARAM   = -2,
    SENSOR_ERR_COMM    = -3,
    SENSOR_ERR_TIMEOUT = -4,
    SENSOR_ERR_DATA    = -5,    /* 数据校验失败 */
    SENSOR_ERR_NOTSUP  = -6
} sensor_status_t;

#endif /* SENSOR_TYPES_H */
```

### 3.3 传感器接口定义 (`sensor_interface.h`)

```c
#ifndef SENSOR_INTERFACE_H
#define SENSOR_INTERFACE_H

#include "sensor_types.h"

/* ==================== 前向声明 ==================== */
typedef struct sensor_s sensor_t;

/* ==================== 虚函数表 ==================== */
typedef struct {
    /**
     * @brief  初始化传感器
     * @param  self  传感器实例 (不可为 NULL)
     * @retval sensor_status_t
     */
    sensor_status_t (*pf_init)(sensor_t *self);

    /**
     * @brief  采集一次传感器数据
     * @param  self  传感器实例 (不可为 NULL)
     * @param  data  输出数据结构体 (不可为 NULL)
     * @retval sensor_status_t
     */
    sensor_status_t (*pf_read_data)(sensor_t *self, sensor_data_t *data);

    /**
     * @brief  获取传感器信息 (类型、名称、通道等)
     * @param  self  传感器实例 (不可为 NULL)
     * @param  info  输出信息结构体 (不可为 NULL)
     * @retval sensor_status_t
     */
    sensor_status_t (*pf_get_info)(sensor_t *self, sensor_info_t *info);

    /**
     * @brief  传感器进入低功耗模式
     * @param  self  传感器实例 (不可为 NULL)
     * @retval sensor_status_t
     */
    sensor_status_t (*pf_sleep)(sensor_t *self);

    /**
     * @brief  传感器从低功耗模式唤醒
     * @param  self  传感器实例 (不可为 NULL)
     * @retval sensor_status_t
     */
    sensor_status_t (*pf_wakeup)(sensor_t *self);

    /**
     * @brief  传感器自检
     * @param  self  传感器实例 (不可为 NULL)
     * @retval sensor_status_t  SENSOR_OK 表示自检通过
     */
    sensor_status_t (*pf_self_test)(sensor_t *self);

} sensor_ops_t;

/* ==================== 传感器基类 ==================== */
struct sensor_s {
    const sensor_ops_t      *ops;            /* 虚函数表指针 */
    sensor_type_t            type;           /* 传感器类型 */
    sensor_comm_type_t       comm_type;      /* 通信接口类型 */
    sensor_filter_config_t   filter_cfg;     /* 滤波配置 */
    sensor_data_t            last_data;      /* 最近一次采集数据缓存 */
    bool                     is_inited;      /* 初始化状态 */
    void                    *p_private;      /* 指向具体传感器私有数据 */
};

#endif /* SENSOR_INTERFACE_H */
```

### 3.4 传感器工厂 (`sensor_manager.h/c`)

```c
/* ==================== sensor_manager.h ==================== */
#ifndef SENSOR_MANAGER_H
#define SENSOR_MANAGER_H

#include "sensor_interface.h"

/* 注册表条目 */
typedef struct {
    sensor_type_t   type;                     /* 传感器类型 ID */
    sensor_t*     (*pf_get_instance)(void);   /* 获取单例实例 */
} sensor_registry_entry_t;

/**
 * @brief  初始化传感器管理器
 * @retval sensor_status_t
 */
sensor_status_t sensor_manager_init(void);

/**
 * @brief  根据类型创建传感器实例 (工厂方法)
 * @param  type  传感器类型
 * @retval sensor_t* 传感器实例指针, 未找到返回 NULL
 */
sensor_t* sensor_factory_create(sensor_type_t type);

/**
 * @brief  自动探测传感器类型
 * @note   通过 GPIO ID 引脚或 I2C 扫描探测
 * @retval sensor_type_t 探测到的类型, 未知返回 SENSOR_TYPE_UNKNOWN
 */
sensor_type_t sensor_auto_detect(void);

/**
 * @brief  获取当前激活的传感器实例
 * @retval sensor_t* 当前传感器, 未初始化返回 NULL
 */
sensor_t* sensor_manager_get_current(void);

#endif /* SENSOR_MANAGER_H */
```

```c
/* ==================== sensor_manager.c ==================== */
#include "sensor_manager.h"
/* 包含所有已注册的传感器头文件 */
#include "sensor_sht30.h"
#include "sensor_bmp280.h"
#include "sensor_adc_generic.h"
// ... 按需添加

/* 传感器注册表（静态表） */
static const sensor_registry_entry_t g_sensor_registry[] = {
    { SENSOR_TYPE_SHT30,        sensor_sht30_get_instance },
    { SENSOR_TYPE_BMP280_I2C,   sensor_bmp280_get_instance },
    { SENSOR_TYPE_ADC_VOLTAGE,  sensor_adc_generic_get_instance },
    /* 新传感器在此添加一行即可 */
};

#define SENSOR_REGISTRY_SIZE  \
    (sizeof(g_sensor_registry) / sizeof(g_sensor_registry[0]))

static sensor_t *g_current_sensor = NULL;

sensor_t* sensor_factory_create(sensor_type_t type)
{
    for (uint32_t i = 0; i < SENSOR_REGISTRY_SIZE; i++) {
        if (g_sensor_registry[i].type == type) {
            g_current_sensor = g_sensor_registry[i].pf_get_instance();
            return g_current_sensor;
        }
    }
    return NULL;   /* 未找到匹配的传感器 */
}

sensor_t* sensor_manager_get_current(void)
{
    return g_current_sensor;
}
```

### 3.5 传感器实现示例 — SHT30 (I2C 温湿度)

```c
/* ==================== sensor_sht30.h ==================== */
#ifndef SENSOR_SHT30_H
#define SENSOR_SHT30_H

#include "sensor_interface.h"

sensor_t* sensor_sht30_get_instance(void);

#endif /* SENSOR_SHT30_H */
```

```c
/* ==================== sensor_sht30.c ==================== */
#include "sensor_sht30.h"
#include "hal_i2c.h"

#define SHT30_I2C_ADDR       0x44
#define SHT30_CMD_MEASURE    0x2C06    /* 高精度单次采样 */
#define SHT30_CMD_SOFT_RESET 0x30A2

/* 私有数据 */
typedef struct {
    hal_i2c_inst_t *p_i2c;       /* I2C 实例 */
    float           temperature; /* 温度 ℃ */
    float           humidity;    /* 湿度 %RH */
} sht30_private_t;

/* 前向声明 ops 方法 */
static sensor_status_t sht30_init(sensor_t *self);
static sensor_status_t sht30_read_data(sensor_t *self, sensor_data_t *data);
static sensor_status_t sht30_get_info(sensor_t *self, sensor_info_t *info);
static sensor_status_t sht30_sleep(sensor_t *self);
static sensor_status_t sht30_wakeup(sensor_t *self);
static sensor_status_t sht30_self_test(sensor_t *self);

/* 虚函数表 (静态常量) */
static const sensor_ops_t g_sht30_ops = {
    .pf_init      = sht30_init,
    .pf_read_data = sht30_read_data,
    .pf_get_info  = sht30_get_info,
    .pf_sleep     = sht30_sleep,
    .pf_wakeup    = sht30_wakeup,
    .pf_self_test = sht30_self_test,
};

/* 静态实例 (单例模式) */
static sht30_private_t g_sht30_private;
static sensor_t g_sht30_sensor = {
    .ops       = &g_sht30_ops,
    .type      = SENSOR_TYPE_SHT30,
    .comm_type = SENSOR_COMM_I2C,
    .is_inited = false,
    .p_private = &g_sht30_private,
};

sensor_t* sensor_sht30_get_instance(void)
{
    return &g_sht30_sensor;
}

/* ========== ops 方法实现 ========== */

static sensor_status_t sht30_init(sensor_t *self)
{
    sht30_private_t *priv = (sht30_private_t *)self->p_private;

    /* 获取 I2C 实例（从全局配置或 board_config） */
    extern hal_i2c_inst_t *g_hal_i2c0;
    priv->p_i2c = g_hal_i2c0;

    /* 软复位 SHT30 */
    uint8_t cmd[2] = { 0x30, 0xA2 };
    hal_status_t ret = hal_i2c_write(priv->p_i2c, SHT30_I2C_ADDR,
                                      cmd, 2, 100);
    if (ret != HAL_OK) {
        return SENSOR_ERR_COMM;
    }

    hal_delay_ms(2);   /* SHT30 复位时间约 1.5ms */

    self->is_inited = true;
    return SENSOR_OK;
}

static sensor_status_t sht30_read_data(sensor_t *self, sensor_data_t *data)
{
    sht30_private_t *priv = (sht30_private_t *)self->p_private;
    uint8_t cmd[2] = { 0x2C, 0x06 };   /* 高精度模式 */
    uint8_t raw[6];

    /* 发送测量命令 */
    hal_status_t ret = hal_i2c_write(priv->p_i2c, SHT30_I2C_ADDR,
                                      cmd, 2, 100);
    if (ret != HAL_OK) return SENSOR_ERR_COMM;

    hal_delay_ms(16);   /* 高精度模式等待约 15ms */

    /* 读取 6 字节: 温度(2B) + CRC + 湿度(2B) + CRC */
    ret = hal_i2c_read(priv->p_i2c, SHT30_I2C_ADDR,
                        raw, 6, 100);
    if (ret != HAL_OK) return SENSOR_ERR_COMM;

    /* 解析温度和湿度 */
    uint16_t raw_temp = (raw[0] << 8) | raw[1];
    uint16_t raw_humi = (raw[3] << 8) | raw[4];

    priv->temperature = -45.0f + 175.0f * ((float)raw_temp / 65535.0f);
    priv->humidity    = 100.0f * ((float)raw_humi / 65535.0f);

    /* 填充通用数据结构 */
    data->values[0]  = priv->temperature;
    data->values[1]  = priv->humidity;
    data->num_values = 2;
    data->valid      = true;
    data->error_code = 0;

    /* 应用滤波（如配置了） */
    /* ... 在此处可添加一阶低通或移动平均滤波 ... */

    return SENSOR_OK;
}

static sensor_status_t sht30_get_info(sensor_t *self, sensor_info_t *info)
{
    static const char *names[] = { "Temperature", "Humidity" };
    static const char *units[] = { "°C", "%RH" };

    info->type          = SENSOR_TYPE_SHT30;
    info->comm_type     = SENSOR_COMM_I2C;
    info->name          = "SHT30";
    info->data_channels = 2;
    info->channel_names = names;
    info->channel_units = units;

    return SENSOR_OK;
}

static sensor_status_t sht30_sleep(sensor_t *self)
{
    /* SHT30 单次测量模式，不需要显式 sleep */
    return SENSOR_OK;
}

static sensor_status_t sht30_wakeup(sensor_t *self)
{
    return SENSOR_OK;
}

static sensor_status_t sht30_self_test(sensor_t *self)
{
    sht30_private_t *priv = (sht30_private_t *)self->p_private;
    /* 读取状态寄存器验证通信 */
    uint8_t cmd[2] = { 0xF3, 0x2D };
    uint8_t status[3];

    hal_status_t ret = hal_i2c_write(priv->p_i2c, SHT30_I2C_ADDR,
                                      cmd, 2, 100);
    if (ret != HAL_OK) return SENSOR_ERR_COMM;

    hal_delay_ms(1);

    ret = hal_i2c_read(priv->p_i2c, SHT30_I2C_ADDR,
                        status, 3, 100);
    if (ret != HAL_OK) return SENSOR_ERR_COMM;

    return SENSOR_OK;
}
```

### 3.6 添加新传感器的步骤

1. 在 `Sensor/Inc/` 创建 `sensor_xxx.h`，声明 `sensor_xxx_get_instance()`
2. 在 `Sensor/Src/` 创建 `sensor_xxx.c`：
   - 定义私有数据结构体
   - 实现 6 个 ops 方法
   - 定义静态 `sensor_ops_t` 虚函数表
   - 定义静态 `sensor_t` 单例
3. 在 `sensor_types.h` 的枚举中添加新类型 ID
4. 在 `sensor_manager.c` 的 `g_sensor_registry[]` 中添加一行注册

**无需修改其他任何文件** — Task 层、Application 层的代码完全不受影响。

### 3.7 传感器滤波算法

在 `Sensor/` 层内实现通用滤波模块，供各传感器调用：

```c
/* sensor_filter.h */
typedef struct {
    float    alpha;            /* 一阶低通系数 */
    float    prev_output;      /* 上一次输出值 */
    bool     initialized;      /* 是否已初始化 */
} sensor_lpf_t;

/**
 * @brief  一阶低通滤波
 * @param  lpf    滤波器实例 (不可为 NULL)
 * @param  input  当前输入值
 * @retval 滤波后的输出值
 *
 * 公式: y[n] = alpha * x[n] + (1-alpha) * y[n-1]
 * alpha 越小越平滑, 越大响应越快
 */
float sensor_lpf_update(sensor_lpf_t *lpf, float input);

/* 移动平均滤波 */
typedef struct {
    float    buffer[16];       /* 环形缓冲区 */
    uint8_t  window_size;      /* 窗口大小 (≤16) */
    uint8_t  index;            /* 当前写入位置 */
    uint8_t  count;            /* 已填充数量 */
    float    sum;              /* 当前总和 */
} sensor_ma_t;

float sensor_ma_update(sensor_ma_t *ma, float input);
```

## 4. 面向对象设计总结

### 4.1 设计模式使用

| 模式 | 应用位置 | 说明 |
|------|---------|------|
| **工厂模式** | `sensor_manager.c` | 注册表 + 工厂方法根据类型 ID 创建实例 |
| **单例模式** | 各 `sensor_xxx.c` | 每种传感器仅一个静态实例 |
| **策略模式** | `sensor_ops_t` 虚函数表 | 运行时切换传感器实现 |
| **模板方法** | Task 层统一调用 | `sensor->ops->pf_xxx()` 不关心具体类型 |

### 4.2 Task 层调用传感器的方式

```c
/* task_sensor.c 中的使用方式 — 完全多态 */
void task_sensor_entry(void *parameter)
{
    sensor_t *sensor = sensor_manager_get_current();
    sensor_data_t data;

    if (sensor == NULL || sensor->ops->pf_init(sensor) != SENSOR_OK) {
        /* 传感器初始化失败处理 */
        return;
    }

    while (1) {
        /* 多态调用 — 不关心具体是 SHT30 还是 BMP280 */
        if (sensor->ops->pf_read_data(sensor, &data) == SENSOR_OK) {
            /* 数据有效，通知 LoRa 任务发送 */
        }

        /* 传感器进入低功耗 */
        sensor->ops->pf_sleep(sensor);

        /* 等待下一个采集周期 */
        rt_thread_mdelay(g_sys_config.sample_period_ms);

        /* 唤醒传感器 */
        sensor->ops->pf_wakeup(sensor);
    }
}
```
