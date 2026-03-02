/**
  ******************************************************************************
  * @file    hal_timer_gd32.c
  * @brief   通用定时器 HAL 实现 — GD32L23x 平台
  * @note    移植时仅需修改本文件
  ******************************************************************************
  */

/* Private includes ----------------------------------------------------------*/
#include "gd32l23x.h"
#include "hal_timer.h"

/* Private define ------------------------------------------------------------*/

/** @brief 最大预定义定时器实例数 */
#define HAL_TIMER_MAX_INSTANCES     (3U)

/** @brief APB1 定时器时钟 (64 MHz) */
#define TIMER_APB1_CLK_HZ          (64000000UL)

/* Private typedef -----------------------------------------------------------*/

/** @brief 定时器不透明实例内部结构 */
struct hal_timer_inst {
    uint32_t        timer_periph;   /**< GD32 TIMER 外设              */
    rcu_periph_enum rcu_timer;      /**< TIMER RCU 时钟枚举            */
    IRQn_Type       irqn;           /**< TIMER IRQ 编号               */
    hal_callback_t  cb;             /**< 溢出/更新回调                 */
    void           *ctx;            /**< 回调上下文                    */
    bool            initialized;    /**< 初始化标志                    */
};

/* Private variables ---------------------------------------------------------*/

/** @brief TIMER2 实例 */
static struct hal_timer_inst s_timer2_inst = {
    .timer_periph = TIMER2,
    .rcu_timer    = RCU_TIMER2,
    .irqn         = TIMER2_IRQn,
    .cb           = NULL,
    .ctx          = NULL,
    .initialized  = false
};

/** @brief TIMER5 实例 (基本定时器) */
static struct hal_timer_inst s_timer5_inst = {
    .timer_periph = TIMER5,
    .rcu_timer    = RCU_TIMER5,
    .irqn         = TIMER5_IRQn,
    .cb           = NULL,
    .ctx          = NULL,
    .initialized  = false
};

/** @brief TIMER6 实例 (基本定时器) */
static struct hal_timer_inst s_timer6_inst = {
    .timer_periph = TIMER6,
    .rcu_timer    = RCU_TIMER6,
    .irqn         = TIMER6_IRQn,
    .cb           = NULL,
    .ctx          = NULL,
    .initialized  = false
};

/** @brief 对外暴露实例指针 */
hal_timer_inst_t *const g_hal_timer2 = &s_timer2_inst;
hal_timer_inst_t *const g_hal_timer5 = &s_timer5_inst;
hal_timer_inst_t *const g_hal_timer6 = &s_timer6_inst;

/* Private function prototypes -----------------------------------------------*/
static void timer_irq_handler(struct hal_timer_inst *inst);

/* Private user code ---------------------------------------------------------*/

/* ==================== 公共接口实现 ==================== */

/**
 * @brief  初始化定时器
 * @param  inst  定时器实例 (不可为 NULL)
 * @param  cfg   定时器配置 (不可为 NULL)
 * @return hal_status_t
 */
hal_status_t hal_timer_init(hal_timer_inst_t *inst,
                             const hal_timer_config_t *cfg)
{
    /* ---- validate ---- */
    if (NULL == inst || NULL == cfg) {
        return HAL_ERR_PARAM;
    }
    if (0U == cfg->period_us) {
        return HAL_ERR_PARAM;
    }

    /* ---- process ---- */
    timer_parameter_struct timer_param;

    /* 使能时钟 */
    rcu_periph_clock_enable(inst->rcu_timer);

    /* 复位定时器 */
    timer_deinit(inst->timer_periph);

    /* 计算分频 + 周期
     * 策略: prescaler = timer_clk / 1MHz - 1 (即 1us 计数)
     *        period   = period_us - 1 */
    uint32_t prescaler;
    uint32_t period;

    if (cfg->period_us <= 65536U) {
        /* 1 MHz 分辨率 */
        prescaler = (TIMER_APB1_CLK_HZ / 1000000U) - 1U;
        period    = cfg->period_us - 1U;
    } else {
        /* 1 kHz 分辨率, period_us 转 ms */
        prescaler = (TIMER_APB1_CLK_HZ / 1000U) - 1U;
        period    = (cfg->period_us / 1000U) - 1U;
    }

    /* 钳位 ARR 到 16 位 */
    if (period > 0xFFFFU) { period = 0xFFFFU; }

    timer_struct_para_init(&timer_param);
    timer_param.prescaler         = (uint16_t)prescaler;
    timer_param.alignedmode       = TIMER_COUNTER_EDGE;
    timer_param.counterdirection  = TIMER_COUNTER_UP;
    timer_param.period            = period;
    timer_param.clockdivision     = TIMER_CKDIV_DIV1;

    timer_init(inst->timer_periph, &timer_param);

    /* 自动重装 */
    if (!cfg->auto_reload) {
        timer_single_pulse_mode_config(inst->timer_periph,
                                       TIMER_SP_MODE_SINGLE);
    }

    inst->initialized = true;

    return HAL_OK;
}

/**
 * @brief  反初始化定时器
 * @param  inst  定时器实例 (不可为 NULL)
 * @return hal_status_t
 */
hal_status_t hal_timer_deinit(hal_timer_inst_t *inst)
{
    /* ---- validate ---- */
    if (NULL == inst) { return HAL_ERR_PARAM; }

    /* ---- process ---- */
    timer_disable(inst->timer_periph);
    timer_deinit(inst->timer_periph);
    inst->initialized = false;

    return HAL_OK;
}

/**
 * @brief  启动定时器
 * @param  inst  定时器实例 (不可为 NULL)
 * @return hal_status_t
 */
hal_status_t hal_timer_start(hal_timer_inst_t *inst)
{
    /* ---- validate ---- */
    if (NULL == inst)          { return HAL_ERR_PARAM;    }
    if (!inst->initialized)    { return HAL_ERR_NOT_INIT; }

    /* ---- process ---- */
    timer_enable(inst->timer_periph);

    return HAL_OK;
}

/**
 * @brief  停止定时器
 * @param  inst  定时器实例 (不可为 NULL)
 * @return hal_status_t
 */
hal_status_t hal_timer_stop(hal_timer_inst_t *inst)
{
    /* ---- validate ---- */
    if (NULL == inst)          { return HAL_ERR_PARAM;    }
    if (!inst->initialized)    { return HAL_ERR_NOT_INIT; }

    /* ---- process ---- */
    timer_disable(inst->timer_periph);

    return HAL_OK;
}

/**
 * @brief  注册定时器溢出/更新中断回调
 * @param  inst  定时器实例 (不可为 NULL)
 * @param  cb    回调函数 (不可为 NULL)
 * @param  ctx   用户上下文 (可为 NULL)
 * @return hal_status_t
 */
hal_status_t hal_timer_register_callback(hal_timer_inst_t *inst,
                                          hal_callback_t cb,
                                          void *ctx)
{
    /* ---- validate ---- */
    if (NULL == inst || NULL == cb) { return HAL_ERR_PARAM;    }
    if (!inst->initialized)         { return HAL_ERR_NOT_INIT; }

    /* ---- process ---- */
    inst->cb  = cb;
    inst->ctx = ctx;

    /* 使能更新中断 */
    timer_interrupt_enable(inst->timer_periph, TIMER_INT_UP);
    nvic_irq_enable(inst->irqn, 3U);

    return HAL_OK;
}

/**
 * @brief  获取定时器当前计数值
 * @param  inst     定时器实例 (不可为 NULL)
 * @param  p_count  输出计数值 (不可为 NULL)
 * @return hal_status_t
 */
hal_status_t hal_timer_get_count(hal_timer_inst_t *inst,
                                  uint32_t *p_count)
{
    /* ---- validate ---- */
    if (NULL == inst || NULL == p_count) { return HAL_ERR_PARAM;    }
    if (!inst->initialized)              { return HAL_ERR_NOT_INIT; }

    /* ---- process ---- */
    *p_count = timer_counter_read(inst->timer_periph);

    return HAL_OK;
}

/* ==================== 中断处理 ==================== */

/**
 * @brief  通用定时器 IRQ 分发
 * @param  inst  定时器实例
 * @return None
 */
static void timer_irq_handler(struct hal_timer_inst *inst)
{
    if (RESET != timer_interrupt_flag_get(inst->timer_periph,
                                          TIMER_INT_FLAG_UP)) {
        timer_interrupt_flag_clear(inst->timer_periph,
                                   TIMER_INT_FLAG_UP);
        if (NULL != inst->cb) {
            inst->cb(inst->ctx);
        }
    }
}

/** @brief TIMER2 中断处理 */
void TIMER2_IRQHandler(void)
{
    timer_irq_handler(&s_timer2_inst);
}

/** @brief TIMER5 中断处理 */
void TIMER5_IRQHandler(void)
{
    timer_irq_handler(&s_timer5_inst);
}

/** @brief TIMER6 中断处理 */
void TIMER6_IRQHandler(void)
{
    timer_irq_handler(&s_timer6_inst);
}
