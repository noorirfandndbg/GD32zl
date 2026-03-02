/**
  ******************************************************************************
  * @file    hal_gpio_gd32.c
  * @brief   GPIO HAL 实现 — GD32L23x 平台
  * @note    移植时仅需修改本文件
  ******************************************************************************
  */

/* Private includes ----------------------------------------------------------*/
#include "gd32l23x.h"
#include "hal_gpio.h"

/* Private define ------------------------------------------------------------*/
#define HAL_GPIO_MAX_INSTANCES      (16U)

/** @brief 从端口基址获取 EXTI 源端口编号 */
#define PORT_TO_EXTI_SRC(port)                       \
    (((port) == GPIOA) ? EXTI_SOURCE_GPIOA :         \
     ((port) == GPIOB) ? EXTI_SOURCE_GPIOB :         \
     ((port) == GPIOC) ? EXTI_SOURCE_GPIOC :         \
     ((port) == GPIOD) ? EXTI_SOURCE_GPIOD :         \
                          EXTI_SOURCE_GPIOF)

/* Private typedef -----------------------------------------------------------*/

/** @brief GPIO 不透明实例内部结构 */
struct hal_gpio_inst {
    uint32_t            port;           /**< GPIO 端口基址   */
    uint32_t            pin;            /**< GPIO 引脚掩码   */
    hal_gpio_dir_t      direction;      /**< 方向           */
    hal_callback_t      int_cb;         /**< 中断回调       */
    void               *int_ctx;        /**< 回调上下文     */
    bool                initialized;    /**< 初始化标志     */
};

/* Private variables ---------------------------------------------------------*/

/** @brief 静态实例池 */
static struct hal_gpio_inst s_gpio_pool[HAL_GPIO_MAX_INSTANCES];
static uint8_t s_gpio_pool_idx = 0U;

/** @brief EXTI 中断回调表 (pin 0~15) */
static hal_callback_t s_exti_cb[16U];
static void          *s_exti_ctx[16U];

/* Private function prototypes -----------------------------------------------*/
static rcu_periph_enum port_to_rcu(uint32_t port);
static uint8_t         pin_to_index(uint32_t pin);
static IRQn_Type       pin_to_exti_irqn(uint8_t pin_idx);

/* Private user code ---------------------------------------------------------*/

/**
 * @brief  获取端口对应的 RCU 时钟枚举
 * @param  port  GPIO 端口基址
 * @return rcu_periph_enum
 */
static rcu_periph_enum port_to_rcu(uint32_t port)
{
    switch (port) {
    case GPIOA: return RCU_GPIOA;
    case GPIOB: return RCU_GPIOB;
    case GPIOC: return RCU_GPIOC;
    case GPIOD: return RCU_GPIOD;
    case GPIOF: return RCU_GPIOF;
    default:    return RCU_GPIOA;
    }
}

/**
 * @brief  引脚掩码转引脚序号 (0~15)
 * @param  pin  GPIO_PIN_x 掩码
 * @return 引脚序号
 */
static uint8_t pin_to_index(uint32_t pin)
{
    uint8_t idx = 0U;
    uint32_t tmp = pin;
    while ((tmp >>= 1U) != 0U) {
        idx++;
    }
    return idx;
}

/**
 * @brief  引脚序号转 EXTI IRQ 编号
 * @param  pin_idx  引脚序号 (0~15)
 * @return IRQn_Type
 */
static IRQn_Type pin_to_exti_irqn(uint8_t pin_idx)
{
    switch (pin_idx) {
    case 0U:  return EXTI0_IRQn;
    case 1U:  return EXTI1_IRQn;
    case 2U:  return EXTI2_IRQn;
    case 3U:  return EXTI3_IRQn;
    case 4U:  return EXTI4_IRQn;
    default:
        if (pin_idx <= 9U) {
            return EXTI5_9_IRQn;
        } else {
            return EXTI10_15_IRQn;
        }
    }
}

/* ==================== 公共接口实现 ==================== */

/**
 * @brief  初始化 GPIO 引脚
 * @param  inst  GPIO 实例 (不可为 NULL)
 * @param  cfg   引脚配置 (不可为 NULL)
 * @return hal_status_t
 */
hal_status_t hal_gpio_init(hal_gpio_inst_t *inst,
                            const hal_gpio_config_t *cfg)
{
    /* ---- validate ---- */
    if (NULL == inst || NULL == cfg) {
        return HAL_ERR_PARAM;
    }

    /* ---- process ---- */
    uint32_t mode;
    uint32_t pupd;

    /* 使能端口时钟 */
    rcu_periph_clock_enable(port_to_rcu(cfg->port));

    /* 映射 HAL 方向到 GD32 模式 */
    mode = (HAL_GPIO_DIR_OUTPUT == cfg->direction)
             ? GPIO_MODE_OUTPUT : GPIO_MODE_INPUT;

    /* 映射上下拉 */
    switch (cfg->pull) {
    case HAL_GPIO_PULL_UP:   pupd = GPIO_PUPD_PULLUP;   break;
    case HAL_GPIO_PULL_DOWN: pupd = GPIO_PUPD_PULLDOWN; break;
    default:                 pupd = GPIO_PUPD_NONE;      break;
    }

    /* 设置模式 */
    gpio_mode_set(cfg->port, mode, pupd, cfg->pin);

    /* 输出引脚设置推挽/开漏 + 速率 */
    if (HAL_GPIO_DIR_OUTPUT == cfg->direction) {
        uint8_t otype = (HAL_GPIO_OTYPE_OD == cfg->otype)
                          ? GPIO_OTYPE_OD : GPIO_OTYPE_PP;
        gpio_output_options_set(cfg->port, otype,
                                GPIO_OSPEED_50MHZ, cfg->pin);
    }

    /* 保存配置 */
    inst->port        = cfg->port;
    inst->pin         = cfg->pin;
    inst->direction   = cfg->direction;
    inst->int_cb      = NULL;
    inst->int_ctx     = NULL;
    inst->initialized = true;

    return HAL_OK;
}

/**
 * @brief  设置 GPIO 输出电平
 * @param  inst   GPIO 实例 (不可为 NULL)
 * @param  value  true=高电平, false=低电平
 * @return hal_status_t
 */
hal_status_t hal_gpio_write(hal_gpio_inst_t *inst, bool value)
{
    /* ---- validate ---- */
    if (NULL == inst)          { return HAL_ERR_PARAM;    }
    if (!inst->initialized)    { return HAL_ERR_NOT_INIT; }

    /* ---- process ---- */
    if (value) {
        gpio_bit_set(inst->port, inst->pin);
    } else {
        gpio_bit_reset(inst->port, inst->pin);
    }

    return HAL_OK;
}

/**
 * @brief  读取 GPIO 引脚电平
 * @param  inst  GPIO 实例 (不可为 NULL)
 * @return true=高电平, false=低电平
 */
bool hal_gpio_read(hal_gpio_inst_t *inst)
{
    /* ---- validate ---- */
    if (NULL == inst || !inst->initialized) {
        return false;
    }

    /* ---- process ---- */
    if (HAL_GPIO_DIR_INPUT == inst->direction) {
        return (RESET != gpio_input_bit_get(inst->port, inst->pin));
    } else {
        return (RESET != gpio_output_bit_get(inst->port, inst->pin));
    }
}

/**
 * @brief  翻转 GPIO 输出电平
 * @param  inst  GPIO 实例 (不可为 NULL)
 * @return hal_status_t
 */
hal_status_t hal_gpio_toggle(hal_gpio_inst_t *inst)
{
    /* ---- validate ---- */
    if (NULL == inst)          { return HAL_ERR_PARAM;    }
    if (!inst->initialized)    { return HAL_ERR_NOT_INIT; }

    /* ---- process ---- */
    gpio_bit_toggle(inst->port, inst->pin);

    return HAL_OK;
}

/**
 * @brief  将 GPIO 设为模拟输入模式（低功耗）
 * @param  inst  GPIO 实例 (不可为 NULL)
 * @return hal_status_t
 */
hal_status_t hal_gpio_set_analog(hal_gpio_inst_t *inst)
{
    /* ---- validate ---- */
    if (NULL == inst)          { return HAL_ERR_PARAM;    }
    if (!inst->initialized)    { return HAL_ERR_NOT_INIT; }

    /* ---- process ---- */
    gpio_mode_set(inst->port, GPIO_MODE_ANALOG,
                  GPIO_PUPD_NONE, inst->pin);

    return HAL_OK;
}

/**
 * @brief  注册 GPIO 中断回调
 * @param  inst  GPIO 实例 (不可为 NULL)
 * @param  type  中断触发类型
 * @param  cb    回调函数 (不可为 NULL)
 * @param  ctx   用户上下文 (可为 NULL)
 * @return hal_status_t
 */
hal_status_t hal_gpio_register_interrupt(hal_gpio_inst_t *inst,
                                          hal_gpio_int_type_t type,
                                          hal_callback_t cb,
                                          void *ctx)
{
    /* ---- validate ---- */
    if (NULL == inst || NULL == cb) { return HAL_ERR_PARAM;    }
    if (!inst->initialized)         { return HAL_ERR_NOT_INIT; }

    /* ---- process ---- */
    uint8_t  pin_idx  = pin_to_index(inst->pin);
    uint8_t  exti_src = PORT_TO_EXTI_SRC(inst->port);

    /* 使能 SYSCFG 时钟 */
    rcu_periph_clock_enable(RCU_SYSCFG);

    /* 连接 GPIO 到 EXTI 线 */
    syscfg_exti_line_config(exti_src, (uint8_t)pin_idx);

    /* 配置 EXTI 触发类型 */
    exti_line_enum exti_line = (exti_line_enum)BIT(pin_idx);
    exti_init(exti_line,
              EXTI_INTERRUPT,
              (HAL_GPIO_INT_RISING == type)  ? EXTI_TRIG_RISING  :
              (HAL_GPIO_INT_FALLING == type) ? EXTI_TRIG_FALLING :
                                                EXTI_TRIG_BOTH);

    /* 清除中断标志 */
    exti_interrupt_flag_clear(exti_line);

    /* 保存回调 */
    s_exti_cb[pin_idx]  = cb;
    s_exti_ctx[pin_idx] = ctx;
    inst->int_cb  = cb;
    inst->int_ctx = ctx;

    /* 使能 NVIC */
    nvic_irq_enable(pin_to_exti_irqn(pin_idx), 2U);

    return HAL_OK;
}

/* ==================== EXTI 中断处理 ==================== */

/**
 * @brief  通用 EXTI IRQ 分发
 * @param  start  起始引脚序号
 * @param  end    结束引脚序号 (含)
 * @return None
 */
static void exti_irq_dispatch(uint8_t start, uint8_t end)
{
    for (uint8_t i = start; i <= end; i++) {
        exti_line_enum line = (exti_line_enum)BIT(i);
        if (RESET != exti_interrupt_flag_get(line)) {
            exti_interrupt_flag_clear(line);
            if (NULL != s_exti_cb[i]) {
                s_exti_cb[i](s_exti_ctx[i]);
            }
        }
    }
}

/** @brief EXTI0 中断处理 */
void EXTI0_IRQHandler(void)
{
    exti_irq_dispatch(0U, 0U);
}

/** @brief EXTI1 中断处理 */
void EXTI1_IRQHandler(void)
{
    exti_irq_dispatch(1U, 1U);
}

/** @brief EXTI2 中断处理 */
void EXTI2_IRQHandler(void)
{
    exti_irq_dispatch(2U, 2U);
}

/** @brief EXTI3 中断处理 */
void EXTI3_IRQHandler(void)
{
    exti_irq_dispatch(3U, 3U);
}

/** @brief EXTI4 中断处理 */
void EXTI4_IRQHandler(void)
{
    exti_irq_dispatch(4U, 4U);
}

/** @brief EXTI5~9 中断处理 */
void EXTI5_9_IRQHandler(void)
{
    exti_irq_dispatch(5U, 9U);
}

/** @brief EXTI10~15 中断处理 */
void EXTI10_15_IRQHandler(void)
{
    exti_irq_dispatch(10U, 15U);
}
