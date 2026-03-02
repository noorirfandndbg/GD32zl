/**
  ******************************************************************************
  * @file    hal_uart.h
  * @brief   UART 硬件抽象层接口
  * @note    纯头文件接口，实现由 Platform 层提供
  ******************************************************************************
  */
#ifndef HAL_UART_H
#define HAL_UART_H

#ifdef __cplusplus
extern "C" {
#endif

/* Includes ------------------------------------------------------------------*/
#include "hal_types.h"

/* Exported types ------------------------------------------------------------*/

/** @brief UART 数据位 */
typedef enum {
    HAL_UART_DATA_8BIT = 0,    /**< 8 位数据 */
    HAL_UART_DATA_9BIT         /**< 9 位数据 */
} hal_uart_data_bits_t;

/** @brief UART 停止位 */
typedef enum {
    HAL_UART_STOP_1 = 0,      /**< 1 个停止位   */
    HAL_UART_STOP_2            /**< 2 个停止位   */
} hal_uart_stop_bits_t;

/** @brief UART 校验 */
typedef enum {
    HAL_UART_PARITY_NONE = 0,  /**< 无校验 */
    HAL_UART_PARITY_EVEN,      /**< 偶校验 */
    HAL_UART_PARITY_ODD        /**< 奇校验 */
} hal_uart_parity_t;

/** @brief UART 配置 */
typedef struct {
    uint32_t               baudrate;   /**< 波特率           */
    hal_uart_data_bits_t   data_bits;  /**< 数据位           */
    hal_uart_stop_bits_t   stop_bits;  /**< 停止位           */
    hal_uart_parity_t      parity;     /**< 校验             */
} hal_uart_config_t;

/** @brief UART 不透明实例句柄 */
typedef struct hal_uart_inst hal_uart_inst_t;

/* Exported functions --------------------------------------------------------*/

/**
 * @brief  初始化 UART 外设
 * @param  inst  UART 实例 (不可为 NULL)
 * @param  cfg   UART 配置 (不可为 NULL)
 * @return hal_status_t
 */
hal_status_t hal_uart_init(hal_uart_inst_t *inst, const hal_uart_config_t *cfg);

/**
 * @brief  反初始化 UART 外设
 * @param  inst  UART 实例 (不可为 NULL)
 * @return hal_status_t
 */
hal_status_t hal_uart_deinit(hal_uart_inst_t *inst);

/**
 * @brief  UART 阻塞发送
 * @param  inst      UART 实例 (不可为 NULL)
 * @param  p_data    发送缓冲区 (不可为 NULL)
 * @param  len       数据长度 (字节)
 * @param  timeout   超时 (ms), 0 = 无限等待
 * @return hal_status_t
 */
hal_status_t hal_uart_send(hal_uart_inst_t *inst,
                            const uint8_t *p_data,
                            uint16_t len,
                            uint32_t timeout);

/**
 * @brief  UART 阻塞接收
 * @param  inst      UART 实例 (不可为 NULL)
 * @param  p_data    接收缓冲区 (不可为 NULL)
 * @param  len       数据长度 (字节)
 * @param  timeout   超时 (ms), 0 = 无限等待
 * @return hal_status_t
 */
hal_status_t hal_uart_recv(hal_uart_inst_t *inst,
                            uint8_t *p_data,
                            uint16_t len,
                            uint32_t timeout);

/**
 * @brief  注册 UART 异步接收回调
 * @param  inst  UART 实例 (不可为 NULL)
 * @param  cb    回调函数 (不可为 NULL)
 * @param  ctx   用户上下文 (可为 NULL)
 * @return hal_status_t
 */
hal_status_t hal_uart_register_rx_callback(hal_uart_inst_t *inst,
                                            hal_callback_t cb,
                                            void *ctx);

#ifdef __cplusplus
}
#endif

#endif /* HAL_UART_H */
