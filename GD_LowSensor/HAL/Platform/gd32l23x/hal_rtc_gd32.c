/**
  ******************************************************************************
  * @file    hal_rtc_gd32.c
  * @brief   RTC HAL 实现 — GD32L23x 平台
  * @note    移植时仅需修改本文件
  ******************************************************************************
  */

/* Private includes ----------------------------------------------------------*/
#include "gd32l23x.h"
#include "hal_rtc.h"

/* Private define ------------------------------------------------------------*/

/** @brief RTC 操作超时计数 */
#define RTC_TIMEOUT_CNT     (0xFFFFU)

/* Private typedef -----------------------------------------------------------*/

/** @brief RTC 不透明实例内部结构 */
struct hal_rtc_inst {
    hal_callback_t  alarm_cb;       /**< 闹钟回调         */
    void           *alarm_ctx;      /**< 闹钟回调上下文   */
    hal_callback_t  wakeup_cb;      /**< 唤醒回调         */
    void           *wakeup_ctx;     /**< 唤醒回调上下文   */
    bool            initialized;    /**< 初始化标志       */
};

/* Private variables ---------------------------------------------------------*/

/** @brief RTC 实例 */
static struct hal_rtc_inst s_rtc_inst = {
    .alarm_cb    = NULL,
    .alarm_ctx   = NULL,
    .wakeup_cb   = NULL,
    .wakeup_ctx  = NULL,
    .initialized = false
};

/** @brief 对外暴露实例指针 */
hal_rtc_inst_t *const g_hal_rtc = &s_rtc_inst;

/* Private function prototypes -----------------------------------------------*/
static uint8_t dec_to_bcd(uint8_t val);
static uint8_t bcd_to_dec(uint8_t val);

/* Private user code ---------------------------------------------------------*/

/**
 * @brief  十进制转 BCD
 * @param  val  十进制值
 * @return BCD 值
 */
static uint8_t dec_to_bcd(uint8_t val)
{
    return (uint8_t)(((val / 10U) << 4U) | (val % 10U));
}

/**
 * @brief  BCD 转十进制
 * @param  val  BCD 值
 * @return 十进制值
 */
static uint8_t bcd_to_dec(uint8_t val)
{
    return (uint8_t)(((val >> 4U) & 0x0FU) * 10U + (val & 0x0FU));
}

/* ==================== 公共接口实现 ==================== */

/**
 * @brief  初始化 RTC 外设
 * @param  inst  RTC 实例 (不可为 NULL)
 * @return hal_status_t
 */
hal_status_t hal_rtc_init(hal_rtc_inst_t *inst)
{
    /* ---- validate ---- */
    if (NULL == inst) { return HAL_ERR_PARAM; }

    /* ---- process ---- */

    /* 使能 PMU 和备份域时钟 */
    rcu_periph_clock_enable(RCU_PMU);
    pmu_backup_write_enable();

    /* 使能 LXTAL (32.768 kHz) */
    rcu_osci_on(RCU_LXTAL);
    uint32_t cnt = RTC_TIMEOUT_CNT;
    while (SUCCESS != rcu_osci_stab_wait(RCU_LXTAL)) {
        if (0U == cnt--) {
            /* LXTAL 超时, 切换 IRC32K */
            rcu_osci_on(RCU_IRC32K);
            rcu_osci_stab_wait(RCU_IRC32K);
            rcu_rtc_clock_config(RCU_RTCSRC_IRC32K);
            break;
        }
    }
    if (cnt > 0U) {
        rcu_rtc_clock_config(RCU_RTCSRC_LXTAL);
    }

    /* 使能 RTC 时钟 */
    rcu_periph_clock_enable(RCU_RTC);

    /* 等待 RTC 寄存器同步 */
    rtc_register_sync_wait();

    /* 配置 RTC 预分频器 (32768 Hz / (127+1) / (255+1) = 1 Hz) */
    rtc_parameter_struct rtc_param;
    rtc_param.factor_asyn    = 0x7FU;      /* 异步分频: 128 */
    rtc_param.factor_syn     = 0xFFU;      /* 同步分频: 256 */
    rtc_param.year           = 0x24;       /* 默认 2024 */
    rtc_param.month          = RTC_JAN;
    rtc_param.date           = 0x01;
    rtc_param.day_of_week    = RTC_MONDAY;
    rtc_param.hour           = 0x00;
    rtc_param.minute         = 0x00;
    rtc_param.second         = 0x00;
    rtc_param.display_format = RTC_24HOUR;
    rtc_param.am_pm          = RTC_AM;

    rtc_init(&rtc_param);

    inst->initialized = true;

    return HAL_OK;
}

/**
 * @brief  设置 RTC 日期时间
 * @param  inst  RTC 实例 (不可为 NULL)
 * @param  dt    日期时间 (不可为 NULL)
 * @return hal_status_t
 */
hal_status_t hal_rtc_set_datetime(hal_rtc_inst_t *inst,
                                   const hal_rtc_datetime_t *dt)
{
    /* ---- validate ---- */
    if (NULL == inst || NULL == dt) { return HAL_ERR_PARAM;    }
    if (!inst->initialized)         { return HAL_ERR_NOT_INIT; }

    /* ---- process ---- */
    rtc_parameter_struct rtc_param;

    rtc_param.factor_asyn    = 0x7FU;
    rtc_param.factor_syn     = 0xFFU;
    rtc_param.year           = dec_to_bcd((uint8_t)(dt->year - 2000U));
    rtc_param.month          = dec_to_bcd(dt->month);
    rtc_param.date           = dec_to_bcd(dt->day);
    rtc_param.day_of_week    = dt->weekday;
    rtc_param.hour           = dec_to_bcd(dt->hour);
    rtc_param.minute         = dec_to_bcd(dt->minute);
    rtc_param.second         = dec_to_bcd(dt->second);
    rtc_param.display_format = RTC_24HOUR;
    rtc_param.am_pm          = RTC_AM;

    rtc_init(&rtc_param);

    return HAL_OK;
}

/**
 * @brief  获取 RTC 日期时间
 * @param  inst  RTC 实例 (不可为 NULL)
 * @param  dt    输出日期时间 (不可为 NULL)
 * @return hal_status_t
 */
hal_status_t hal_rtc_get_datetime(hal_rtc_inst_t *inst,
                                   hal_rtc_datetime_t *dt)
{
    /* ---- validate ---- */
    if (NULL == inst || NULL == dt) { return HAL_ERR_PARAM;    }
    if (!inst->initialized)         { return HAL_ERR_NOT_INIT; }

    /* ---- process ---- */
    rtc_current_time_get(NULL);  /* 触发同步 */

    /* 读取 RTC 寄存器 */
    uint32_t time_reg = RTC_TIME;
    uint32_t date_reg = RTC_DATE;

    dt->second  = bcd_to_dec((uint8_t)(time_reg & 0x7FU));
    dt->minute  = bcd_to_dec((uint8_t)((time_reg >> 8U) & 0x7FU));
    dt->hour    = bcd_to_dec((uint8_t)((time_reg >> 16U) & 0x3FU));

    dt->day     = bcd_to_dec((uint8_t)(date_reg & 0x3FU));
    dt->month   = bcd_to_dec((uint8_t)((date_reg >> 8U) & 0x1FU));
    dt->year    = 2000U + bcd_to_dec((uint8_t)((date_reg >> 16U)
                                                 & 0xFFU));
    dt->weekday = (uint8_t)((date_reg >> 13U) & 0x07U);

    return HAL_OK;
}

/**
 * @brief  设置 RTC 闹钟 (单次)
 * @param  inst  RTC 实例 (不可为 NULL)
 * @param  dt    闹钟时间 (不可为 NULL)
 * @param  cb    闹钟回调 (不可为 NULL)
 * @param  ctx   用户上下文 (可为 NULL)
 * @return hal_status_t
 */
hal_status_t hal_rtc_set_alarm(hal_rtc_inst_t *inst,
                                const hal_rtc_datetime_t *dt,
                                hal_callback_t cb,
                                void *ctx)
{
    /* ---- validate ---- */
    if (NULL == inst || NULL == dt || NULL == cb) {
        return HAL_ERR_PARAM;
    }
    if (!inst->initialized) { return HAL_ERR_NOT_INIT; }

    /* ---- process ---- */
    rtc_alarm_struct alarm;

    /* 禁用闹钟以修改 */
    rtc_alarm_disable(RTC_ALARM0);

    alarm.alarm_mask      = RTC_ALARM_DATE_MASK;  /* 忽略日期 */
    alarm.weekday_or_date = RTC_ALARM_DATE_SELECTED;
    alarm.alarm_day       = dec_to_bcd(dt->day);
    alarm.alarm_hour      = dec_to_bcd(dt->hour);
    alarm.alarm_minute    = dec_to_bcd(dt->minute);
    alarm.alarm_second    = dec_to_bcd(dt->second);
    alarm.am_pm           = RTC_AM;

    rtc_alarm_config(RTC_ALARM0, &alarm);

    /* 保存回调 */
    inst->alarm_cb  = cb;
    inst->alarm_ctx = ctx;

    /* 使能闹钟中断 */
    rtc_interrupt_enable(RTC_INT_ALARM0);
    rtc_alarm_enable(RTC_ALARM0);

    /* 配置 EXTI line 17 (RTC 闹钟) */
    exti_init(EXTI_17, EXTI_INTERRUPT, EXTI_TRIG_RISING);
    nvic_irq_enable(RTC_Alarm_IRQn, 2U);

    return HAL_OK;
}

/**
 * @brief  取消 RTC 闹钟
 * @param  inst  RTC 实例 (不可为 NULL)
 * @return hal_status_t
 */
hal_status_t hal_rtc_cancel_alarm(hal_rtc_inst_t *inst)
{
    /* ---- validate ---- */
    if (NULL == inst) { return HAL_ERR_PARAM; }

    /* ---- process ---- */
    rtc_alarm_disable(RTC_ALARM0);
    rtc_interrupt_disable(RTC_INT_ALARM0);
    inst->alarm_cb = NULL;

    return HAL_OK;
}

/**
 * @brief  设置 RTC 唤醒定时器
 * @param  inst          RTC 实例 (不可为 NULL)
 * @param  interval_sec  唤醒间隔 (秒)
 * @param  cb            唤醒回调 (可为 NULL)
 * @param  ctx           用户上下文 (可为 NULL)
 * @return hal_status_t
 */
hal_status_t hal_rtc_set_wakeup(hal_rtc_inst_t *inst,
                                 uint32_t interval_sec,
                                 hal_callback_t cb,
                                 void *ctx)
{
    /* ---- validate ---- */
    if (NULL == inst)       { return HAL_ERR_PARAM;    }
    if (!inst->initialized) { return HAL_ERR_NOT_INIT; }
    if (0U == interval_sec) { return HAL_ERR_PARAM;    }

    /* ---- process ---- */

    /* 禁用唤醒定时器 */
    rtc_wakeup_disable();

    /* 选择 CK_SPRE (1 Hz) 作为唤醒时钟 */
    rtc_wakeup_clock_set(WAKEUP_CKSPRE);

    /* 设置唤醒计数值 (间隔 = count + 1) */
    if (interval_sec > 0xFFFFU) {
        interval_sec = 0xFFFFU;
    }
    rtc_wakeup_timer_set((uint16_t)(interval_sec - 1U));

    /* 保存回调 */
    inst->wakeup_cb  = cb;
    inst->wakeup_ctx = ctx;

    /* 使能唤醒中断 */
    rtc_interrupt_enable(RTC_INT_WAKEUP);
    rtc_wakeup_enable();

    /* 配置 EXTI line 20 (RTC 唤醒) */
    exti_init(EXTI_20, EXTI_INTERRUPT, EXTI_TRIG_RISING);
    nvic_irq_enable(RTC_WKUP_IRQn, 2U);

    return HAL_OK;
}

/**
 * @brief  停止 RTC 唤醒定时器
 * @param  inst  RTC 实例 (不可为 NULL)
 * @return hal_status_t
 */
hal_status_t hal_rtc_stop_wakeup(hal_rtc_inst_t *inst)
{
    /* ---- validate ---- */
    if (NULL == inst) { return HAL_ERR_PARAM; }

    /* ---- process ---- */
    rtc_wakeup_disable();
    rtc_interrupt_disable(RTC_INT_WAKEUP);
    inst->wakeup_cb = NULL;

    return HAL_OK;
}

/* ==================== 中断处理 ==================== */

/** @brief RTC 闹钟中断处理 */
void RTC_Alarm_IRQHandler(void)
{
    if (RESET != rtc_flag_get(RTC_FLAG_ALARM0)) {
        rtc_flag_clear(RTC_FLAG_ALARM0);
        exti_interrupt_flag_clear(EXTI_17);

        if (NULL != s_rtc_inst.alarm_cb) {
            s_rtc_inst.alarm_cb(s_rtc_inst.alarm_ctx);
        }
    }
}

/** @brief RTC 唤醒中断处理 */
void RTC_WKUP_IRQHandler(void)
{
    if (RESET != rtc_flag_get(RTC_FLAG_WT)) {
        rtc_flag_clear(RTC_FLAG_WT);
        exti_interrupt_flag_clear(EXTI_20);

        if (NULL != s_rtc_inst.wakeup_cb) {
            s_rtc_inst.wakeup_cb(s_rtc_inst.wakeup_ctx);
        }
    }
}
