/**
  ******************************************************************************
  * @file    hal_wdg_gd32.c
  * @brief   独立看门狗 (FWDGT) HAL 实现 — GD32L23x 平台
  * @note    移植时仅需修改本文件
  ******************************************************************************
  */

/* Private includes ----------------------------------------------------------*/
#include "gd32l23x.h"
#include "hal_wdg.h"

/* Private define ------------------------------------------------------------*/

/** @brief IRC32K 频率 (Hz) — FWDGT 时钟源 */
#define FWDGT_CLK_HZ            (32000UL)

/* Private typedef -----------------------------------------------------------*/

/** @brief 看门狗不透明实例内部结构 */
struct hal_wdg_inst {
    uint32_t    reload_value;   /**< 重载值 */
    uint32_t    prescaler;      /**< 分频系数 */
    bool        initialized;    /**< 初始化标志 */
    bool        started;        /**< 启动标志 */
};

/* Private variables ---------------------------------------------------------*/

/** @brief 看门狗实例 */
static struct hal_wdg_inst s_wdg_inst = {
    .reload_value = 0U,
    .prescaler    = 0U,
    .initialized  = false,
    .started      = false
};

/** @brief 对外暴露实例指针 */
hal_wdg_inst_t *const g_hal_wdg = &s_wdg_inst;

/** @brief 分频系数查找表 (prescaler index => divider value) */
static const uint16_t s_psc_divider[] = { 4, 8, 16, 32, 64, 128, 256 };
static const uint32_t s_psc_macro[]   = {
    FWDGT_PSC_DIV4,   FWDGT_PSC_DIV8,   FWDGT_PSC_DIV16,
    FWDGT_PSC_DIV32,  FWDGT_PSC_DIV64,  FWDGT_PSC_DIV128,
    FWDGT_PSC_DIV256
};

/* Private function prototypes -----------------------------------------------*/
/* (无) */

/* Private user code ---------------------------------------------------------*/

/* ==================== 公共接口实现 ==================== */

/**
 * @brief  初始化看门狗
 * @param  inst  看门狗实例 (不可为 NULL)
 * @param  cfg   看门狗配置 (不可为 NULL)
 * @return hal_status_t
 */
hal_status_t hal_wdg_init(hal_wdg_inst_t *inst,
                           const hal_wdg_config_t *cfg)
{
    /* ---- validate ---- */
    if (NULL == inst || NULL == cfg) {
        return HAL_ERR_PARAM;
    }
    if (0U == cfg->timeout_ms) {
        return HAL_ERR_PARAM;
    }

    /* ---- process ---- */

    /* 选择合适的分频 + 重载值
     * timeout_ms = reload * prescaler_div / FWDGT_CLK_HZ * 1000
     * reload = timeout_ms * FWDGT_CLK_HZ / (prescaler_div * 1000) */
    uint32_t psc_idx = 0U;
    uint32_t reload  = 0U;

    for (psc_idx = 0U;
         psc_idx < sizeof(s_psc_divider) / sizeof(s_psc_divider[0]);
         psc_idx++) {
        reload = (cfg->timeout_ms * FWDGT_CLK_HZ)
                 / ((uint32_t)s_psc_divider[psc_idx] * 1000U);
        if (reload <= 0xFFFU) {
            break;  /* FWDGT reload 最大 12 位 (4095) */
        }
    }

    /* 钳位 */
    if (reload > 0xFFFU) { reload = 0xFFFU; }
    if (psc_idx >= sizeof(s_psc_divider) / sizeof(s_psc_divider[0])) {
        psc_idx = sizeof(s_psc_divider) / sizeof(s_psc_divider[0]) - 1U;
    }

    inst->reload_value = reload;
    inst->prescaler    = s_psc_macro[psc_idx];
    inst->initialized  = true;

    return HAL_OK;
}

/**
 * @brief  启动看门狗（一旦启动不可停止）
 * @param  inst  看门狗实例 (不可为 NULL)
 * @return hal_status_t
 */
hal_status_t hal_wdg_start(hal_wdg_inst_t *inst)
{
    /* ---- validate ---- */
    if (NULL == inst)          { return HAL_ERR_PARAM;    }
    if (!inst->initialized)    { return HAL_ERR_NOT_INIT; }

    /* ---- process ---- */
    fwdgt_config((uint16_t)inst->reload_value,
                 (uint8_t)inst->prescaler);
    fwdgt_enable();

    inst->started = true;

    return HAL_OK;
}

/**
 * @brief  喂狗 (重载计数器)
 * @param  inst  看门狗实例 (不可为 NULL)
 * @return hal_status_t
 */
hal_status_t hal_wdg_feed(hal_wdg_inst_t *inst)
{
    /* ---- validate ---- */
    if (NULL == inst)       { return HAL_ERR_PARAM;    }
    if (!inst->started)     { return HAL_ERR_NOT_INIT; }

    /* ---- process ---- */
    fwdgt_counter_reload();

    return HAL_OK;
}

/**
 * @brief  检查上次复位是否为看门狗复位
 * @param  inst  看门狗实例 (不可为 NULL)
 * @return true=看门狗复位, false=非看门狗复位
 */
bool hal_wdg_is_reset_by_wdg(hal_wdg_inst_t *inst)
{
    /* ---- validate ---- */
    if (NULL == inst) { return false; }

    /* ---- process ---- */
    if (RESET != rcu_flag_get(RCU_FLAG_FWDGTRST)) {
        rcu_all_reset_flag_clear();
        return true;
    }

    return false;
}
