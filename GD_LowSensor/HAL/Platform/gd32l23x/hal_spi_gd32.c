/**
  ******************************************************************************
  * @file    hal_spi_gd32.c
  * @brief   SPI HAL 实现 — GD32L23x 平台
  * @note    移植时仅需修改本文件
  ******************************************************************************
  */

/* Private includes ----------------------------------------------------------*/
#include "gd32l23x.h"
#include "hal_spi.h"

/* Private define ------------------------------------------------------------*/

/** @brief SPI 传输默认超时循环计数 */
#define SPI_TIMEOUT_DEFAULT     (0xFFFFU)

/* Private typedef -----------------------------------------------------------*/

/** @brief SPI 不透明实例内部结构 */
struct hal_spi_inst {
    uint32_t        spi_periph;     /**< GD32 SPI 外设: SPI0 / SPI1   */
    rcu_periph_enum rcu_spi;        /**< SPI RCU 时钟枚举              */
    rcu_periph_enum rcu_gpio;       /**< GPIO RCU 时钟枚举             */
    uint32_t        gpio_port;      /**< SCK/MOSI/MISO GPIO 端口       */
    uint32_t        sck_pin;        /**< SCK 引脚                      */
    uint32_t        mosi_pin;       /**< MOSI 引脚                     */
    uint32_t        miso_pin;       /**< MISO 引脚                     */
    uint32_t        cs_port;        /**< CS GPIO 端口                  */
    uint32_t        cs_pin;         /**< CS GPIO 引脚                  */
    uint32_t        af_idx;         /**< GPIO 复用功能编号             */
    bool            initialized;    /**< 初始化标志                    */
};

/* Private variables ---------------------------------------------------------*/

/** @brief SPI0 实例 (PA5=SCK, PA6=MISO, PA7=MOSI, PA4=CS, AF5) */
static struct hal_spi_inst s_spi0_inst = {
    .spi_periph  = SPI0,
    .rcu_spi     = RCU_SPI0,
    .rcu_gpio    = RCU_GPIOA,
    .gpio_port   = GPIOA,
    .sck_pin     = GPIO_PIN_5,
    .mosi_pin    = GPIO_PIN_7,
    .miso_pin    = GPIO_PIN_6,
    .cs_port     = GPIOA,
    .cs_pin      = GPIO_PIN_4,
    .af_idx      = GPIO_AF_5,
    .initialized = false
};

/** @brief SPI1 实例 (PB13=SCK, PB14=MISO, PB15=MOSI, PB12=CS, AF5) */
static struct hal_spi_inst s_spi1_inst = {
    .spi_periph  = SPI1,
    .rcu_spi     = RCU_SPI1,
    .rcu_gpio    = RCU_GPIOB,
    .gpio_port   = GPIOB,
    .sck_pin     = GPIO_PIN_13,
    .mosi_pin    = GPIO_PIN_15,
    .miso_pin    = GPIO_PIN_14,
    .cs_port     = GPIOB,
    .cs_pin      = GPIO_PIN_12,
    .af_idx      = GPIO_AF_5,
    .initialized = false
};

/** @brief 对外暴露实例指针 */
hal_spi_inst_t *const g_hal_spi0 = &s_spi0_inst;
hal_spi_inst_t *const g_hal_spi1 = &s_spi1_inst;

/* Private function prototypes -----------------------------------------------*/
static uint32_t speed_to_prescaler(uint32_t speed_hz);
static uint32_t mode_to_ck(hal_spi_mode_t mode);

/* Private user code ---------------------------------------------------------*/

/**
 * @brief  速率映射 — 将 Hz 转换为 GD32 SPI 分频系数
 * @param  speed_hz  目标频率 (Hz)
 * @return SPI_PSC_x 宏
 */
static uint32_t speed_to_prescaler(uint32_t speed_hz)
{
    /* APB2 时钟 64 MHz, SPI 分频: 2/4/8/16/32/64/128/256 */
    uint32_t apb_clk = 64000000UL;

    if (speed_hz >= apb_clk / 2U)   { return SPI_PSC_2;   }
    if (speed_hz >= apb_clk / 4U)   { return SPI_PSC_4;   }
    if (speed_hz >= apb_clk / 8U)   { return SPI_PSC_8;   }
    if (speed_hz >= apb_clk / 16U)  { return SPI_PSC_16;  }
    if (speed_hz >= apb_clk / 32U)  { return SPI_PSC_32;  }
    if (speed_hz >= apb_clk / 64U)  { return SPI_PSC_64;  }
    if (speed_hz >= apb_clk / 128U) { return SPI_PSC_128; }
    return SPI_PSC_256;
}

/**
 * @brief  SPI 模式转 GD32 时钟极性/相位
 * @param  mode  HAL SPI 模式
 * @return SPI_CK_PL_xxx_PH_xEDGE 宏
 */
static uint32_t mode_to_ck(hal_spi_mode_t mode)
{
    switch (mode) {
    case HAL_SPI_MODE_0: return SPI_CK_PL_LOW_PH_1EDGE;
    case HAL_SPI_MODE_1: return SPI_CK_PL_LOW_PH_2EDGE;
    case HAL_SPI_MODE_2: return SPI_CK_PL_HIGH_PH_1EDGE;
    case HAL_SPI_MODE_3: return SPI_CK_PL_HIGH_PH_2EDGE;
    default:             return SPI_CK_PL_LOW_PH_1EDGE;
    }
}

/* ==================== 公共接口实现 ==================== */

/**
 * @brief  初始化 SPI 外设
 * @param  inst  SPI 实例 (不可为 NULL)
 * @param  cfg   SPI 配置 (不可为 NULL)
 * @return hal_status_t
 */
hal_status_t hal_spi_init(hal_spi_inst_t *inst,
                           const hal_spi_config_t *cfg)
{
    /* ---- validate ---- */
    if (NULL == inst || NULL == cfg) {
        return HAL_ERR_PARAM;
    }

    /* ---- process ---- */
    spi_parameter_struct spi_param;

    /* 使能时钟 */
    rcu_periph_clock_enable(inst->rcu_gpio);
    rcu_periph_clock_enable(inst->rcu_spi);

    /* 配置 SCK / MOSI: 复用推挽 */
    gpio_af_set(inst->gpio_port, inst->af_idx, inst->sck_pin);
    gpio_af_set(inst->gpio_port, inst->af_idx, inst->mosi_pin);
    gpio_mode_set(inst->gpio_port, GPIO_MODE_AF,
                  GPIO_PUPD_NONE, inst->sck_pin | inst->mosi_pin);
    gpio_output_options_set(inst->gpio_port, GPIO_OTYPE_PP,
                            GPIO_OSPEED_50MHZ,
                            inst->sck_pin | inst->mosi_pin);

    /* 配置 MISO: 复用输入 */
    gpio_af_set(inst->gpio_port, inst->af_idx, inst->miso_pin);
    gpio_mode_set(inst->gpio_port, GPIO_MODE_AF,
                  GPIO_PUPD_NONE, inst->miso_pin);

    /* 配置 CS: 通用输出推挽 (软件控制) */
    rcu_periph_clock_enable(
        (inst->cs_port == GPIOA) ? RCU_GPIOA :
        (inst->cs_port == GPIOB) ? RCU_GPIOB :
        (inst->cs_port == GPIOC) ? RCU_GPIOC :
                                    RCU_GPIOD);
    gpio_mode_set(inst->cs_port, GPIO_MODE_OUTPUT,
                  GPIO_PUPD_NONE, inst->cs_pin);
    gpio_output_options_set(inst->cs_port, GPIO_OTYPE_PP,
                            GPIO_OSPEED_50MHZ, inst->cs_pin);
    gpio_bit_set(inst->cs_port, inst->cs_pin);  /* 默认 CS 释放 */

    /* 复位 SPI */
    spi_i2s_deinit(inst->spi_periph);

    /* 填充参数结构体 */
    spi_struct_para_init(&spi_param);
    spi_param.device_mode          = SPI_MASTER;
    spi_param.trans_mode           = SPI_TRANSMODE_FULLDUPLEX;
    spi_param.frame_size           = (HAL_SPI_DATA_16BIT == cfg->data_size)
                                       ? SPI_FRAMESIZE_16BIT
                                       : SPI_FRAMESIZE_8BIT;
    spi_param.nss                  = SPI_NSS_SOFT;
    spi_param.endian               = (HAL_SPI_LSB_FIRST == cfg->bit_order)
                                       ? SPI_ENDIAN_LSB
                                       : SPI_ENDIAN_MSB;
    spi_param.clock_polarity_phase = mode_to_ck(cfg->mode);
    spi_param.prescale             = speed_to_prescaler(cfg->speed_hz);

    spi_init(inst->spi_periph, &spi_param);
    spi_enable(inst->spi_periph);

    inst->initialized = true;

    return HAL_OK;
}

/**
 * @brief  反初始化 SPI 外设
 * @param  inst  SPI 实例 (不可为 NULL)
 * @return hal_status_t
 */
hal_status_t hal_spi_deinit(hal_spi_inst_t *inst)
{
    /* ---- validate ---- */
    if (NULL == inst) { return HAL_ERR_PARAM; }

    /* ---- process ---- */
    spi_disable(inst->spi_periph);
    spi_i2s_deinit(inst->spi_periph);
    inst->initialized = false;

    return HAL_OK;
}

/**
 * @brief  SPI 全双工传输
 * @param  inst      SPI 实例 (不可为 NULL)
 * @param  p_tx      发送缓冲区 (不可为 NULL)
 * @param  p_rx      接收缓冲区 (不可为 NULL)
 * @param  len       数据长度 (字节)
 * @param  timeout   超时 (ms), 0 = 无限等待
 * @return hal_status_t
 */
hal_status_t hal_spi_transfer(hal_spi_inst_t *inst,
                               const uint8_t *p_tx,
                               uint8_t *p_rx,
                               uint16_t len,
                               uint32_t timeout)
{
    /* ---- validate ---- */
    if (NULL == inst)          { return HAL_ERR_PARAM;    }
    if (!inst->initialized)    { return HAL_ERR_NOT_INIT; }
    if (0U == len)             { return HAL_OK;           }

    /* ---- process ---- */
    (void)timeout;

    for (uint16_t i = 0U; i < len; i++) {
        /* 等待 TBE */
        while (RESET == spi_i2s_flag_get(inst->spi_periph,
                                          SPI_FLAG_TBE)) {}

        /* 发送 */
        spi_i2s_data_transmit(inst->spi_periph,
                              (NULL != p_tx) ? p_tx[i] : 0xFFU);

        /* 等待 RBNE */
        while (RESET == spi_i2s_flag_get(inst->spi_periph,
                                          SPI_FLAG_RBNE)) {}

        /* 接收 */
        uint16_t rx_data = spi_i2s_data_receive(inst->spi_periph);
        if (NULL != p_rx) {
            p_rx[i] = (uint8_t)(rx_data & 0xFFU);
        }
    }

    return HAL_OK;
}

/**
 * @brief  SPI 只写
 * @param  inst      SPI 实例 (不可为 NULL)
 * @param  p_data    发送缓冲区 (不可为 NULL)
 * @param  len       数据长度 (字节)
 * @param  timeout   超时 (ms), 0 = 无限等待
 * @return hal_status_t
 */
hal_status_t hal_spi_write(hal_spi_inst_t *inst,
                            const uint8_t *p_data,
                            uint16_t len,
                            uint32_t timeout)
{
    return hal_spi_transfer(inst, p_data, NULL, len, timeout);
}

/**
 * @brief  SPI 只读
 * @param  inst      SPI 实例 (不可为 NULL)
 * @param  p_data    接收缓冲区 (不可为 NULL)
 * @param  len       数据长度 (字节)
 * @param  timeout   超时 (ms), 0 = 无限等待
 * @return hal_status_t
 */
hal_status_t hal_spi_read(hal_spi_inst_t *inst,
                           uint8_t *p_data,
                           uint16_t len,
                           uint32_t timeout)
{
    return hal_spi_transfer(inst, NULL, p_data, len, timeout);
}
