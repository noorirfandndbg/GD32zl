/**
  ******************************************************************************
  * @file    hal_adc_gd32.c
  * @brief   ADC HAL 实现 — GD32L23x 平台
  * @note    移植时仅需修改本文件
  ******************************************************************************
  */

/* Private includes ----------------------------------------------------------*/
#include "gd32l23x.h"
#include "hal_adc.h"

/* Private define ------------------------------------------------------------*/

/** @brief 内部温度传感器校准值存储地址 (30°C, 3.3V) */
#define ADC_TEMP_CAL_ADDR       (0x1FFFF7F8UL)

/** @brief 内部参考电压校准值存储地址 */
#define ADC_VREFINT_CAL_ADDR    (0x1FFFF7BAU)

/** @brief 参考电压 (mV) */
#define ADC_VREF_MV             (3300U)

/** @brief 温度传感器平均斜率 (mV/°C * 1000) */
#define ADC_TEMP_SLOPE          (4300U)

/** @brief ADC 等待超时计数 */
#define ADC_TIMEOUT_CNT         (0xFFFFU)

/* Private typedef -----------------------------------------------------------*/

/** @brief ADC 不透明实例内部结构 */
struct hal_adc_inst {
    uint32_t        adc_periph;     /**< GD32 ADC 外设 (仅 ADC)  */
    rcu_periph_enum rcu_adc;        /**< ADC RCU 时钟枚举         */
    hal_adc_resolution_t resolution; /**< 分辨率配置              */
    bool            initialized;    /**< 初始化标志               */
};

/* Private variables ---------------------------------------------------------*/

/** @brief ADC 实例 */
static struct hal_adc_inst s_adc_inst = {
    .adc_periph  = ADC,
    .rcu_adc     = RCU_ADC,
    .resolution  = HAL_ADC_RES_12BIT,
    .initialized = false
};

/** @brief 对外暴露实例指针 */
hal_adc_inst_t *const g_hal_adc = &s_adc_inst;

/* Private function prototypes -----------------------------------------------*/
static uint32_t resolution_to_gd32(hal_adc_resolution_t res);
static uint16_t adc_read_channel(uint32_t periph, uint8_t channel);

/* Private user code ---------------------------------------------------------*/

/**
 * @brief  分辨率映射
 * @param  res  HAL 分辨率
 * @return GD32 分辨率宏
 */
static uint32_t resolution_to_gd32(hal_adc_resolution_t res)
{
    switch (res) {
    case HAL_ADC_RES_12BIT: return ADC_RESOLUTION_12B;
    case HAL_ADC_RES_10BIT: return ADC_RESOLUTION_10B;
    case HAL_ADC_RES_8BIT:  return ADC_RESOLUTION_8B;
    case HAL_ADC_RES_6BIT:  return ADC_RESOLUTION_6B;
    default:                return ADC_RESOLUTION_12B;
    }
}

/**
 * @brief  读取单通道 ADC 值 (内部辅助)
 * @param  periph   ADC 外设
 * @param  channel  通道号
 * @return ADC 原始值
 */
static uint16_t adc_read_channel(uint32_t periph, uint8_t channel)
{
    (void)periph;   /* GD32L23x 只有一个 ADC, 保留 periph 参数保持接口一致 */

    /* 配置常规序列通道 */
    adc_regular_channel_config(0U, channel,
                               ADC_SAMPLETIME_239POINT5);
    adc_channel_length_config(ADC_REGULAR_CHANNEL, 1U);

    /* 软件触发 */
    adc_software_trigger_enable(ADC_REGULAR_CHANNEL);

    /* 等待转换完成 */
    uint32_t cnt = ADC_TIMEOUT_CNT;
    while (!adc_flag_get(ADC_FLAG_EOC)) {
        if (0U == cnt--) {
            break;
        }
    }
    adc_flag_clear(ADC_FLAG_EOC);

    return (uint16_t)adc_regular_data_read();
}

/* ==================== 公共接口实现 ==================== */

/**
 * @brief  初始化 ADC 外设
 * @param  inst  ADC 实例 (不可为 NULL)
 * @param  cfg   ADC 配置 (不可为 NULL)
 * @return hal_status_t
 */
hal_status_t hal_adc_init(hal_adc_inst_t *inst,
                           const hal_adc_config_t *cfg)
{
    /* ---- validate ---- */
    if (NULL == inst || NULL == cfg) {
        return HAL_ERR_PARAM;
    }

    /* ---- process ---- */

    /* 使能 ADC 时钟 */
    rcu_periph_clock_enable(inst->rcu_adc);

    /* 配置 ADC 时钟: APB2 / 6 → ~10.67 MHz */
    rcu_adc_clock_config(RCU_ADCCK_APB2_DIV6);

    /* 复位 ADC */
    adc_deinit();

    /* 分辨率 */
    inst->resolution = cfg->resolution;
    adc_resolution_config(resolution_to_gd32(cfg->resolution));

    /* 数据对齐: 右对齐 */
    adc_data_alignment_config(ADC_DATAALIGN_RIGHT);

    /* 扫描模式关闭 (单通道) */
    adc_special_function_config(ADC_SCAN_MODE,
                                DISABLE);
    adc_special_function_config(ADC_CONTINUOUS_MODE,
                                DISABLE);

    /* 使能 ADC */
    adc_enable();
    hal_delay_us(10U);  /* 等待 ADC 稳定 */

    /* 校准 */
    adc_calibration_enable();

    inst->initialized = true;

    return HAL_OK;
}

/**
 * @brief  反初始化 ADC 外设
 * @param  inst  ADC 实例 (不可为 NULL)
 * @return hal_status_t
 */
hal_status_t hal_adc_deinit(hal_adc_inst_t *inst)
{
    /* ---- validate ---- */
    if (NULL == inst) { return HAL_ERR_PARAM; }

    /* ---- process ---- */
    adc_disable();
    adc_deinit();
    inst->initialized = false;

    return HAL_OK;
}

/**
 * @brief  阻塞方式读取单次 ADC 值
 * @param  inst       ADC 实例 (不可为 NULL)
 * @param  p_value    输出 ADC 原始值 (不可为 NULL)
 * @param  timeout    超时 (ms), 0 = 无限等待
 * @return hal_status_t
 */
hal_status_t hal_adc_read(hal_adc_inst_t *inst,
                           uint16_t *p_value,
                           uint32_t timeout)
{
    /* ---- validate ---- */
    if (NULL == inst || NULL == p_value) { return HAL_ERR_PARAM;    }
    if (!inst->initialized)              { return HAL_ERR_NOT_INIT; }

    /* ---- process ---- */
    (void)timeout;

    *p_value = adc_read_channel(inst->adc_periph, 0U);

    return HAL_OK;
}

/**
 * @brief  读取芯片内部温度传感器 (摄氏度)
 * @param  inst       ADC 实例 (不可为 NULL)
 * @param  p_temp_c   输出温度 (°C, 乘以 10, 如 256 表示 25.6°C)
 * @return hal_status_t
 */
hal_status_t hal_adc_read_temperature(hal_adc_inst_t *inst,
                                       int16_t *p_temp_c)
{
    /* ---- validate ---- */
    if (NULL == inst || NULL == p_temp_c) { return HAL_ERR_PARAM;    }
    if (!inst->initialized)               { return HAL_ERR_NOT_INIT; }

    /* ---- process ---- */

    /* 使能内部温度传感器 */
    adc_channel_16_to_19(ADC_TEMP_CHANNEL_SWITCH, ENABLE);

    /* 读取温度通道 (CH16) */
    uint16_t raw = adc_read_channel(inst->adc_periph, ADC_CHANNEL_16);

    /* 关闭温度传感器 */
    adc_channel_16_to_19(ADC_TEMP_CHANNEL_SWITCH, DISABLE);

    /* 获取出厂校准值 */
    uint16_t cal_value = *(volatile uint16_t *)ADC_TEMP_CAL_ADDR;

    /* 温度计算:
     * T(°C) = 30 + (cal_value - raw) * V_REF / (4096 * AVG_SLOPE)
     * 返回值乘以 10 */
    int32_t diff = (int32_t)cal_value - (int32_t)raw;
    int32_t temp_x10 = 300 + (diff * ADC_VREF_MV * 10) /
                       (4096 * ADC_TEMP_SLOPE / 1000);

    *p_temp_c = (int16_t)temp_x10;

    return HAL_OK;
}

/**
 * @brief  读取内部参考电压 (mV)
 * @param  inst       ADC 实例 (不可为 NULL)
 * @param  p_vref_mv  输出参考电压 (mV)
 * @return hal_status_t
 */
hal_status_t hal_adc_read_vrefint(hal_adc_inst_t *inst,
                                   uint16_t *p_vref_mv)
{
    /* ---- validate ---- */
    if (NULL == inst || NULL == p_vref_mv) { return HAL_ERR_PARAM;    }
    if (!inst->initialized)                { return HAL_ERR_NOT_INIT; }

    /* ---- process ---- */

    /* 使能内部参考电压通道 */
    adc_channel_16_to_19(ADC_INTERNAL_CHANNEL_SWITCH, ENABLE);

    /* 读取 VREFINT 通道 (CH17) */
    uint16_t raw = adc_read_channel(inst->adc_periph, ADC_CHANNEL_17);

    /* 关闭 VREFINT 通道 */
    adc_channel_16_to_19(ADC_INTERNAL_CHANNEL_SWITCH, DISABLE);

    /* 计算: Vref = 3300 * VREFINT_CAL / raw */
    uint16_t cal_value = *(volatile uint16_t *)ADC_VREFINT_CAL_ADDR;
    if (0U != raw) {
        *p_vref_mv = (uint16_t)((uint32_t)ADC_VREF_MV * cal_value
                                 / raw);
    } else {
        *p_vref_mv = ADC_VREF_MV;
    }

    return HAL_OK;
}
