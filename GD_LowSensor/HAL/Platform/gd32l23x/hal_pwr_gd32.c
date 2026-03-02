/**
  ******************************************************************************
  * @file    hal_pwr_gd32.c
  * @brief   电源管理 HAL 实现 — GD32L23x 平台
  * @note    移植时仅需修改本文件
  ******************************************************************************
  */

/* Private includes ----------------------------------------------------------*/
#include "gd32l23x.h"
#include "hal_pwr.h"

/* Private define ------------------------------------------------------------*/

/** @brief 唤醒引脚映射表大小 */
#define WAKEUP_PIN_COUNT        (5U)

/* Private typedef -----------------------------------------------------------*/

/** @brief 电源管理不透明实例内部结构 */
struct hal_pwr_inst {
    bool    initialized;    /**< 初始化标志 */
};

/* Private variables ---------------------------------------------------------*/

/** @brief 电源管理实例 */
static struct hal_pwr_inst s_pwr_inst = {
    .initialized = false
};

/** @brief 对外暴露实例指针 */
hal_pwr_inst_t *const g_hal_pwr = &s_pwr_inst;

/** @brief 唤醒引脚到 GD32 PMU 唤醒引脚映射 */
static const uint32_t s_wakeup_pin_map[WAKEUP_PIN_COUNT] = {
    PMU_WAKEUP_PIN0,    /* PA0  */
    PMU_WAKEUP_PIN1,    /* PC13 */
    PMU_WAKEUP_PIN2,    /* PA2  */
    PMU_WAKEUP_PIN3,    /* PB2  */
    PMU_WAKEUP_PIN4     /* PC6  */
};

/* Private function prototypes -----------------------------------------------*/
/* (无) */

/* Private user code ---------------------------------------------------------*/

/* ==================== 公共接口实现 ==================== */

/**
 * @brief  初始化电源管理模块
 * @param  inst  电源管理实例 (不可为 NULL)
 * @return hal_status_t
 */
hal_status_t hal_pwr_init(hal_pwr_inst_t *inst)
{
    /* ---- validate ---- */
    if (NULL == inst) { return HAL_ERR_PARAM; }

    /* ---- process ---- */

    /* 使能 PMU 时钟 */
    rcu_periph_clock_enable(RCU_PMU);

    /* 使能备份域写访问 */
    pmu_backup_write_enable();

    inst->initialized = true;

    return HAL_OK;
}

/**
 * @brief  进入低功耗模式
 * @param  inst  电源管理实例 (不可为 NULL)
 * @param  mode  目标低功耗模式
 * @return hal_status_t (唤醒后返回)
 */
hal_status_t hal_pwr_enter_low_power(hal_pwr_inst_t *inst,
                                      hal_pwr_mode_t mode)
{
    /* ---- validate ---- */
    if (NULL == inst)          { return HAL_ERR_PARAM;    }
    if (!inst->initialized)    { return HAL_ERR_NOT_INIT; }

    /* ---- process ---- */
    switch (mode) {
    case HAL_PWR_MODE_SLEEP:
        pmu_to_sleepmode(PMU_LDNPDSP_NORMALDRIVE, WFI_CMD);
        break;

    case HAL_PWR_MODE_DEEPSLEEP:
        pmu_to_deepsleepmode(PMU_LDNPDSP_NORMALDRIVE,
                             WFI_CMD,
                             PMU_DEEPSLEEP);
        break;

    case HAL_PWR_MODE_DEEPSLEEP1:
        pmu_to_deepsleepmode(PMU_LDNPDSP_LOWDRIVE,
                             WFI_CMD,
                             PMU_DEEPSLEEP1);
        break;

    case HAL_PWR_MODE_DEEPSLEEP2:
        pmu_to_deepsleepmode(PMU_LDNPDSP_LOWDRIVE,
                             WFI_CMD,
                             PMU_DEEPSLEEP2);
        break;

    case HAL_PWR_MODE_STANDBY:
        /* 清除唤醒标志 */
        pmu_flag_clear(PMU_FLAG_WAKEUP);
        pmu_to_standbymode(WFI_CMD);
        break;

    default:
        return HAL_ERR_PARAM;
    }

    /* 唤醒后: 重新配置系统时钟 (Deep-Sleep 退出后时钟可能恢复到 IRC16M) */
    SystemInit();

    return HAL_OK;
}

/**
 * @brief  使能唤醒源
 * @param  inst  电源管理实例 (不可为 NULL)
 * @param  src   唤醒源
 * @return hal_status_t
 */
hal_status_t hal_pwr_enable_wakeup(hal_pwr_inst_t *inst,
                                    hal_pwr_wakeup_src_t src)
{
    /* ---- validate ---- */
    if (NULL == inst)       { return HAL_ERR_PARAM;    }
    if (!inst->initialized) { return HAL_ERR_NOT_INIT; }

    /* ---- process ---- */
    if (HAL_PWR_WAKEUP_RTC == src) {
        /* RTC 唤醒由 RTC 模块配置, 此处仅确保 EXTI 已配置 */
        exti_init(EXTI_17, EXTI_INTERRUPT, EXTI_TRIG_RISING);
        return HAL_OK;
    }

    /* 引脚唤醒 (PIN0~PIN4) */
    if ((uint8_t)src < WAKEUP_PIN_COUNT) {
        pmu_wakeup_pin_enable(s_wakeup_pin_map[(uint8_t)src]);
        return HAL_OK;
    }

    return HAL_ERR_PARAM;
}

/**
 * @brief  禁用唤醒源
 * @param  inst  电源管理实例 (不可为 NULL)
 * @param  src   唤醒源
 * @return hal_status_t
 */
hal_status_t hal_pwr_disable_wakeup(hal_pwr_inst_t *inst,
                                     hal_pwr_wakeup_src_t src)
{
    /* ---- validate ---- */
    if (NULL == inst)       { return HAL_ERR_PARAM;    }
    if (!inst->initialized) { return HAL_ERR_NOT_INIT; }

    /* ---- process ---- */
    if (HAL_PWR_WAKEUP_RTC == src) {
        return HAL_OK;  /* RTC 唤醒由 RTC 模块管理 */
    }

    if ((uint8_t)src < WAKEUP_PIN_COUNT) {
        pmu_wakeup_pin_disable(s_wakeup_pin_map[(uint8_t)src]);
        return HAL_OK;
    }

    return HAL_ERR_PARAM;
}

/**
 * @brief  使能指定电源域
 * @param  inst    电源管理实例 (不可为 NULL)
 * @param  domain  电源域标识
 * @return hal_status_t
 * @note   电源域控制通过 GPIO 驱动外部 LDO/开关实现
 *         具体引脚映射由 Board 层 (BSP) 定义
 */
hal_status_t hal_pwr_domain_enable(hal_pwr_inst_t *inst,
                                    hal_pwr_domain_t domain)
{
    /* ---- validate ---- */
    if (NULL == inst)       { return HAL_ERR_PARAM;    }
    if (!inst->initialized) { return HAL_ERR_NOT_INIT; }

    /* ---- process ---- */
    /* 电源域由外部 GPIO 控制, 具体逻辑在 BSP 层实现 */
    (void)domain;

    return HAL_OK;
}

/**
 * @brief  关断指定电源域
 * @param  inst    电源管理实例 (不可为 NULL)
 * @param  domain  电源域标识
 * @return hal_status_t
 */
hal_status_t hal_pwr_domain_disable(hal_pwr_inst_t *inst,
                                     hal_pwr_domain_t domain)
{
    /* ---- validate ---- */
    if (NULL == inst)       { return HAL_ERR_PARAM;    }
    if (!inst->initialized) { return HAL_ERR_NOT_INIT; }

    /* ---- process ---- */
    (void)domain;

    return HAL_OK;
}
