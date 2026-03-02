/**
  ******************************************************************************
  * @file    hal_i2c.h
  * @brief   I2C 硬件抽象层接口
  * @note    纯头文件接口，实现由 Platform 层提供
  ******************************************************************************
  */
#ifndef HAL_I2C_H
#define HAL_I2C_H

#ifdef __cplusplus
extern "C" {
#endif

/* Includes ------------------------------------------------------------------*/
#include "hal_types.h"

/* Exported types ------------------------------------------------------------*/

/** @brief I2C 地址模式 */
typedef enum {
    HAL_I2C_ADDR_7BIT  = 0,    /**< 7 位寻址  */
    HAL_I2C_ADDR_10BIT          /**< 10 位寻址 */
} hal_i2c_addr_mode_t;

/** @brief I2C 配置 */
typedef struct {
    uint32_t              speed_hz;     /**< 时钟频率 (Hz), 如 100000 / 400000 */
    hal_i2c_addr_mode_t   addr_mode;    /**< 地址模式                          */
} hal_i2c_config_t;

/** @brief I2C 不透明实例句柄 */
typedef struct hal_i2c_inst hal_i2c_inst_t;

/* Exported functions --------------------------------------------------------*/

/**
 * @brief  初始化 I2C 外设
 * @param  inst  I2C 实例 (不可为 NULL)
 * @param  cfg   I2C 配置 (不可为 NULL)
 * @return hal_status_t
 */
hal_status_t hal_i2c_init(hal_i2c_inst_t *inst, const hal_i2c_config_t *cfg);

/**
 * @brief  反初始化 I2C 外设
 * @param  inst  I2C 实例 (不可为 NULL)
 * @return hal_status_t
 */
hal_status_t hal_i2c_deinit(hal_i2c_inst_t *inst);

/**
 * @brief  I2C 主机写
 * @param  inst      I2C 实例 (不可为 NULL)
 * @param  dev_addr  从机地址 (7 位，不含 R/W 位)
 * @param  p_data    发送缓冲区 (不可为 NULL)
 * @param  len       数据长度 (字节)
 * @param  timeout   超时 (ms), 0 = 无限等待
 * @return hal_status_t
 */
hal_status_t hal_i2c_write(hal_i2c_inst_t *inst,
                            uint16_t dev_addr,
                            const uint8_t *p_data,
                            uint16_t len,
                            uint32_t timeout);

/**
 * @brief  I2C 主机读
 * @param  inst      I2C 实例 (不可为 NULL)
 * @param  dev_addr  从机地址 (7 位，不含 R/W 位)
 * @param  p_data    接收缓冲区 (不可为 NULL)
 * @param  len       数据长度 (字节)
 * @param  timeout   超时 (ms), 0 = 无限等待
 * @return hal_status_t
 */
hal_status_t hal_i2c_read(hal_i2c_inst_t *inst,
                           uint16_t dev_addr,
                           uint8_t *p_data,
                           uint16_t len,
                           uint32_t timeout);

/**
 * @brief  I2C 寄存器写 (先写寄存器地址再写数据)
 * @param  inst      I2C 实例 (不可为 NULL)
 * @param  dev_addr  从机地址 (7 位)
 * @param  reg_addr  寄存器地址
 * @param  p_data    发送缓冲区 (不可为 NULL)
 * @param  len       数据长度 (字节)
 * @param  timeout   超时 (ms), 0 = 无限等待
 * @return hal_status_t
 */
hal_status_t hal_i2c_mem_write(hal_i2c_inst_t *inst,
                                uint16_t dev_addr,
                                uint8_t reg_addr,
                                const uint8_t *p_data,
                                uint16_t len,
                                uint32_t timeout);

/**
 * @brief  I2C 寄存器读 (先写寄存器地址再读数据)
 * @param  inst      I2C 实例 (不可为 NULL)
 * @param  dev_addr  从机地址 (7 位)
 * @param  reg_addr  寄存器地址
 * @param  p_data    接收缓冲区 (不可为 NULL)
 * @param  len       数据长度 (字节)
 * @param  timeout   超时 (ms), 0 = 无限等待
 * @return hal_status_t
 */
hal_status_t hal_i2c_mem_read(hal_i2c_inst_t *inst,
                               uint16_t dev_addr,
                               uint8_t reg_addr,
                               uint8_t *p_data,
                               uint16_t len,
                               uint32_t timeout);

#ifdef __cplusplus
}
#endif

#endif /* HAL_I2C_H */
