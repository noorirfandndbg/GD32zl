/**
  ******************************************************************************
  * @file    hal_flash_gd32.c
  * @brief   片内 Flash (FMC) HAL 实现 — GD32L23x 平台
  * @note    移植时仅需修改本文件
  ******************************************************************************
  */

/* Private includes ----------------------------------------------------------*/
#include "gd32l23x.h"
#include "hal_platform_defs.h"
#include "hal_flash.h"

/* Private define ------------------------------------------------------------*/

/** @brief FMC 操作超时计数 */
#define FMC_TIMEOUT_CNT         (0xFFFFU)

/* Private typedef -----------------------------------------------------------*/

/** @brief Flash 不透明实例内部结构 */
struct hal_flash_inst {
    uint32_t    base_addr;      /**< Flash 起始地址    */
    uint32_t    total_size;     /**< Flash 总大小      */
    uint32_t    page_size;      /**< Page 大小         */
    bool        initialized;    /**< 初始化标志        */
};

/* Private variables ---------------------------------------------------------*/

/** @brief Flash 实例 */
static struct hal_flash_inst s_flash_inst = {
    .base_addr   = HAL_FLASH_BASE_ADDR,
    .total_size  = HAL_FLASH_TOTAL_SIZE,
    .page_size   = HAL_FLASH_PAGE_SIZE,
    .initialized = false
};

/** @brief 对外暴露实例指针 */
hal_flash_inst_t *const g_hal_flash = &s_flash_inst;

/* Private function prototypes -----------------------------------------------*/
static hal_status_t fmc_status_to_hal(fmc_state_enum state);

/* Private user code ---------------------------------------------------------*/

/**
 * @brief  FMC 状态转 HAL 状态
 * @param  state  FMC 操作状态
 * @return hal_status_t
 */
static hal_status_t fmc_status_to_hal(fmc_state_enum state)
{
    switch (state) {
    case FMC_READY:   return HAL_OK;
    case FMC_BUSY:    return HAL_ERR_BUSY;
    case FMC_WPERR:   return HAL_ERR_IO;
    case FMC_PGAERR:  return HAL_ERR_IO;
    case FMC_PGERR:   return HAL_ERR_IO;
    case FMC_TOERR:   return HAL_ERR_TIMEOUT;
    default:          return HAL_ERR_IO;
    }
}

/* ==================== 公共接口实现 ==================== */

/**
 * @brief  初始化片内 Flash 模块
 * @param  inst  Flash 实例 (不可为 NULL)
 * @return hal_status_t
 */
hal_status_t hal_flash_init(hal_flash_inst_t *inst)
{
    /* ---- validate ---- */
    if (NULL == inst) { return HAL_ERR_PARAM; }

    /* ---- process ---- */
    inst->initialized = true;

    return HAL_OK;
}

/**
 * @brief  擦除指定页
 * @param  inst      Flash 实例 (不可为 NULL)
 * @param  address   页起始地址 (必须对齐到页边界)
 * @return hal_status_t
 */
hal_status_t hal_flash_erase_page(hal_flash_inst_t *inst,
                                   uint32_t address)
{
    /* ---- validate ---- */
    if (NULL == inst)       { return HAL_ERR_PARAM;    }
    if (!inst->initialized) { return HAL_ERR_NOT_INIT; }

    /* 地址对齐检查 */
    if (0U != (address % inst->page_size)) {
        return HAL_ERR_PARAM;
    }

    /* 范围检查 */
    if (address < inst->base_addr ||
        address >= (inst->base_addr + inst->total_size)) {
        return HAL_ERR_PARAM;
    }

    /* ---- process ---- */
    fmc_state_enum state;

    fmc_unlock();

    /* 擦除页 */
    state = fmc_page_erase(address);

    fmc_lock();

    return fmc_status_to_hal(state);
}

/**
 * @brief  按字 (4 字节) 写入 Flash
 * @param  inst      Flash 实例 (不可为 NULL)
 * @param  address   目标地址 (必须 4 字节对齐)
 * @param  p_data    数据缓冲区 (不可为 NULL)
 * @param  len       数据长度 (字节, 必须为 4 的倍数)
 * @return hal_status_t
 */
hal_status_t hal_flash_write(hal_flash_inst_t *inst,
                              uint32_t address,
                              const uint8_t *p_data,
                              uint32_t len)
{
    /* ---- validate ---- */
    if (NULL == inst || NULL == p_data) { return HAL_ERR_PARAM;    }
    if (!inst->initialized)             { return HAL_ERR_NOT_INIT; }

    /* 4 字节对齐检查 */
    if (0U != (address & 0x03U) || 0U != (len & 0x03U)) {
        return HAL_ERR_PARAM;
    }

    /* 范围检查 */
    if (address < inst->base_addr ||
        (address + len) > (inst->base_addr + inst->total_size)) {
        return HAL_ERR_PARAM;
    }

    /* ---- process ---- */
    fmc_state_enum state;
    const uint32_t *p_word = (const uint32_t *)(const void *)p_data;
    uint32_t word_count    = len / 4U;

    fmc_unlock();

    for (uint32_t i = 0U; i < word_count; i++) {
        state = fmc_word_program(address + (i * 4U), p_word[i]);
        if (FMC_READY != state) {
            fmc_lock();
            return fmc_status_to_hal(state);
        }
    }

    fmc_lock();

    /* 写入校验 */
    for (uint32_t i = 0U; i < word_count; i++) {
        uint32_t readback = *(volatile uint32_t *)(address + (i * 4U));
        if (readback != p_word[i]) {
            return HAL_ERR_IO;
        }
    }

    return HAL_OK;
}

/**
 * @brief  读取 Flash 数据
 * @param  inst      Flash 实例 (不可为 NULL)
 * @param  address   源地址
 * @param  p_data    接收缓冲区 (不可为 NULL)
 * @param  len       读取长度 (字节)
 * @return hal_status_t
 */
hal_status_t hal_flash_read(hal_flash_inst_t *inst,
                             uint32_t address,
                             uint8_t *p_data,
                             uint32_t len)
{
    /* ---- validate ---- */
    if (NULL == inst || NULL == p_data) { return HAL_ERR_PARAM;    }
    if (!inst->initialized)             { return HAL_ERR_NOT_INIT; }
    if (0U == len)                      { return HAL_OK;           }

    /* 范围检查 */
    if (address < inst->base_addr ||
        (address + len) > (inst->base_addr + inst->total_size)) {
        return HAL_ERR_PARAM;
    }

    /* ---- process ---- */
    /* 片内 Flash 直接映射, memcpy 即可 */
    const uint8_t *p_src = (const uint8_t *)address;
    for (uint32_t i = 0U; i < len; i++) {
        p_data[i] = p_src[i];
    }

    return HAL_OK;
}

/**
 * @brief  获取 Flash 页大小
 * @param  inst  Flash 实例 (不可为 NULL)
 * @return 页大小 (字节), 0 表示实例无效
 */
uint32_t hal_flash_get_page_size(hal_flash_inst_t *inst)
{
    if (NULL == inst || !inst->initialized) {
        return 0U;
    }
    return inst->page_size;
}

/**
 * @brief  获取 Flash 总大小
 * @param  inst  Flash 实例 (不可为 NULL)
 * @return Flash 总大小 (字节), 0 表示实例无效
 */
uint32_t hal_flash_get_total_size(hal_flash_inst_t *inst)
{
    if (NULL == inst || !inst->initialized) {
        return 0U;
    }
    return inst->total_size;
}
