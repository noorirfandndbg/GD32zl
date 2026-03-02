/**
  ******************************************************************************
  * @file    bsp_battery.c
  * @brief   电池电压采集实现 — PB0 / ADC_CHANNEL_8
  * @note    假设 2:1 分压 (R_upper = R_lower)，Vbat = Vadc * 2
  *          12-bit ADC, VREF = 3300 mV
  ******************************************************************************
  */

/* Private includes ----------------------------------------------------------*/
#include "bsp_battery.h"
#include "gd32l23x.h"

/* Private define ------------------------------------------------------------*/

/** @brief ADC 参考电压 (mV) */
#define VREF_MV                 (3300U)

/** @brief ADC 满量程 (12-bit) */
#define ADC_FULL_SCALE          (4095U)

/** @brief 分压比倒数 (实际电压 = ADC_mV * DIVIDER_RATIO) */
#define DIVIDER_RATIO           (2U)

/** @brief 采样通道 (PB0 = ADC_IN8) */
#define BATT_ADC_CHANNEL        ADC_CHANNEL_8

/** @brief 多次采样取均值次数 */
#define SAMPLE_COUNT            (8U)

/** @brief ADC 转换超时 (循环次数) */
#define ADC_TIMEOUT             (50000U)

/* Private typedef -----------------------------------------------------------*/

/** @brief 电量查找表条目 */
typedef struct {
    uint32_t voltage_mv;    /**< 电压 (mV) */
    uint8_t  percentage;    /**< 对应电量 */
} battery_lut_entry_t;

/* Private variables ---------------------------------------------------------*/

/**
 * @brief 锂电池放电曲线查找表 (降序排列)
 * @note  取自 Doc 06 低功耗管理设计
 */
static const battery_lut_entry_t s_battery_lut[] = {
    { 4200U, 100U },
    { 4060U,  90U },
    { 3980U,  80U },
    { 3920U,  70U },
    { 3870U,  60U },
    { 3820U,  50U },
    { 3790U,  40U },
    { 3770U,  30U },
    { 3740U,  20U },
    { 3680U,  10U },
    { 3450U,   5U },
    { 3300U,   0U },
};
#define LUT_SIZE  (sizeof(s_battery_lut) / sizeof(s_battery_lut[0]))

/* Private function prototypes -----------------------------------------------*/
static uint16_t adc_read_raw(void);
static uint8_t  voltage_to_percentage(uint32_t voltage_mv);

/* ==================== 公共接口实现 ==================== */

/**
 * @brief  初始化电池 ADC 通道
 */
hal_status_t bsp_battery_init(void)
{
    /* 1. 使能时钟 */
    rcu_periph_clock_enable(RCU_GPIOB);
    rcu_periph_clock_enable(RCU_ADC);

    /* ADC 时钟分频 — PCLK2/6 ≈ 10.67 MHz (< 14 MHz max) */
    rcu_adc_clock_config(RCU_ADCCK_APB2_DIV6);

    /* 2. GPIO 模拟模式 (PB0) */
    gpio_mode_set(GPIOB, GPIO_MODE_ANALOG, GPIO_PUPD_NONE, GPIO_PIN_0);

    /* 3. ADC 配置 */
    adc_deinit();
    adc_data_alignment_config(ADC_DATAALIGN_RIGHT);
    adc_channel_length_config(ADC_REGULAR_CHANNEL, 1U);
    adc_regular_channel_config(0U, BATT_ADC_CHANNEL, ADC_SAMPLETIME_55POINT5);

    /* 软件触发 */
    adc_external_trigger_source_config(ADC_REGULAR_CHANNEL, ADC_EXTTRIG_REGULAR_NONE);
    adc_external_trigger_config(ADC_REGULAR_CHANNEL, ENABLE);

    /* 4. 使能 ADC 并校准 */
    adc_enable();
    /* 等待 ADC 稳定 (~tSTAB) */
    for (volatile uint32_t d = 0U; d < 0xFFFFU; d++) { }
    adc_calibration_enable();

    return HAL_OK;
}

/**
 * @brief  读取电池信息
 */
hal_status_t bsp_battery_read(bsp_battery_info_t *info)
{
    if (NULL == info) {
        return HAL_ERR_PARAM;
    }

    /* 多次采样取均值 */
    uint32_t sum = 0U;
    for (uint8_t i = 0U; i < SAMPLE_COUNT; i++) {
        sum += adc_read_raw();
    }
    uint16_t raw = (uint16_t)(sum / SAMPLE_COUNT);

    /* ADC_mV = raw * VREF / 4095 */
    uint32_t adc_mv = ((uint32_t)raw * VREF_MV) / ADC_FULL_SCALE;

    /* 实际电池电压 */
    info->voltage_mv = adc_mv * DIVIDER_RATIO;
    info->percentage = voltage_to_percentage(info->voltage_mv);

    return HAL_OK;
}

/**
 * @brief  反初始化 ADC
 */
void bsp_battery_deinit(void)
{
    adc_disable();
    adc_deinit();
    rcu_periph_clock_disable(RCU_ADC);
}

/* ==================== 内部函数 ==================== */

/**
 * @brief  单次软件触发 ADC 转换并读取
 */
static uint16_t adc_read_raw(void)
{
    /* 清除 EOC 标志 */
    adc_flag_clear(ADC_FLAG_EOC);

    /* 触发转换 */
    adc_software_trigger_enable(ADC_REGULAR_CHANNEL);

    /* 等待转换完成 */
    uint32_t timeout = ADC_TIMEOUT;
    while (RESET == adc_flag_get(ADC_FLAG_EOC)) {
        if (0U == --timeout) {
            return 0U;
        }
    }
    return adc_regular_data_read();
}

/**
 * @brief  电压 → 百分比 (线性插值 LUT)
 */
static uint8_t voltage_to_percentage(uint32_t voltage_mv)
{
    /* 边界处理 */
    if (voltage_mv >= s_battery_lut[0].voltage_mv) {
        return 100U;
    }
    if (voltage_mv <= s_battery_lut[LUT_SIZE - 1U].voltage_mv) {
        return 0U;
    }

    /* 查找区间并线性插值 */
    for (uint32_t i = 0U; i < (LUT_SIZE - 1U); i++) {
        if (voltage_mv >= s_battery_lut[i + 1U].voltage_mv) {
            uint32_t v_hi = s_battery_lut[i].voltage_mv;
            uint32_t v_lo = s_battery_lut[i + 1U].voltage_mv;
            uint8_t  p_hi = s_battery_lut[i].percentage;
            uint8_t  p_lo = s_battery_lut[i + 1U].percentage;

            /* p = p_lo + (voltage - v_lo) * (p_hi - p_lo) / (v_hi - v_lo) */
            uint32_t pct = (uint32_t)p_lo +
                           ((voltage_mv - v_lo) * (uint32_t)(p_hi - p_lo)) /
                           (v_hi - v_lo);
            return (uint8_t)pct;
        }
    }
    return 0U;
}
