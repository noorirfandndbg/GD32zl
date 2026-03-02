/**
  ******************************************************************************
  * @file    sensor_manager.h
  * @brief   传感器管理框架 — 虚函数表 + 工厂模式
  * @note    支持 I2C/SPI/ADC/UART 接口的各类传感器, 运行时自动/手动探测
  ******************************************************************************
  */
#ifndef SENSOR_MANAGER_H
#define SENSOR_MANAGER_H

#ifdef __cplusplus
extern "C" {
#endif

/* Includes ------------------------------------------------------------------*/
#include <stdint.h>
#include <stdbool.h>
#include "hal_types.h"

/* Exported define -----------------------------------------------------------*/

/** @brief 传感器数据最大通道数 */
#define SENSOR_MAX_CHANNELS     (8U)

/* Exported types ------------------------------------------------------------*/

/** @brief 传感器类型枚举 */
typedef enum {
    SENSOR_TYPE_NONE      = 0x00,   /**< 无传感器           */
    SENSOR_TYPE_AUTO      = 0xFF,   /**< 自动探测           */
    /* 以下类型待 M2 填充 */
    SENSOR_TYPE_TEMP_HUM  = 0x01,   /**< 温湿度 (SHT30 等) */
    SENSOR_TYPE_PRESSURE  = 0x02,   /**< 气压 (BMP280 等)   */
    SENSOR_TYPE_ACCEL     = 0x03,   /**< 加速度计           */
    SENSOR_TYPE_ADC_RAW   = 0x10,   /**< 通用 ADC 传感器    */
    SENSOR_TYPE_MAX
} sensor_type_t;

/** @brief 传感器数据状态 */
typedef enum {
    SENSOR_OK        =  0,
    SENSOR_ERR_INIT  = -1,
    SENSOR_ERR_READ  = -2,
    SENSOR_ERR_TIMEOUT = -3,
    SENSOR_ERR_NODEV = -4,
} sensor_status_t;

/** @brief 传感器数据 */
typedef struct {
    uint32_t     timestamp;                     /**< 采集时间戳          */
    float        values[SENSOR_MAX_CHANNELS];   /**< 各通道数据          */
    uint8_t      channel_count;                 /**< 有效通道数          */
    uint8_t      error_code;                    /**< 错误码 (0=正常)     */
    bool         valid;                         /**< 数据是否有效        */
} sensor_data_t;

/* 前置声明 */
typedef struct sensor_s sensor_t;

/** @brief 传感器操作虚函数表 */
typedef struct {
    /** 初始化传感器硬件 */
    sensor_status_t (*pf_init)(sensor_t *self);

    /** 读取传感器数据 */
    sensor_status_t (*pf_read_data)(sensor_t *self, sensor_data_t *p_data);

    /** 进入低功耗/睡眠 */
    sensor_status_t (*pf_sleep)(sensor_t *self);

    /** 从睡眠唤醒 */
    sensor_status_t (*pf_wakeup)(sensor_t *self);

    /** 自检 (可选, NULL=不支持) */
    sensor_status_t (*pf_self_test)(sensor_t *self);
} sensor_ops_t;

/** @brief 传感器实例 */
struct sensor_s {
    sensor_type_t    type;          /**< 传感器类型          */
    const sensor_ops_t *ops;        /**< 操作虚函数表        */
    bool             is_inited;     /**< 是否已初始化        */
    sensor_data_t    last_data;     /**< 最近一次数据缓存    */
    void            *p_priv;        /**< 驱动私有数据        */
};

/* Exported functions --------------------------------------------------------*/

/**
 * @brief  传感器管理器初始化 (探测并创建传感器实例)
 * @param  type  指定传感器类型, SENSOR_TYPE_AUTO=自动探测
 * @return hal_status_t
 */
hal_status_t sensor_manager_init(sensor_type_t type);

/**
 * @brief  获取当前传感器实例
 * @return 传感器实例指针, NULL=无传感器
 */
sensor_t *sensor_manager_get_current(void);

/**
 * @brief  注册一个传感器驱动
 * @param  type  传感器类型
 * @param  ops   操作函数表
 * @return hal_status_t
 */
hal_status_t sensor_manager_register(sensor_type_t type,
                                      const sensor_ops_t *ops);

#ifdef __cplusplus
}
#endif

#endif /* SENSOR_MANAGER_H */
