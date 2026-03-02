/**
  ******************************************************************************
  * @file    hal_uart_gd32.c
  * @brief   UART HAL 实现 — GD32L23x 平台
  * @note    移植时仅需修改本文件
  ******************************************************************************
  */

/* Private includes ----------------------------------------------------------*/
#include "gd32l23x.h"
#include "hal_uart.h"

/* Private define ------------------------------------------------------------*/
#define HAL_UART_MAX_INSTANCES      (2U)

/* Private typedef -----------------------------------------------------------*/

/** @brief 接收回调类型 (带字节参数) */
typedef void (*uart_rx_byte_cb_t)(uint8_t byte, void *ctx);

/** @brief UART 不透明实例内部结构 */
struct hal_uart_inst {
    uint32_t            periph;         /**< USART 外设基址          */
    rcu_periph_enum     rcu_periph;     /**< RCU 时钟枚举            */
    uint32_t            tx_port;        /**< TX GPIO 端口            */
    uint32_t            tx_pin;         /**< TX GPIO 引脚            */
    uint32_t            rx_port;        /**< RX GPIO 端口            */
    uint32_t            rx_pin;         /**< RX GPIO 引脚            */
    uint32_t            af_idx;         /**< GPIO 复用功能编号        */
    rcu_periph_enum     rcu_gpio_tx;    /**< TX GPIO RCU 时钟        */
    rcu_periph_enum     rcu_gpio_rx;    /**< RX GPIO RCU 时钟        */
    IRQn_Type           irqn;           /**< USART IRQ 编号          */
    uart_rx_byte_cb_t   rx_byte_cb;     /**< 单字节接收回调          */
    hal_callback_t      idle_cb;        /**< 空闲中断回调            */
    void               *rx_ctx;         /**< 接收回调上下文          */
    void               *idle_ctx;       /**< 空闲回调上下文          */
    bool                initialized;    /**< 初始化标志              */
};

/* Private variables ---------------------------------------------------------*/

/** @brief USART0 实例 (PA9/PA10, AF7) */
static struct hal_uart_inst s_uart0_inst = {
    .periph     = USART0,
    .rcu_periph = RCU_USART0,
    .tx_port    = GPIOA,
    .tx_pin     = GPIO_PIN_9,
    .rx_port    = GPIOA,
    .rx_pin     = GPIO_PIN_10,
    .af_idx     = GPIO_AF_7,
    .rcu_gpio_tx = RCU_GPIOA,
    .rcu_gpio_rx = RCU_GPIOA,
    .irqn       = USART0_IRQn,
    .rx_byte_cb = NULL,
    .idle_cb    = NULL,
    .rx_ctx     = NULL,
    .idle_ctx   = NULL,
    .initialized = false
};

/** @brief USART1 实例 (PA2/PA3, AF7) */
static struct hal_uart_inst s_uart1_inst = {
    .periph     = USART1,
    .rcu_periph = RCU_USART1,
    .tx_port    = GPIOA,
    .tx_pin     = GPIO_PIN_2,
    .rx_port    = GPIOA,
    .rx_pin     = GPIO_PIN_3,
    .af_idx     = GPIO_AF_7,
    .rcu_gpio_tx = RCU_GPIOA,
    .rcu_gpio_rx = RCU_GPIOA,
    .irqn       = USART1_IRQn,
    .rx_byte_cb = NULL,
    .idle_cb    = NULL,
    .rx_ctx     = NULL,
    .idle_ctx   = NULL,
    .initialized = false
};

/** @brief 对外暴露实例指针 */
hal_uart_inst_t *const g_hal_uart0 = &s_uart0_inst;
hal_uart_inst_t *const g_hal_uart1 = &s_uart1_inst;

/* Private function prototypes -----------------------------------------------*/
static void uart_irq_handler(struct hal_uart_inst *inst);

/* Private user code ---------------------------------------------------------*/

/* ==================== 公共接口实现 ==================== */

/**
 * @brief  初始化 UART 外设
 * @param  inst  UART 实例 (不可为 NULL)
 * @param  cfg   UART 配置 (不可为 NULL)
 * @return hal_status_t
 */
hal_status_t hal_uart_init(hal_uart_inst_t *inst,
                            const hal_uart_config_t *cfg)
{
    /* ---- validate ---- */
    if (NULL == inst || NULL == cfg) {
        return HAL_ERR_PARAM;
    }

    /* ---- process ---- */

    /* 使能 GPIO 和 USART 时钟 */
    rcu_periph_clock_enable(inst->rcu_gpio_tx);
    rcu_periph_clock_enable(inst->rcu_gpio_rx);
    rcu_periph_clock_enable(inst->rcu_periph);

    /* 配置 TX 引脚: 复用推挽 */
    gpio_af_set(inst->tx_port, inst->af_idx, inst->tx_pin);
    gpio_mode_set(inst->tx_port, GPIO_MODE_AF,
                  GPIO_PUPD_PULLUP, inst->tx_pin);
    gpio_output_options_set(inst->tx_port, GPIO_OTYPE_PP,
                            GPIO_OSPEED_10MHZ, inst->tx_pin);

    /* 配置 RX 引脚: 复用输入上拉 */
    gpio_af_set(inst->rx_port, inst->af_idx, inst->rx_pin);
    gpio_mode_set(inst->rx_port, GPIO_MODE_AF,
                  GPIO_PUPD_PULLUP, inst->rx_pin);

    /* 复位 USART */
    usart_deinit(inst->periph);

    /* 配置波特率 */
    usart_baudrate_set(inst->periph, cfg->baudrate);

    /* 数据位 */
    if (HAL_UART_DATA_9BIT == cfg->data_bits) {
        usart_word_length_set(inst->periph, USART_WL_9BIT);
    } else {
        usart_word_length_set(inst->periph, USART_WL_8BIT);
    }

    /* 停止位 */
    if (HAL_UART_STOP_2 == cfg->stop_bits) {
        usart_stop_bit_set(inst->periph, USART_STB_2BIT);
    } else {
        usart_stop_bit_set(inst->periph, USART_STB_1BIT);
    }

    /* 校验位 */
    switch (cfg->parity) {
    case HAL_UART_PARITY_EVEN:
        usart_parity_config(inst->periph, USART_PM_EVEN);
        break;
    case HAL_UART_PARITY_ODD:
        usart_parity_config(inst->periph, USART_PM_ODD);
        break;
    default:
        usart_parity_config(inst->periph, USART_PM_NONE);
        break;
    }

    /* 使能收发 */
    usart_transmit_config(inst->periph, USART_TRANSMIT_ENABLE);
    usart_receive_config(inst->periph, USART_RECEIVE_ENABLE);

    /* 使能 USART */
    usart_enable(inst->periph);

    inst->initialized = true;

    return HAL_OK;
}

/**
 * @brief  反初始化 UART 外设
 * @param  inst  UART 实例 (不可为 NULL)
 * @return hal_status_t
 */
hal_status_t hal_uart_deinit(hal_uart_inst_t *inst)
{
    /* ---- validate ---- */
    if (NULL == inst) { return HAL_ERR_PARAM; }

    /* ---- process ---- */
    usart_disable(inst->periph);
    usart_deinit(inst->periph);
    inst->initialized = false;

    return HAL_OK;
}

/**
 * @brief  UART 阻塞发送
 * @param  inst      UART 实例 (不可为 NULL)
 * @param  p_data    发送缓冲区 (不可为 NULL)
 * @param  len       数据长度 (字节)
 * @param  timeout   超时 (ms), 0 = 无限等待
 * @return hal_status_t
 */
hal_status_t hal_uart_send(hal_uart_inst_t *inst,
                            const uint8_t *p_data,
                            uint16_t len,
                            uint32_t timeout)
{
    /* ---- validate ---- */
    if (NULL == inst || NULL == p_data) { return HAL_ERR_PARAM;    }
    if (!inst->initialized)             { return HAL_ERR_NOT_INIT; }
    if (0U == len)                      { return HAL_OK;           }

    /* ---- process ---- */
    (void)timeout;  /* TODO: 实现超时机制 */

    for (uint16_t i = 0U; i < len; i++) {
        /* 等待发送缓冲区空 */
        while (RESET == usart_flag_get(inst->periph, USART_FLAG_TBE)) {
            /* 忙等待 — 短时发送可接受 */
        }
        usart_data_transmit(inst->periph, (uint32_t)p_data[i]);
    }

    /* 等待传输完成 */
    while (RESET == usart_flag_get(inst->periph, USART_FLAG_TC)) {
        /* 等待 TC 标志 */
    }

    return HAL_OK;
}

/**
 * @brief  UART 阻塞接收
 * @param  inst      UART 实例 (不可为 NULL)
 * @param  p_data    接收缓冲区 (不可为 NULL)
 * @param  len       数据长度 (字节)
 * @param  timeout   超时 (ms), 0 = 无限等待
 * @return hal_status_t
 */
hal_status_t hal_uart_recv(hal_uart_inst_t *inst,
                            uint8_t *p_data,
                            uint16_t len,
                            uint32_t timeout)
{
    /* ---- validate ---- */
    if (NULL == inst || NULL == p_data) { return HAL_ERR_PARAM;    }
    if (!inst->initialized)             { return HAL_ERR_NOT_INIT; }
    if (0U == len)                      { return HAL_OK;           }

    /* ---- process ---- */
    (void)timeout;  /* TODO: 实现超时机制 */

    for (uint16_t i = 0U; i < len; i++) {
        while (RESET == usart_flag_get(inst->periph, USART_FLAG_RBNE)) {
            /* 等待接收数据 */
        }
        p_data[i] = (uint8_t)(usart_data_receive(inst->periph) & 0xFFU);
    }

    return HAL_OK;
}

/**
 * @brief  注册 UART 异步接收回调
 * @param  inst  UART 实例 (不可为 NULL)
 * @param  cb    回调函数 (不可为 NULL)
 * @param  ctx   用户上下文 (可为 NULL)
 * @return hal_status_t
 */
hal_status_t hal_uart_register_rx_callback(hal_uart_inst_t *inst,
                                            hal_callback_t cb,
                                            void *ctx)
{
    /* ---- validate ---- */
    if (NULL == inst || NULL == cb) { return HAL_ERR_PARAM;    }
    if (!inst->initialized)         { return HAL_ERR_NOT_INIT; }

    /* ---- process ---- */
    /* 注: 实际使用的回调类型为 uart_rx_byte_cb_t,
     *     这里做类型转换以兼容 hal_callback_t 统一签名 */
    inst->rx_byte_cb = NULL;   /* 暂不启用字节回调 */
    inst->rx_ctx     = ctx;

    /* 使能 RBNE 中断 */
    usart_interrupt_enable(inst->periph, USART_INT_RBNE);
    nvic_irq_enable(inst->irqn, 1U);

    /* 将通用回调存到 idle_cb 槽位 (接收完成通知) */
    inst->idle_cb  = cb;
    inst->idle_ctx = ctx;

    /* 使能空闲中断 */
    usart_interrupt_enable(inst->periph, USART_INT_IDLE);

    return HAL_OK;
}

/* ==================== 中断处理 ==================== */

/**
 * @brief  通用 UART IRQ 处理
 * @param  inst  UART 实例
 * @return None
 */
static void uart_irq_handler(struct hal_uart_inst *inst)
{
    /* RBNE: 接收缓冲区非空 */
    if (RESET != usart_interrupt_flag_get(inst->periph,
                                           USART_INT_FLAG_RBNE)) {
        uint8_t byte = (uint8_t)(usart_data_receive(inst->periph)
                                  & 0xFFU);
        if (NULL != inst->rx_byte_cb) {
            inst->rx_byte_cb(byte, inst->rx_ctx);
        }
    }

    /* IDLE: 空闲帧检测 */
    if (RESET != usart_interrupt_flag_get(inst->periph,
                                           USART_INT_FLAG_IDLE)) {
        /* 读取 STAT + DATA 清除空闲标志 */
        (void)usart_data_receive(inst->periph);

        if (NULL != inst->idle_cb) {
            inst->idle_cb(inst->idle_ctx);
        }
    }
}

/** @brief USART0 中断处理 */
void USART0_IRQHandler(void)
{
    uart_irq_handler(&s_uart0_inst);
}

/** @brief USART1 中断处理 */
void USART1_IRQHandler(void)
{
    uart_irq_handler(&s_uart1_inst);
}
