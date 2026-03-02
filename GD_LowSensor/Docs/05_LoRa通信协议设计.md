# LoRa 通信协议设计

## 1. 概述

终端节点通过 LoRa 无线与网关通信，传输传感器数据（上行）和配置命令（下行）。本文档定义帧格式、数据编码规则和通信流程。

> **实际硬件**: LoRa 射频芯片采用 **PAN3029** (磐启微电子), 非 SX127x。
> 移植层文件: `BSP/Inc/pan3029_port.h`, `BSP/Src/pan3029_port.c`
> BSP 封装: `BSP/Inc/bsp_lora.h`, `BSP/Src/bsp_lora.c`
> SPI 接口: SPI0, PA4(NSS)/PA5(SCK)/PA6(MISO)/PA7(MOSI), AF0, Mode0, 4MHz
> 控制引脚: PA8(NRST), PB1(IRQ/DIO0)

### 1.1 通信参数

| 参数 | 典型值 | 说明 |
|------|--------|------|
| 频段 | 433 MHz / 470-510 MHz | 国内 ISM 频段 |
| 带宽 | 125 kHz | 兼顾距离与速率 |
| 扩频因子 | SF9 ~ SF12 | SF 越大距离越远，功耗越高 |
| 编码率 | 4/5 | 前向纠错 |
| 发射功率 | 14~20 dBm | 可配置 |
| 最大负载 | 222 字节 (SF7) / 51 字节 (SF12) | 受 SF 和 BW 限制 |

### 1.2 通信模型

```
终端节点                              网关
   │                                   │
   │──────── 上行数据帧 ──────────────▶│
   │         (传感器数据 + 系统状态)     │
   │                                   │
   │         开启 RX 窗口 (可选)         │
   │◄──────── 下行命令帧 ──────────────│
   │         (配置/查询/控制)            │
   │                                   │
   │         进入低功耗睡眠              │
   │         ...                       │
   │         RTC 唤醒                   │
   │──────── 上行数据帧 ──────────────▶│
   │         ...                       │
```

## 2. 帧格式

### 2.1 通用帧结构

```
┌──────┬──────┬──────┬──────┬──────────────┬──────┐
│ HEAD │ ADDR │ TYPE │ LEN  │   PAYLOAD    │ CRC  │
│ 2B   │ 2B   │ 1B   │ 1B   │  N Bytes     │ 2B   │
└──────┴──────┴──────┴──────┴──────────────┴──────┘
```

| 字段 | 长度 | 说明 |
|------|------|------|
| HEAD | 2 字节 | 帧头标识 `0xAA55` |
| ADDR | 2 字节 | 节点地址 (系统地址，唯一标识终端) |
| TYPE | 1 字节 | 帧类型（见 2.2） |
| LEN | 1 字节 | PAYLOAD 长度 (0~200) |
| PAYLOAD | N 字节 | 数据载荷（根据帧类型不同） |
| CRC | 2 字节 | CRC16-CCITT (HEAD~PAYLOAD 全部参与校验) |

### 2.2 帧类型定义

| 帧类型 | 值 | 方向 | 说明 |
|--------|-----|------|------|
| `FRAME_TYPE_DATA_UPLOAD` | 0x01 | 上行 | 传感器数据 + 系统状态上报 |
| `FRAME_TYPE_HEARTBEAT` | 0x02 | 上行 | 心跳包（仅系统状态，无传感器数据） |
| `FRAME_TYPE_ALARM` | 0x03 | 上行 | 报警数据（阈值触发） |
| `FRAME_TYPE_ACK` | 0x10 | 双向 | 应答帧 |
| `FRAME_TYPE_CONFIG_WRITE` | 0x20 | 下行 | 写配置参数 |
| `FRAME_TYPE_CONFIG_READ` | 0x21 | 下行 | 读配置参数 |
| `FRAME_TYPE_CONFIG_RESP` | 0x22 | 上行 | 配置读取响应 |
| `FRAME_TYPE_CMD` | 0x30 | 下行 | 控制命令（复位/重新采集等） |
| `FRAME_TYPE_TIME_SYNC` | 0x40 | 下行 | RTC 时间同步 |

## 3. 上行帧格式

### 3.1 数据上报帧 (`FRAME_TYPE_DATA_UPLOAD`)

PAYLOAD 结构：

```
┌──────────────────────────── 系统信息区 ──────────────────────────┐
│ Offset │ 字段              │ 长度 │ 类型     │ 说明              │
│ 0      │ hw_version        │ 2B   │ uint16_t │ 硬件版本 (主.次)   │
│ 2      │ sw_version        │ 2B   │ uint16_t │ 软件版本 (主.次)   │
│ 4      │ timestamp         │ 4B   │ uint32_t │ RTC 时间戳 (秒)    │
│ 8      │ battery_mv        │ 2B   │ uint16_t │ 电池电压 (mV)      │
│ 10     │ battery_pct       │ 1B   │ uint8_t  │ 电量百分比 (0~100) │
│ 11     │ sensor_type       │ 1B   │ uint8_t  │ 当前传感器类型     │
│ 12     │ restart_count     │ 2B   │ uint16_t │ 累计重启次数       │
│ 14     │ sys_status        │ 1B   │ uint8_t  │ 系统状态位域       │
│ 15     │ rssi_last         │ 1B   │ int8_t   │ 上次接收RSSI(dBm)  │
│ 16     │ snr_last          │ 1B   │ int8_t   │ 上次接收SNR(dB)    │
│ 17     │ mcu_temp          │ 1B   │ int8_t   │ MCU内部温度(℃)    │
│ 18     │ uptime_h          │ 2B   │ uint16_t │ 累计运行时间(小时)  │
│ 20     │ display_status    │ 1B   │ uint8_t  │ 显示模块状态       │
│ 21     │ error_code        │ 1B   │ uint8_t  │ 最后一次错误码     │
├──────────────────────────── 传感器配置区 ────────────────────────┤
│ 22     │ filter_type       │ 1B   │ uint8_t  │ 滤波类型           │
│ 23     │ filter_coeff      │ 2B   │ uint16_t │ 滤波系数 (×1000)   │
│ 25     │ sample_period     │ 2B   │ uint16_t │ 采样周期 (秒)      │
├──────────────────────────── 传感器数据区 ────────────────────────┤
│ 27     │ data_channels     │ 1B   │ uint8_t  │ 数据通道数 (1~8)   │
│ 28     │ sensor_data[0]    │ 4B   │ float    │ 通道0 数据         │
│ 32     │ sensor_data[1]    │ 4B   │ float    │ 通道1 数据         │
│ ...    │ ...               │      │          │ 最多 8 通道        │
└─────────────────────────────────────────────────────────────────┘
```

**总大小**：固定头 28 字节 + 传感器数据 (通道数 × 4) 字节  
**典型大小**：28 + 8 = 36 字节（2 通道传感器），远小于 LoRa 负载上限

### 3.2 sys_status 位域定义

```c
typedef union {
    uint8_t all;
    struct {
        uint8_t state         : 2;   /* Bits 0-1: 系统状态 (NORMAL/ERROR/FATAL) */
        uint8_t sensor_ok     : 1;   /* Bit 2:    传感器状态 (1=正常) */
        uint8_t lora_ok       : 1;   /* Bit 3:    LoRa 通信状态 (1=正常) */
        uint8_t battery_low   : 1;   /* Bit 4:    低电量标志 */
        uint8_t flash_ok      : 1;   /* Bit 5:    Flash 状态 (1=正常) */
        uint8_t config_changed: 1;   /* Bit 6:    配置已修改标志 */
        uint8_t display_on    : 1;   /* Bit 7:    显示模块开启 */
    } bits;
} sys_status_t;
```

### 3.3 心跳帧 (`FRAME_TYPE_HEARTBEAT`)

PAYLOAD 结构：仅包含系统信息区（16 字节），不含传感器数据。用于低功耗场景下减少数据量。

### 3.4 报警帧 (`FRAME_TYPE_ALARM`)

PAYLOAD 结构：与数据上报帧相同，但额外附加：

| Offset | 字段 | 长度 | 说明 |
|--------|------|------|------|
| N | alarm_type | 1B | 报警类型 |
| N+1 | alarm_value | 4B | 触发报警的值 |
| N+5 | threshold | 4B | 阈值 |

## 4. 下行帧格式

### 4.1 配置写入帧 (`FRAME_TYPE_CONFIG_WRITE`)

```
┌──────┬──────┬──────────────┐
│ CMD  │ LEN  │   DATA       │
│ 1B   │ 1B   │  N Bytes     │
└──────┴──────┴──────────────┘
```

| CMD | 值 | DATA 内容 | 说明 |
|-----|-----|----------|------|
| SET_SAMPLE_PERIOD | 0x01 | uint16_t (秒) | 设置采样周期 |
| SET_FILTER_TYPE | 0x02 | uint8_t | 设置滤波类型 |
| SET_FILTER_COEFF | 0x03 | uint16_t (×1000) | 设置滤波系数 |
| SET_TX_POWER | 0x04 | int8_t (dBm) | 设置发射功率 |
| SET_NODE_ADDR | 0x05 | uint16_t | 设置节点地址 |
| SET_FREQUENCY | 0x06 | uint32_t (Hz) | 设置工作频率 |
| SET_SF | 0x07 | uint8_t (7~12) | 设置扩频因子 |
| SET_ALARM_THRESHOLD | 0x10 | 通道号(1B) + 上限(4B) + 下限(4B) | 报警阈值 |
| FACTORY_RESET | 0xFE | 无 | 恢复出厂设置 |
| REBOOT | 0xFF | 无 | 远程重启 |

### 4.2 配置读取帧 (`FRAME_TYPE_CONFIG_READ`)

```
┌──────┐
│ CMD  │    仅一个字节，指定要读取的配置项
│ 1B   │
└──────┘
```

终端收到后，组装 `FRAME_TYPE_CONFIG_RESP` 帧上行回复。

### 4.3 时间同步帧 (`FRAME_TYPE_TIME_SYNC`)

```
┌──────────────┐
│  UTC_TIME    │
│  4B uint32_t │    Unix 时间戳 (秒)
└──────────────┘
```

终端收到后更新 RTC 时间。

## 5. 协议实现

### 5.1 数据结构定义 (`lora_protocol.h`)

```c
#ifndef LORA_PROTOCOL_H
#define LORA_PROTOCOL_H

#include <stdint.h>
#include <stdbool.h>

/* 帧头标识 */
#define LORA_FRAME_HEAD         0xAA55

/* 最大负载长度 */
#define LORA_MAX_PAYLOAD_LEN    200

/* 帧类型 */
typedef enum {
    FRAME_TYPE_DATA_UPLOAD   = 0x01,
    FRAME_TYPE_HEARTBEAT     = 0x02,
    FRAME_TYPE_ALARM         = 0x03,
    FRAME_TYPE_ACK           = 0x10,
    FRAME_TYPE_CONFIG_WRITE  = 0x20,
    FRAME_TYPE_CONFIG_READ   = 0x21,
    FRAME_TYPE_CONFIG_RESP   = 0x22,
    FRAME_TYPE_CMD           = 0x30,
    FRAME_TYPE_TIME_SYNC     = 0x40,
} lora_frame_type_t;

/* 帧结构 */
typedef struct {
    uint16_t            head;       /* 帧头: 0xAA55 */
    uint16_t            addr;       /* 节点地址 */
    lora_frame_type_t   type;       /* 帧类型 */
    uint8_t             len;        /* 负载长度 */
    uint8_t             payload[LORA_MAX_PAYLOAD_LEN]; /* 负载 */
    uint16_t            crc;        /* CRC16 */
} lora_frame_t;

/* 帧解析状态 */
typedef enum {
    LORA_PARSE_OK       = 0,
    LORA_PARSE_ERR_HEAD = -1,
    LORA_PARSE_ERR_CRC  = -2,
    LORA_PARSE_ERR_LEN  = -3,
    LORA_PARSE_ERR_ADDR = -4,
} lora_parse_status_t;

/* ==================== 接口函数 ==================== */

/**
 * @brief  打包上行数据帧
 * @param  frame  帧结构体 (不可为 NULL, 输出)
 * @param  addr   节点地址
 * @param  sys    系统信息数据 (不可为 NULL)
 * @param  sensor 传感器数据 (不可为 NULL)
 * @retval 打包后的总字节数 (含帧头到 CRC), <=0 表示错误
 */
int lora_protocol_pack_data_upload(lora_frame_t *frame,
                                    uint16_t addr,
                                    const void *sys,
                                    const void *sensor);

/**
 * @brief  打包心跳帧
 */
int lora_protocol_pack_heartbeat(lora_frame_t *frame,
                                  uint16_t addr,
                                  const void *sys);

/**
 * @brief  将帧结构体序列化为字节流 (用于 LoRa 发送)
 * @param  frame  帧结构体 (不可为 NULL)
 * @param  buf    输出缓冲区 (不可为 NULL)
 * @param  buf_len 缓冲区容量
 * @retval 序列化后的总字节数, <=0 表示错误
 */
int lora_protocol_serialize(const lora_frame_t *frame,
                             uint8_t *buf,
                             uint16_t buf_len);

/**
 * @brief  从字节流解析帧（用于 LoRa 接收）
 * @param  buf    接收到的原始数据 (不可为 NULL)
 * @param  len    数据长度
 * @param  frame  解析结果 (不可为 NULL, 输出)
 * @retval lora_parse_status_t
 */
lora_parse_status_t lora_protocol_parse(const uint8_t *buf,
                                         uint16_t len,
                                         lora_frame_t *frame);

/**
 * @brief  处理下行命令帧
 * @param  frame  解析后的帧 (不可为 NULL)
 * @retval 0=成功处理, <0=错误
 */
int lora_protocol_handle_downlink(const lora_frame_t *frame);

/**
 * @brief  CRC16-CCITT 计算
 * @param  data  数据 (不可为 NULL)
 * @param  len   数据长度
 * @retval CRC16 值
 */
uint16_t lora_crc16(const uint8_t *data, uint16_t len);

#endif /* LORA_PROTOCOL_H */
```

## 6. 通信流程

### 6.1 正常上报流程

```
终端                                        网关
  │                                          │
  │ 1. 唤醒 + 采集传感器数据                   │
  │ 2. 组装 DATA_UPLOAD 帧                    │
  │ 3. bsp_lora_send() ──── LoRa TX ────────▶│
  │                                          │ 4. 解析数据帧
  │ 5. 开启 RX 窗口 (200ms)                   │    存入数据库
  │◄──── LoRa RX ────── ACK 帧 ──────────────│ 6. (可选) 发送 ACK
  │                                          │
  │ 7. 关闭 RX 窗口                            │
  │ 8. LoRa Sleep + MCU Stop                  │
  │                                          │
  │ ... (等待下一个采集周期) ...                │
```

### 6.2 配置下发流程

```
终端                                        网关
  │ (正常上报后的 RX 窗口内)                    │
  │                                          │ 1. 用户修改配置
  │◄──── CONFIG_WRITE 帧 ────────────────────│ 2. 在 ACK 窗口内下发
  │                                          │
  │ 3. 解析配置命令                             │
  │ 4. 更新 sys_config                         │
  │ 5. 写入 Flash 持久化                        │
  │ 6. 组装 ACK 帧                              │
  │ ──── ACK 帧 ────────────────────────────▶│
  │                                          │ 7. 确认配置成功
```

### 6.3 重传机制

```c
#define LORA_MAX_RETRY      3       /* 最大重试次数 */
#define LORA_ACK_TIMEOUT_MS 500     /* ACK 等待超时 */
#define LORA_RETRY_BASE_MS  1000    /* 重试基础间隔 */

/*
 * 重传策略 (指数退避):
 *   第 1 次: 立即发送
 *   第 2 次: 等待 1s 后重发
 *   第 3 次: 等待 2s 后重发
 *   第 4 次: 等待 4s 后重发
 *   超过 MAX_RETRY: 放弃本次，记录错误，下次周期重试
 */
```

## 7. 安全考虑

### 7.1 数据校验

- 每帧附带 CRC16-CCITT 校验
- 接收端验证帧头 + CRC 后才处理
- 配置写入操作需二次确认（可选）

### 7.2 地址过滤

- 终端仅处理与自身地址匹配或广播地址 (0xFFFF) 的帧
- 网关维护终端注册表

### 7.3 防重放（可选）

- 上行帧中的时间戳单调递增
- 网关检测时间戳异常时丢弃帧

## 8. 功耗优化

| 策略 | 说明 |
|------|------|
| 最小负载 | 上行帧紧凑编码（float 替代 string） |
| 自适应 SF | 根据 RSSI/SNR 动态调整扩频因子 |
| RX 窗口限时 | 上行后仅开启短 RX 窗口（200ms），减少接收模式电流消耗 |
| 心跳并周期 | 心跳帧轻量化，减少低电量时的发送频率 |
| LoRa Sleep | 不通信时 LoRa 模块进入 Sleep 模式（<1μA） |
