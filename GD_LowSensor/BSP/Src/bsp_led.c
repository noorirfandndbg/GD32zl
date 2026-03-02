/**
  ******************************************************************************
  * @file    bsp_led.c
  * @brief   三色 LED 状态指示模块实现
  * @note    通过 GPIO 控制 3 个独立 LED, 支持多种闪烁模式
  ******************************************************************************
  */

/* Private includes ----------------------------------------------------------*/
#include "bsp_led.h"
#include "gd32l23x.h"

/* Private define ------------------------------------------------------------*/

/*
 * LED GPIO 定义 — 根据实际原理图修改
 *
 * TODO: 根据最终硬件原理图调整端口/引脚号
 */

/** @brief LED_BLE (PB5) GPIO */
#define LED_BLE_PORT            GPIOB
#define LED_BLE_PIN             GPIO_PIN_5
#define LED_BLE_RCU             RCU_GPIOB

/** @brief LED_ERR (PB6) GPIO */
#define LED_ERR_PORT            GPIOB
#define LED_ERR_PIN             GPIO_PIN_6
#define LED_ERR_RCU             RCU_GPIOB

/** @brief LED_WAKEUP (PB7) GPIO */
#define LED_WAKEUP_PORT         GPIOB
#define LED_WAKEUP_PIN          GPIO_PIN_7
#define LED_WAKEUP_RCU          RCU_GPIOB

/** @brief LED 有效电平 (true = 低电平点亮) */
#define LED_ACTIVE_LOW          (true)

/** @brief 闪烁周期定义 (单位: tick, 1 tick = 10ms) */
#define BLINK_SLOW_HALF_PERIOD  (50U)    /**< 慢闪半周期 500ms (1Hz) */
#define BLINK_FAST_HALF_PERIOD  (10U)    /**< 快闪半周期 100ms (5Hz) */

/** @brief SOS 模式时间定义 (dot=100ms, dash=300ms, gap_element=100ms) */
#define SOS_DOT_TICKS           (10U)    /**< 短亮 100ms */
#define SOS_DASH_TICKS          (30U)    /**< 长亮 300ms */
#define SOS_ELEMENT_GAP_TICKS   (10U)    /**< 元素间隔 100ms */
#define SOS_LETTER_GAP_TICKS    (30U)    /**< 字母间隔 300ms */
#define SOS_WORD_GAP_TICKS      (70U)    /**< 循环间隔 700ms */

/* Private typedef -----------------------------------------------------------*/

/** @brief LED 硬件配置 */
typedef struct {
    uint32_t          port;     /**< GPIO 端口   */
    uint32_t          pin;      /**< GPIO 引脚   */
    rcu_periph_enum   rcu;      /**< GPIO 时钟   */
} led_hw_t;

/** @brief LED 运行状态 */
typedef struct {
    bsp_led_mode_t    mode;         /**< 当前模式       */
    uint32_t          tick_cnt;     /**< 模式内 tick 计数*/
    uint8_t           sos_step;     /**< SOS 步进索引    */
    bool              on;           /**< 当前亮灭状态    */
} led_state_t;

/* Private variables ---------------------------------------------------------*/

/** @brief LED 硬件配置表 */
static const led_hw_t s_led_hw[BSP_LED_MAX] = {
    [BSP_LED_BLE]    = { LED_BLE_PORT,    LED_BLE_PIN,    LED_BLE_RCU    },
    [BSP_LED_ERR]    = { LED_ERR_PORT,    LED_ERR_PIN,    LED_ERR_RCU    },
    [BSP_LED_WAKEUP] = { LED_WAKEUP_PORT, LED_WAKEUP_PIN, LED_WAKEUP_RCU }
};

/** @brief LED 状态 */
static led_state_t s_led_state[BSP_LED_MAX];

/** @brief 模块初始化标志 */
static bool s_inited = false;

/*
 * SOS 模式序列模板: S(···) O(---) S(···)
 * 每个元素: {持续 tick, 是否亮}
 */
typedef struct {
    uint8_t ticks;
    bool    on;
} sos_element_t;

/** @brief SOS 序列 (S=···  O=---  S=···) + 循环间隔 */
static const sos_element_t s_sos_seq[] = {
    /* S: · · · */
    { SOS_DOT_TICKS,         true  },
    { SOS_ELEMENT_GAP_TICKS, false },
    { SOS_DOT_TICKS,         true  },
    { SOS_ELEMENT_GAP_TICKS, false },
    { SOS_DOT_TICKS,         true  },
    { SOS_LETTER_GAP_TICKS,  false },
    /* O: — — — */
    { SOS_DASH_TICKS,        true  },
    { SOS_ELEMENT_GAP_TICKS, false },
    { SOS_DASH_TICKS,        true  },
    { SOS_ELEMENT_GAP_TICKS, false },
    { SOS_DASH_TICKS,        true  },
    { SOS_LETTER_GAP_TICKS,  false },
    /* S: · · · */
    { SOS_DOT_TICKS,         true  },
    { SOS_ELEMENT_GAP_TICKS, false },
    { SOS_DOT_TICKS,         true  },
    { SOS_ELEMENT_GAP_TICKS, false },
    { SOS_DOT_TICKS,         true  },
    /* 循环间隔 */
    { SOS_WORD_GAP_TICKS,    false }
};

#define SOS_SEQ_LEN  (sizeof(s_sos_seq) / sizeof(s_sos_seq[0]))

/* Private function prototypes -----------------------------------------------*/
static void led_hw_set(bsp_led_id_t id, bool on);

/* Private user code ---------------------------------------------------------*/

/**
 * @brief  设置 LED 物理亮灭
 * @param  id  LED 标识
 * @param  on  true=点亮, false=熄灭
 */
static void led_hw_set(bsp_led_id_t id, bool on)
{
    const led_hw_t *p_hw = &s_led_hw[id];

    /* 低电平点亮时取反 */
    bool level = LED_ACTIVE_LOW ? !on : on;

    if (level) {
        gpio_bit_set(p_hw->port, p_hw->pin);
    } else {
        gpio_bit_reset(p_hw->port, p_hw->pin);
    }
}

/* ==================== 公共接口实现 ==================== */

/**
 * @brief  初始化所有 LED GPIO
 * @return hal_status_t
 */
hal_status_t bsp_led_init(void)
{
    uint8_t i;

    for (i = 0U; i < (uint8_t)BSP_LED_MAX; i++) {
        const led_hw_t *p_hw = &s_led_hw[i];

        /* 使能 GPIO 时钟 */
        rcu_periph_clock_enable(p_hw->rcu);

        /* 推挽输出, 无上下拉, 50MHz */
        gpio_mode_set(p_hw->port, GPIO_MODE_OUTPUT,
                      GPIO_PUPD_NONE, p_hw->pin);
        gpio_output_options_set(p_hw->port, GPIO_OTYPE_PP,
                                GPIO_OSPEED_50MHZ, p_hw->pin);

        /* 初始状态: 关闭 */
        led_hw_set((bsp_led_id_t)i, false);

        /* 清零状态 */
        s_led_state[i].mode     = BSP_LED_MODE_OFF;
        s_led_state[i].tick_cnt = 0U;
        s_led_state[i].sos_step = 0U;
        s_led_state[i].on       = false;
    }

    s_inited = true;
    return HAL_OK;
}

/**
 * @brief  设置指定 LED 的闪烁模式
 * @param  id    LED 标识
 * @param  mode  闪烁模式
 * @return hal_status_t
 */
hal_status_t bsp_led_set(bsp_led_id_t id, bsp_led_mode_t mode)
{
    /* ---- validate ---- */
    if (id >= BSP_LED_MAX) {
        return HAL_ERR_PARAM;
    }
    if (!s_inited) {
        return HAL_ERR_NOT_INIT;
    }

    /* ---- process ---- */
    led_state_t *p_st = &s_led_state[id];

    /* 模式切换时复位计数器 */
    if (p_st->mode != mode) {
        p_st->mode     = mode;
        p_st->tick_cnt = 0U;
        p_st->sos_step = 0U;

        /* 立即处理静态模式 */
        switch (mode) {
        case BSP_LED_MODE_OFF:
            led_hw_set(id, false);
            p_st->on = false;
            break;
        case BSP_LED_MODE_ON:
            led_hw_set(id, true);
            p_st->on = true;
            break;
        default:
            /* 动态模式由 bsp_led_tick() 驱动 */
            break;
        }
    }

    return HAL_OK;
}

/**
 * @brief  关闭所有 LED
 */
void bsp_led_all_off(void)
{
    uint8_t i;

    for (i = 0U; i < (uint8_t)BSP_LED_MAX; i++) {
        led_hw_set((bsp_led_id_t)i, false);
        s_led_state[i].mode     = BSP_LED_MODE_OFF;
        s_led_state[i].tick_cnt = 0U;
        s_led_state[i].sos_step = 0U;
        s_led_state[i].on       = false;
    }
}

/**
 * @brief  LED 周期处理函数
 * @note   以 10ms 间隔调用, 处理闪烁模式状态机
 */
void bsp_led_tick(void)
{
    uint8_t i;

    if (!s_inited) {
        return;
    }

    for (i = 0U; i < (uint8_t)BSP_LED_MAX; i++) {
        led_state_t *p_st = &s_led_state[i];

        switch (p_st->mode) {
        case BSP_LED_MODE_OFF:
        case BSP_LED_MODE_ON:
            /* 静态模式无需处理 */
            break;

        case BSP_LED_MODE_BLINK_SLOW:
            p_st->tick_cnt++;
            if (p_st->tick_cnt >= BLINK_SLOW_HALF_PERIOD) {
                p_st->tick_cnt = 0U;
                p_st->on = !p_st->on;
                led_hw_set((bsp_led_id_t)i, p_st->on);
            }
            break;

        case BSP_LED_MODE_BLINK_FAST:
            p_st->tick_cnt++;
            if (p_st->tick_cnt >= BLINK_FAST_HALF_PERIOD) {
                p_st->tick_cnt = 0U;
                p_st->on = !p_st->on;
                led_hw_set((bsp_led_id_t)i, p_st->on);
            }
            break;

        case BSP_LED_MODE_BLINK_SOS: {
            const sos_element_t *p_elem =
                &s_sos_seq[p_st->sos_step];

            /* 首次进入当前步骤时设置亮灭 */
            if (0U == p_st->tick_cnt) {
                p_st->on = p_elem->on;
                led_hw_set((bsp_led_id_t)i, p_st->on);
            }

            p_st->tick_cnt++;

            if (p_st->tick_cnt >= p_elem->ticks) {
                p_st->tick_cnt = 0U;
                p_st->sos_step++;
                if (p_st->sos_step >= SOS_SEQ_LEN) {
                    p_st->sos_step = 0U;
                }
            }
            break;
        }

        default:
            break;
        }
    }
}
