/**
  ******************************************************************************
  * @file    hal_adc.h
  * @brief   ADC 硬件抽象层接口
  * @note    纯头文件接口，实现由 Platform 层提供
  ******************************************************************************
  */
#ifndef HAL_ADC_H
#define HAL_ADC_H

#ifdef __cplusplus
extern "C" {
#endif

/* Includes ------------------------------------------------------------------*/
#include "hal_types.h"

/* Exported types ------------------------------------------------------------*/

/** @brief ADC 分辨率 */
typedef enum {
    HAL_ADC_RES_12BIT = 0,    /**< 12 位分辨率 */
    HAL_ADC_RES_10BIT,        /**< 10 位分辨率 */
    HAL_ADC_RES_8BIT,         /**< 8 位分辨率  */
    HAL_ADC_RES_6BIT          /**< 6 位分辨率  */
} hal_adc_resolution_t;

/** @brief ADC 配置 */
typedef struct {
    hal_adc_resolution_t  resolution;   /**< 分辨率        */
    uint8_t               channel;      /**< 通道号        */
    uint32_t              sample_time;  /**< 采样时间      */
} hal_adc_config_t;

/** @brief ADC 不透明实例句柄 */
typedef struct hal_adc_inst hal_adc_inst_t;

/* Exported functions --------------------------------------------------------*/

/**
 * @brief  初始化 ADC 外设
 * @param  inst  ADC 实例 (不可为 NULL)
 * @param  cfg   ADC 配置 (不可为 NULL)
 * @return hal_status_t
 */
hal_status_t hal_adc_init(hal_adc_inst_t *inst, const hal_adc_config_t *cfg);

/**
 * @brief  反初始化 ADC 外设
 * @param  inst  ADC 实例 (不可为 NULL)
 * @return hal_status_t
 */
hal_status_t hal_adc_deinit(hal_adc_inst_t *inst);

/**
 * @brief  阻塞方式读取单次 ADC 值
 * @param  inst       ADC 实例 (不可为 NULL)
 * @param  p_value    输出 ADC 原始值 (不可为 NULL)
 * @param  timeout    超时 (ms), 0 = 无限等待
 * @return hal_status_t
 */
hal_status_t hal_adc_read(hal_adc_inst_t *inst,
                           uint16_t *p_value,
                           uint32_t timeout);

/**
 * @brief  读取芯片内部温度传感器 (摄氏度)
 * @param  inst       ADC 实例 (不可为 NULL)
 * @param  p_temp_c   输出温度 (°C, 乘以 10, 如 256 表示 25.6°C)
 * @return hal_status_t
 */
hal_status_t hal_adc_read_temperature(hal_adc_inst_t *inst,
                                       int16_t *p_temp_c);

/**
 * @brief  读取内部参考电压 (mV)
 * @param  inst       ADC 实例 (不可为 NULL)
 * @param  p_vref_mv  输出参考电压 (mV)
 * @return hal_status_t
 */
hal_status_t hal_adc_read_vrefint(hal_adc_inst_t *inst,
                                   uint16_t *p_vref_mv);

#ifdef __cplusplus
}
#endif

#endif /* HAL_ADC_H */
