/**
  ******************************************************************************
  * @file    hal_spi.h
  * @brief   SPI 硬件抽象层接口
  * @note    纯头文件接口，实现由 Platform 层提供
  ******************************************************************************
  */
#ifndef HAL_SPI_H
#define HAL_SPI_H

#ifdef __cplusplus
extern "C" {
#endif

/* Includes ------------------------------------------------------------------*/
#include "hal_types.h"

/* Exported types ------------------------------------------------------------*/

/** @brief SPI 模式 (CPOL | CPHA) */
typedef enum {
    HAL_SPI_MODE_0 = 0,    /**< CPOL=0  CPHA=0 */
    HAL_SPI_MODE_1,         /**< CPOL=0  CPHA=1 */
    HAL_SPI_MODE_2,         /**< CPOL=1  CPHA=0 */
    HAL_SPI_MODE_3          /**< CPOL=1  CPHA=1 */
} hal_spi_mode_t;

/** @brief SPI 位序 */
typedef enum {
    HAL_SPI_MSB_FIRST = 0,  /**< 高位在前 */
    HAL_SPI_LSB_FIRST        /**< 低位在前 */
} hal_spi_bit_order_t;

/** @brief SPI 数据宽度 */
typedef enum {
    HAL_SPI_DATA_8BIT  = 0,  /**< 8 位数据帧 */
    HAL_SPI_DATA_16BIT       /**< 16 位数据帧 */
} hal_spi_data_size_t;

/** @brief SPI 配置 */
typedef struct {
    hal_spi_mode_t      mode;       /**< SPI 模式           */
    hal_spi_bit_order_t bit_order;  /**< 位序               */
    hal_spi_data_size_t data_size;  /**< 数据帧宽度         */
    uint32_t            speed_hz;   /**< 时钟频率 (Hz)      */
} hal_spi_config_t;

/** @brief SPI 不透明实例句柄 */
typedef struct hal_spi_inst hal_spi_inst_t;

/* Exported functions --------------------------------------------------------*/

/**
 * @brief  初始化 SPI 外设
 * @param  inst  SPI 实例 (不可为 NULL)
 * @param  cfg   SPI 配置 (不可为 NULL)
 * @return hal_status_t
 */
hal_status_t hal_spi_init(hal_spi_inst_t *inst, const hal_spi_config_t *cfg);

/**
 * @brief  反初始化 SPI 外设
 * @param  inst  SPI 实例 (不可为 NULL)
 * @return hal_status_t
 */
hal_status_t hal_spi_deinit(hal_spi_inst_t *inst);

/**
 * @brief  SPI 全双工传输
 * @param  inst      SPI 实例 (不可为 NULL)
 * @param  p_tx      发送缓冲区 (不可为 NULL)
 * @param  p_rx      接收缓冲区 (不可为 NULL)
 * @param  len       数据长度 (字节)
 * @param  timeout   超时 (ms), 0 = 无限等待
 * @return hal_status_t
 */
hal_status_t hal_spi_transfer(hal_spi_inst_t *inst,
                               const uint8_t *p_tx,
                               uint8_t *p_rx,
                               uint16_t len,
                               uint32_t timeout);

/**
 * @brief  SPI 只写
 * @param  inst      SPI 实例 (不可为 NULL)
 * @param  p_data    发送缓冲区 (不可为 NULL)
 * @param  len       数据长度 (字节)
 * @param  timeout   超时 (ms), 0 = 无限等待
 * @return hal_status_t
 */
hal_status_t hal_spi_write(hal_spi_inst_t *inst,
                            const uint8_t *p_data,
                            uint16_t len,
                            uint32_t timeout);

/**
 * @brief  SPI 只读
 * @param  inst      SPI 实例 (不可为 NULL)
 * @param  p_data    接收缓冲区 (不可为 NULL)
 * @param  len       数据长度 (字节)
 * @param  timeout   超时 (ms), 0 = 无限等待
 * @return hal_status_t
 */
hal_status_t hal_spi_read(hal_spi_inst_t *inst,
                           uint8_t *p_data,
                           uint16_t len,
                           uint32_t timeout);

#ifdef __cplusplus
}
#endif

#endif /* HAL_SPI_H */
