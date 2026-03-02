/**
  ******************************************************************************
  * @file    sys_config.h
  * @brief   系统配置参数定义（持久化到 Flash）
  * @note    结构体 64 字节对齐, 包含 CRC32 校验
  ******************************************************************************
  */
#ifndef SYS_CONFIG_H
#define SYS_CONFIG_H

#ifdef __cplusplus
extern "C" {
#endif

/* Includes ------------------------------------------------------------------*/
#include <stdint.h>

/* Exported define -----------------------------------------------------------*/

/** @brief 魔数标识: "MZCF" */
#define SYS_CONFIG_MAGIC            (0x4D5A4346UL)

/** @brief 参数结构版本号 v1.0 */
#define SYS_CONFIG_VERSION          (0x0100U)

/* Exported types ------------------------------------------------------------*/

/**
 * @brief  系统配置参数 (总共 56 字节)
 * @note   所有字段使用固定宽度类型, 确保跨编译器一致
 */
typedef struct {
    /* --- 头部 (8字节) --- */
    uint32_t magic;                 /**< 魔数标识: SYS_CONFIG_MAGIC      */
    uint16_t version;               /**< 参数结构版本号                   */
    uint16_t size;                  /**< 结构体大小 (不含 CRC)            */

    /* --- 硬件标识 (8字节) --- */
    uint16_t hw_version;            /**< 硬件版本: 0x0101 = v1.1         */
    uint16_t sw_version;            /**< 软件版本: 0x0100 = v1.0         */
    uint16_t node_addr;             /**< 节点地址 (0x0001 ~ 0xFFFE)      */
    uint8_t  node_group;            /**< 节点分组号                       */
    uint8_t  reserved1;

    /* --- 传感器配置 (8字节) --- */
    uint8_t  sensor_type;           /**< 传感器类型 (sensor_type_e)       */
    uint8_t  sensor_interface;      /**< 传感器接口 (SPI/I2C/UART/ADC)   */
    uint16_t sample_period_s;       /**< 采样周期, 秒 (10~86400)         */
    uint8_t  filter_enable;         /**< 滤波使能                        */
    uint8_t  filter_coeff;          /**< 滤波系数 (0~100, 百分比)         */
    uint8_t  filter_window;         /**< 滤波滑窗长度 (1~16)             */
    uint8_t  reserved2;

    /* --- LoRa 通信配置 (8字节) --- */
    uint32_t lora_freq_hz;          /**< LoRa 频率 (Hz), 如 433000000    */
    uint8_t  lora_sf;               /**< 扩频因子 (7~12)                 */
    uint8_t  lora_bw;               /**< 带宽 (0:125K, 1:250K, 2:500K)  */
    int8_t   lora_tx_power;         /**< 发射功率 (dBm, 2~20)            */
    uint8_t  lora_cr;               /**< 编码率 (1:4/5 ~ 4:4/8)         */

    /* --- 低功耗配置 (8字节) --- */
    uint16_t heartbeat_period_s;    /**< 心跳周期, 秒 (60~3600)          */
    uint8_t  low_batt_threshold;    /**< 低电量告警阈值 (%, 5~30)        */
    uint8_t  ultra_low_threshold;   /**< 超低电量阈值 (%, 1~10)          */
    uint8_t  max_retry;             /**< 最大重发次数 (1~5)              */
    uint8_t  rx_window_ms;          /**< RX 窗口时长 (ms, 50~255)        */
    uint8_t  display_timeout_s;     /**< 显示超时 (s, 10~120, 默认30)    */
    uint8_t  reserved3;

    /* --- 传感器校准 (12字节) --- */
    float    calib_offset;          /**< 零点偏移校准                    */
    float    calib_gain;            /**< 增益校准系数 (默认 1.0)         */
    uint32_t calib_date;            /**< 校准日期 (UNIX timestamp)       */

    /* --- CRC (4字节) --- */
    uint32_t crc32;                 /**< CRC32 校验 (覆盖前面所有字段)    */

} sys_config_t;     /* 总计: 8+8+8+8+8+12+4 = 56 字节 */

/* Exported macro ------------------------------------------------------------*/

/** @brief 出厂默认参数 */
#define SYS_CONFIG_DEFAULT {                            \
    .magic              = SYS_CONFIG_MAGIC,             \
    .version            = SYS_CONFIG_VERSION,           \
    .size               = sizeof(sys_config_t) - 4U,    \
    .hw_version         = 0x0100,                       \
    .sw_version         = 0x0100,                       \
    .node_addr          = 0x0001,                       \
    .node_group         = 0x01,                         \
    .sensor_type        = 0xFF,   /* 自动探测 */         \
    .sensor_interface   = 0xFF,   /* 自动    */          \
    .sample_period_s    = 60,                           \
    .filter_enable      = 1,                            \
    .filter_coeff       = 80,                           \
    .filter_window      = 4,                            \
    .lora_freq_hz       = 433000000UL,                  \
    .lora_sf            = 10,                           \
    .lora_bw            = 0,      /* 125kHz */           \
    .lora_tx_power      = 14,                           \
    .lora_cr            = 1,      /* 4/5   */            \
    .heartbeat_period_s = 300,                          \
    .low_batt_threshold = 20,                           \
    .ultra_low_threshold= 5,                            \
    .max_retry          = 3,                            \
    .rx_window_ms       = 200,                          \
    .display_timeout_s  = 30,                           \
    .calib_offset       = 0.0f,                         \
    .calib_gain         = 1.0f,                         \
    .calib_date         = 0,                            \
    .crc32              = 0                             \
}

#ifdef __cplusplus
}
#endif

#endif /* SYS_CONFIG_H */
