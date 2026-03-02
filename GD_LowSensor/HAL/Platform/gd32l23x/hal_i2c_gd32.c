/**
  ******************************************************************************
  * @file    hal_i2c_gd32.c
  * @brief   I2C HAL 实现 — GD32L23x 平台
  * @note    移植时仅需修改本文件
  ******************************************************************************
  */

/* Private includes ----------------------------------------------------------*/
#include "gd32l23x.h"
#include "hal_i2c.h"

/* Private define ------------------------------------------------------------*/

/** @brief I2C 操作超时循环计数 */
#define I2C_TIMEOUT_CNT         (0x3FFFFU)

/** @brief I2C0 标准模式 100kHz 定时参数 (64MHz APB1) */
#define I2C0_TIMING_100K        (0x10805E89UL)
/** @brief I2C0 快速模式 400kHz 定时参数 (64MHz APB1) */
#define I2C0_TIMING_400K        (0x00901850UL)

/* Private typedef -----------------------------------------------------------*/

/** @brief I2C 不透明实例内部结构 */
struct hal_i2c_inst {
    uint32_t        i2c_periph;     /**< GD32 I2C 外设: I2C0 / I2C1  */
    rcu_periph_enum rcu_i2c;        /**< I2C RCU 时钟枚举             */
    rcu_periph_enum rcu_gpio;       /**< GPIO RCU 时钟枚举            */
    uint32_t        gpio_port;      /**< SCL/SDA GPIO 端口            */
    uint32_t        scl_pin;        /**< SCL 引脚                     */
    uint32_t        sda_pin;        /**< SDA 引脚                     */
    uint32_t        af_idx;         /**< GPIO 复用功能编号            */
    bool            initialized;    /**< 初始化标志                   */
};

/* Private variables ---------------------------------------------------------*/

/** @brief I2C0 实例 (PB6=SCL, PB7=SDA, AF4) */
static struct hal_i2c_inst s_i2c0_inst = {
    .i2c_periph  = I2C0,
    .rcu_i2c     = RCU_I2C0,
    .rcu_gpio    = RCU_GPIOB,
    .gpio_port   = GPIOB,
    .scl_pin     = GPIO_PIN_6,
    .sda_pin     = GPIO_PIN_7,
    .af_idx      = GPIO_AF_4,
    .initialized = false
};

/** @brief I2C1 实例 (PB10=SCL, PB11=SDA, AF4) */
static struct hal_i2c_inst s_i2c1_inst = {
    .i2c_periph  = I2C1,
    .rcu_i2c     = RCU_I2C1,
    .rcu_gpio    = RCU_GPIOB,
    .gpio_port   = GPIOB,
    .scl_pin     = GPIO_PIN_10,
    .sda_pin     = GPIO_PIN_11,
    .af_idx      = GPIO_AF_4,
    .initialized = false
};

/** @brief 对外暴露实例指针 */
hal_i2c_inst_t *const g_hal_i2c0 = &s_i2c0_inst;
hal_i2c_inst_t *const g_hal_i2c1 = &s_i2c1_inst;

/* Private function prototypes -----------------------------------------------*/
static hal_status_t i2c_wait_flag(uint32_t periph, uint32_t flag,
                                   FlagStatus status);

/* Private user code ---------------------------------------------------------*/

/**
 * @brief  等待 I2C 标志位
 * @param  periph  I2C 外设
 * @param  flag    标志位
 * @param  status  目标状态
 * @return hal_status_t
 */
static hal_status_t i2c_wait_flag(uint32_t periph, uint32_t flag,
                                   FlagStatus status)
{
    uint32_t cnt = I2C_TIMEOUT_CNT;
    while (i2c_flag_get(periph, flag) != status) {
        if (0U == cnt--) {
            return HAL_ERR_TIMEOUT;
        }
    }
    return HAL_OK;
}

/* ==================== 公共接口实现 ==================== */

/**
 * @brief  初始化 I2C 外设
 * @param  inst  I2C 实例 (不可为 NULL)
 * @param  cfg   I2C 配置 (不可为 NULL)
 * @return hal_status_t
 */
hal_status_t hal_i2c_init(hal_i2c_inst_t *inst,
                           const hal_i2c_config_t *cfg)
{
    /* ---- validate ---- */
    if (NULL == inst || NULL == cfg) {
        return HAL_ERR_PARAM;
    }

    /* ---- process ---- */

    /* 使能时钟 */
    rcu_periph_clock_enable(inst->rcu_gpio);
    rcu_periph_clock_enable(inst->rcu_i2c);

    /* 配置 SCL/SDA: 复用开漏上拉 */
    gpio_af_set(inst->gpio_port, inst->af_idx, inst->scl_pin);
    gpio_af_set(inst->gpio_port, inst->af_idx, inst->sda_pin);
    gpio_mode_set(inst->gpio_port, GPIO_MODE_AF,
                  GPIO_PUPD_PULLUP, inst->scl_pin | inst->sda_pin);
    gpio_output_options_set(inst->gpio_port, GPIO_OTYPE_OD,
                            GPIO_OSPEED_50MHZ,
                            inst->scl_pin | inst->sda_pin);

    /* 禁用 I2C */
    i2c_disable(inst->i2c_periph);

    /* 选择时序参数 */
    uint32_t timing = (cfg->speed_hz >= 400000U)
                        ? I2C0_TIMING_400K : I2C0_TIMING_100K;

    /* GD32L23x I2C 使用 timing register */
    uint32_t presc    = (timing >> 28) & 0x0FU;
    uint32_t scl_dely = (timing >> 20) & 0x0FU;
    uint32_t sda_dely = (timing >> 16) & 0x0FU;
    uint32_t sclh     = (timing >> 8) & 0xFFU;
    uint32_t scll     = timing & 0xFFU;

    i2c_timing_config(inst->i2c_periph, presc, scl_dely, sda_dely);
    i2c_master_clock_config(inst->i2c_periph, sclh, scll);

    /* 使能 I2C */
    i2c_enable(inst->i2c_periph);

    inst->initialized = true;

    return HAL_OK;
}

/**
 * @brief  反初始化 I2C 外设
 * @param  inst  I2C 实例 (不可为 NULL)
 * @return hal_status_t
 */
hal_status_t hal_i2c_deinit(hal_i2c_inst_t *inst)
{
    /* ---- validate ---- */
    if (NULL == inst) { return HAL_ERR_PARAM; }

    /* ---- process ---- */
    i2c_disable(inst->i2c_periph);
    inst->initialized = false;

    return HAL_OK;
}

/**
 * @brief  I2C 主机写
 * @param  inst      I2C 实例 (不可为 NULL)
 * @param  dev_addr  从机地址 (7 位)
 * @param  p_data    发送缓冲区 (不可为 NULL)
 * @param  len       数据长度 (字节)
 * @param  timeout   超时 (ms), 0 = 无限等待
 * @return hal_status_t
 */
hal_status_t hal_i2c_write(hal_i2c_inst_t *inst,
                            uint16_t dev_addr,
                            const uint8_t *p_data,
                            uint16_t len,
                            uint32_t timeout)
{
    hal_status_t ret;

    /* ---- validate ---- */
    if (NULL == inst || NULL == p_data) { return HAL_ERR_PARAM;    }
    if (!inst->initialized)             { return HAL_ERR_NOT_INIT; }
    if (0U == len)                      { return HAL_OK;           }

    /* ---- process ---- */
    (void)timeout;

    /* 等待总线空闲 */
    ret = i2c_wait_flag(inst->i2c_periph, I2C_FLAG_I2CBSY, RESET);
    if (HAL_OK != ret) { return ret; }

    /* 发送起始 + 地址 (写) */
    i2c_master_addressing(inst->i2c_periph,
                          (uint32_t)(dev_addr << 1U),
                          I2C_MASTER_TRANSMIT);
    i2c_transfer_byte_number_config(inst->i2c_periph, len);
    i2c_automatic_end_enable(inst->i2c_periph);
    i2c_start_on_bus(inst->i2c_periph);

    for (uint16_t i = 0U; i < len; i++) {
        ret = i2c_wait_flag(inst->i2c_periph, I2C_FLAG_TBE, SET);
        if (HAL_OK != ret) { return ret; }
        i2c_data_transmit(inst->i2c_periph, p_data[i]);
    }

    /* 等待停止条件 */
    ret = i2c_wait_flag(inst->i2c_periph, I2C_FLAG_STPDET, SET);
    i2c_flag_clear(inst->i2c_periph, I2C_FLAG_STPDET);

    return ret;
}

/**
 * @brief  I2C 主机读
 * @param  inst      I2C 实例 (不可为 NULL)
 * @param  dev_addr  从机地址 (7 位)
 * @param  p_data    接收缓冲区 (不可为 NULL)
 * @param  len       数据长度 (字节)
 * @param  timeout   超时 (ms), 0 = 无限等待
 * @return hal_status_t
 */
hal_status_t hal_i2c_read(hal_i2c_inst_t *inst,
                           uint16_t dev_addr,
                           uint8_t *p_data,
                           uint16_t len,
                           uint32_t timeout)
{
    hal_status_t ret;

    /* ---- validate ---- */
    if (NULL == inst || NULL == p_data) { return HAL_ERR_PARAM;    }
    if (!inst->initialized)             { return HAL_ERR_NOT_INIT; }
    if (0U == len)                      { return HAL_OK;           }

    /* ---- process ---- */
    (void)timeout;

    /* 等待总线空闲 */
    ret = i2c_wait_flag(inst->i2c_periph, I2C_FLAG_I2CBSY, RESET);
    if (HAL_OK != ret) { return ret; }

    /* 发送起始 + 地址 (读) */
    i2c_master_addressing(inst->i2c_periph,
                          (uint32_t)(dev_addr << 1U),
                          I2C_MASTER_RECEIVE);
    i2c_transfer_byte_number_config(inst->i2c_periph, len);
    i2c_automatic_end_enable(inst->i2c_periph);
    i2c_start_on_bus(inst->i2c_periph);

    for (uint16_t i = 0U; i < len; i++) {
        ret = i2c_wait_flag(inst->i2c_periph, I2C_FLAG_RBNE, SET);
        if (HAL_OK != ret) { return ret; }
        p_data[i] = i2c_data_receive(inst->i2c_periph);
    }

    /* 等待停止条件 */
    ret = i2c_wait_flag(inst->i2c_periph, I2C_FLAG_STPDET, SET);
    i2c_flag_clear(inst->i2c_periph, I2C_FLAG_STPDET);

    return ret;
}

/**
 * @brief  I2C 寄存器写 (先写寄存器地址再写数据)
 * @param  inst      I2C 实例 (不可为 NULL)
 * @param  dev_addr  从机地址 (7 位)
 * @param  reg_addr  寄存器地址
 * @param  p_data    发送缓冲区 (不可为 NULL)
 * @param  len       数据长度 (字节)
 * @param  timeout   超时 (ms), 0 = 无限等待
 * @return hal_status_t
 */
hal_status_t hal_i2c_mem_write(hal_i2c_inst_t *inst,
                                uint16_t dev_addr,
                                uint8_t reg_addr,
                                const uint8_t *p_data,
                                uint16_t len,
                                uint32_t timeout)
{
    hal_status_t ret;

    /* ---- validate ---- */
    if (NULL == inst || NULL == p_data) { return HAL_ERR_PARAM;    }
    if (!inst->initialized)             { return HAL_ERR_NOT_INIT; }

    /* ---- process ---- */
    (void)timeout;

    /* 等待总线空闲 */
    ret = i2c_wait_flag(inst->i2c_periph, I2C_FLAG_I2CBSY, RESET);
    if (HAL_OK != ret) { return ret; }

    /* 发送起始 + 地址 (写), 总字节数 = 1(寄存器) + len */
    i2c_master_addressing(inst->i2c_periph,
                          (uint32_t)(dev_addr << 1U),
                          I2C_MASTER_TRANSMIT);
    i2c_transfer_byte_number_config(inst->i2c_periph,
                                    (uint32_t)(1U + len));
    i2c_automatic_end_enable(inst->i2c_periph);
    i2c_start_on_bus(inst->i2c_periph);

    /* 发送寄存器地址 */
    ret = i2c_wait_flag(inst->i2c_periph, I2C_FLAG_TBE, SET);
    if (HAL_OK != ret) { return ret; }
    i2c_data_transmit(inst->i2c_periph, reg_addr);

    /* 发送数据 */
    for (uint16_t i = 0U; i < len; i++) {
        ret = i2c_wait_flag(inst->i2c_periph, I2C_FLAG_TBE, SET);
        if (HAL_OK != ret) { return ret; }
        i2c_data_transmit(inst->i2c_periph, p_data[i]);
    }

    /* 等待停止条件 */
    ret = i2c_wait_flag(inst->i2c_periph, I2C_FLAG_STPDET, SET);
    i2c_flag_clear(inst->i2c_periph, I2C_FLAG_STPDET);

    return ret;
}

/**
 * @brief  I2C 寄存器读 (先写寄存器地址再读数据)
 * @param  inst      I2C 实例 (不可为 NULL)
 * @param  dev_addr  从机地址 (7 位)
 * @param  reg_addr  寄存器地址
 * @param  p_data    接收缓冲区 (不可为 NULL)
 * @param  len       数据长度 (字节)
 * @param  timeout   超时 (ms), 0 = 无限等待
 * @return hal_status_t
 */
hal_status_t hal_i2c_mem_read(hal_i2c_inst_t *inst,
                               uint16_t dev_addr,
                               uint8_t reg_addr,
                               uint8_t *p_data,
                               uint16_t len,
                               uint32_t timeout)
{
    hal_status_t ret;

    /* ---- validate ---- */
    if (NULL == inst || NULL == p_data) { return HAL_ERR_PARAM;    }
    if (!inst->initialized)             { return HAL_ERR_NOT_INIT; }

    /* ---- process ---- */
    (void)timeout;

    /* 等待总线空闲 */
    ret = i2c_wait_flag(inst->i2c_periph, I2C_FLAG_I2CBSY, RESET);
    if (HAL_OK != ret) { return ret; }

    /* 第一阶段: 写寄存器地址 (不发送停止位) */
    i2c_master_addressing(inst->i2c_periph,
                          (uint32_t)(dev_addr << 1U),
                          I2C_MASTER_TRANSMIT);
    i2c_transfer_byte_number_config(inst->i2c_periph, 1U);
    i2c_automatic_end_disable(inst->i2c_periph);
    i2c_start_on_bus(inst->i2c_periph);

    ret = i2c_wait_flag(inst->i2c_periph, I2C_FLAG_TBE, SET);
    if (HAL_OK != ret) { return ret; }
    i2c_data_transmit(inst->i2c_periph, reg_addr);

    /* 等待 TC (传输完成, 非自动停止) */
    ret = i2c_wait_flag(inst->i2c_periph, I2C_FLAG_TC, SET);
    if (HAL_OK != ret) { return ret; }

    /* 第二阶段: 重复起始 + 读数据 */
    i2c_master_addressing(inst->i2c_periph,
                          (uint32_t)(dev_addr << 1U),
                          I2C_MASTER_RECEIVE);
    i2c_transfer_byte_number_config(inst->i2c_periph, len);
    i2c_automatic_end_enable(inst->i2c_periph);
    i2c_start_on_bus(inst->i2c_periph);

    for (uint16_t i = 0U; i < len; i++) {
        ret = i2c_wait_flag(inst->i2c_periph, I2C_FLAG_RBNE, SET);
        if (HAL_OK != ret) { return ret; }
        p_data[i] = i2c_data_receive(inst->i2c_periph);
    }

    /* 等待停止条件 */
    ret = i2c_wait_flag(inst->i2c_periph, I2C_FLAG_STPDET, SET);
    i2c_flag_clear(inst->i2c_periph, I2C_FLAG_STPDET);

    return ret;
}
