/**
  ******************************************************************************
  * @file    bsp_power.c
  * @brief   电源管理模块实现
  * @note    单路 PWR_EN (PC12) 控制 MP2451 DC-DC 使能，高电平有效
  ******************************************************************************
  */

/* Private includes ----------------------------------------------------------*/
#include "bsp_power.h"
#include "gd32l23x.h"

/* Private define ------------------------------------------------------------*/

/** @brief PWR_EN GPIO 定义 (PC12, 控制 MP2451 DC-DC 使能) */
#define PWR_EN_PORT             GPIOC
#define PWR_EN_PIN              GPIO_PIN_12
#define PWR_EN_RCU              RCU_GPIOC

/** @brief 上电稳定等待时间 (ms) */
#define PWR_SETTLE_MS           (20U)

/* Private variables ---------------------------------------------------------*/

/** @brief 电源使能状态 */
static bool s_enabled = false;

/** @brief 模块初始化标志 */
static bool s_inited = false;

/* ==================== 公共接口实现 ==================== */

/**
 * @brief  初始化电源控制 GPIO (PWR_EN = PC12)
 * @return hal_status_t
 */
hal_status_t bsp_power_init(void)
{
    /* 使能 GPIOC 时钟 */
    rcu_periph_clock_enable(PWR_EN_RCU);

    /* 配置 PC12: 推挽输出, 无上下拉 */
    gpio_mode_set(PWR_EN_PORT, GPIO_MODE_OUTPUT,
                  GPIO_PUPD_PULLDOWN, PWR_EN_PIN);
    gpio_output_options_set(PWR_EN_PORT, GPIO_OTYPE_PP,
                            GPIO_OSPEED_2MHZ, PWR_EN_PIN);

    /* 初始状态: 关闭电源 */
    gpio_bit_reset(PWR_EN_PORT, PWR_EN_PIN);
    s_enabled = false;
    s_inited  = true;

    return HAL_OK;
}

/**
 * @brief  使能外设电源 (PWR_EN 置高)
 * @return hal_status_t
 */
hal_status_t bsp_power_enable(void)
{
    if (!s_inited) {
        return HAL_ERR_NOT_INIT;
    }

    if (!s_enabled) {
        gpio_bit_set(PWR_EN_PORT, PWR_EN_PIN);
        s_enabled = true;

        /* 等待 DC-DC 输出稳定 */
        if (PWR_SETTLE_MS > 0U) {
            hal_delay_ms(PWR_SETTLE_MS);
        }
    }

    return HAL_OK;
}

/**
 * @brief  关闭外设电源 (PWR_EN 置低)
 * @return hal_status_t
 */
hal_status_t bsp_power_disable(void)
{
    if (!s_inited) {
        return HAL_ERR_NOT_INIT;
    }

    gpio_bit_reset(PWR_EN_PORT, PWR_EN_PIN);
    s_enabled = false;

    return HAL_OK;
}

/**
 * @brief  查询电源是否已使能
 * @return true=已使能, false=已关闭
 */
bool bsp_power_is_enabled(void)
{
    return s_enabled;
}
