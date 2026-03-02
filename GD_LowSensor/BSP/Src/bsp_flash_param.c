/**
  ******************************************************************************
  * @file    bsp_flash_param.c
  * @brief   片内 Flash 参数存储模块实现
  * @note    双区冗余 (主区 Page14 + 备份区 Page15), CRC32 硬件校验
  ******************************************************************************
  */

/* Private includes ----------------------------------------------------------*/
#include "bsp_flash_param.h"
#include "hal_flash.h"
#include "flash_map.h"
#include "gd32l23x.h"
#include <string.h>

/* Private define ------------------------------------------------------------*/

/** @brief CRC32 标准多项式 (以太网 / MPEG-2) */
#define CRC32_POLYNOMIAL        (0x04C11DB7UL)

/** @brief CRC32 初始值 */
#define CRC32_INIT_VALUE        (0xFFFFFFFFUL)

/* Private typedef -----------------------------------------------------------*/

/* Private variables ---------------------------------------------------------*/

/** @brief 全局系统配置 (RAM 缓存) */
sys_config_t g_sys_config;

/** @brief 启动计数 (RAM 缓存) */
static uint32_t s_boot_count = 0U;

/** @brief 模块初始化标记 */
static bool s_inited = false;

/* External references -------------------------------------------------------*/

/** @brief HAL Flash 实例 (由 hal_flash_gd32.c 提供) */
extern hal_flash_inst_t *const g_hal_flash;

/* Private function prototypes -----------------------------------------------*/
static uint32_t  calc_crc32(const void *p_data, uint32_t len);
static hal_status_t flash_write_area(uint32_t addr,
                                     const sys_config_t *p_cfg,
                                     uint32_t boot_cnt);
static hal_status_t flash_read_config(uint32_t addr,
                                      sys_config_t *p_cfg);
static hal_status_t flash_read_boot_count(uint32_t addr,
                                          uint32_t *p_cnt);
static bool config_is_valid(const sys_config_t *p_cfg);

/* Private user code ---------------------------------------------------------*/

/* ==================== CRC32 硬件计算 ==================== */

/**
 * @brief  使用 GD32 硬件 CRC 单元计算 CRC32
 * @param  p_data  数据指针 (不可为 NULL)
 * @param  len     数据长度 (字节, 必须为 4 的倍数)
 * @return CRC32 值
 */
static uint32_t calc_crc32(const void *p_data, uint32_t len)
{
    uint32_t result;

    /* 使能 CRC 时钟 */
    rcu_periph_clock_enable(RCU_CRC);

    /* 配置为标准 CRC32 */
    crc_polynomial_size_set(CRC_CTL_PS_32);
    crc_polynomial_set(CRC32_POLYNOMIAL);
    crc_init_data_register_write(CRC32_INIT_VALUE);
    crc_input_data_reverse_config(CRC_INPUT_DATA_NOT);
    crc_reverse_output_data_disable();

    /* 复位 CRC 数据寄存器 */
    crc_data_register_reset();

    /* 按字计算 */
    result = crc_block_data_calculate((void *)p_data,
                                     len / 4U,
                                     INPUT_FORMAT_WORD);

    return result;
}

/* ==================== Flash 读写辅助 ==================== */

/**
 * @brief  从指定区域读取 sys_config_t
 * @param  addr   Flash 区域基地址
 * @param  p_cfg  输出参数结构
 * @return HAL_OK 或 HAL 错误码
 */
static hal_status_t flash_read_config(uint32_t addr,
                                      sys_config_t *p_cfg)
{
    return hal_flash_read(g_hal_flash,
                          addr + PARAM_OFFSET_CONFIG,
                          (uint8_t *)p_cfg,
                          sizeof(sys_config_t));
}

/**
 * @brief  从指定区域读取 boot_count
 * @param  addr   Flash 区域基地址
 * @param  p_cnt  输出启动计数
 * @return HAL_OK 或 HAL 错误码
 */
static hal_status_t flash_read_boot_count(uint32_t addr,
                                          uint32_t *p_cnt)
{
    return hal_flash_read(g_hal_flash,
                          addr + PARAM_OFFSET_BOOTCNT,
                          (uint8_t *)p_cnt,
                          sizeof(uint32_t));
}

/**
 * @brief  校验 sys_config_t 内容合法性
 * @param  p_cfg  参数结构指针
 * @return true = 有效, false = 无效
 */
static bool config_is_valid(const sys_config_t *p_cfg)
{
    /* 魔数检查 */
    if (SYS_CONFIG_MAGIC != p_cfg->magic) {
        return false;
    }

    /* CRC32 校验: 覆盖 crc32 字段之前的所有数据 */
    uint32_t crc = calc_crc32(p_cfg, sizeof(sys_config_t) - 4U);
    if (crc != p_cfg->crc32) {
        return false;
    }

    return true;
}

/**
 * @brief  将 sys_config_t + boot_count 写入指定 Flash 区域
 * @param  addr      Flash 区域基地址
 * @param  p_cfg     参数结构 (已计算好 CRC32)
 * @param  boot_cnt  启动计数
 * @return HAL_OK 或 HAL 错误码
 * @note   先擦除整页, 再写入, 再回读校验
 */
static hal_status_t flash_write_area(uint32_t addr,
                                     const sys_config_t *p_cfg,
                                     uint32_t boot_cnt)
{
    hal_status_t ret;

    /* 1. 擦除整页 */
    ret = hal_flash_erase_page(g_hal_flash, addr);
    if (HAL_OK != ret) {
        return ret;
    }

    /* 2. 写入 sys_config_t (56 字节, 4 字节对齐) */
    ret = hal_flash_write(g_hal_flash,
                          addr + PARAM_OFFSET_CONFIG,
                          (const uint8_t *)p_cfg,
                          sizeof(sys_config_t));
    if (HAL_OK != ret) {
        return ret;
    }

    /* 3. 写入 boot_count (4 字节) */
    ret = hal_flash_write(g_hal_flash,
                          addr + PARAM_OFFSET_BOOTCNT,
                          (const uint8_t *)&boot_cnt,
                          sizeof(uint32_t));
    if (HAL_OK != ret) {
        return ret;
    }

    /* 4. 回读校验 sys_config_t */
    sys_config_t readback;
    ret = hal_flash_read(g_hal_flash,
                         addr + PARAM_OFFSET_CONFIG,
                         (uint8_t *)&readback,
                         sizeof(sys_config_t));
    if (HAL_OK != ret) {
        return ret;
    }
    if (0 != memcmp(&readback, p_cfg, sizeof(sys_config_t))) {
        return HAL_ERR_IO;
    }

    /* 5. 回读校验 boot_count */
    uint32_t cnt_readback = 0U;
    ret = hal_flash_read(g_hal_flash,
                         addr + PARAM_OFFSET_BOOTCNT,
                         (uint8_t *)&cnt_readback,
                         sizeof(uint32_t));
    if (HAL_OK != ret) {
        return ret;
    }
    if (cnt_readback != boot_cnt) {
        return HAL_ERR_IO;
    }

    return HAL_OK;
}

/* ==================== 公共接口实现 ==================== */

/**
 * @brief  初始化参数管理器 (从 Flash 加载, 双区容错)
 * @return HAL_OK / HAL_ERR_CRC / HAL_ERR_IO
 */
hal_status_t bsp_flash_param_init(void)
{
    sys_config_t cfg_main;
    sys_config_t cfg_backup;
    bool         main_valid   = false;
    bool         backup_valid = false;
    hal_status_t result       = HAL_OK;

    /* 确保 HAL Flash 已初始化 */
    hal_flash_init(g_hal_flash);

    /* ---- 读取并校验主区 ---- */
    if (HAL_OK == flash_read_config(FLASH_PARAM_BASE, &cfg_main)) {
        main_valid = config_is_valid(&cfg_main);
    }

    /* ---- 读取并校验备份区 ---- */
    if (HAL_OK == flash_read_config(FLASH_PARAM_BACKUP_BASE, &cfg_backup)) {
        backup_valid = config_is_valid(&cfg_backup);
    }

    /* ---- 选择有效参数 ---- */
    if (main_valid) {
        memcpy(&g_sys_config, &cfg_main, sizeof(sys_config_t));

        /* 备份区损坏 → 用主区修复 */
        if (!backup_valid) {
            flash_read_boot_count(FLASH_PARAM_BASE, &s_boot_count);
            flash_write_area(FLASH_PARAM_BACKUP_BASE,
                             &g_sys_config, s_boot_count);
            result = HAL_ERR_CRC; /* 提示有修复 */
        } else {
            flash_read_boot_count(FLASH_PARAM_BASE, &s_boot_count);
        }
    } else if (backup_valid) {
        /* 主区损坏 → 用备份区恢复 */
        memcpy(&g_sys_config, &cfg_backup, sizeof(sys_config_t));
        flash_read_boot_count(FLASH_PARAM_BACKUP_BASE, &s_boot_count);
        flash_write_area(FLASH_PARAM_BASE,
                         &g_sys_config, s_boot_count);
        result = HAL_ERR_CRC; /* 提示有修复 */
    } else {
        /* 两区均损坏 → 恢复默认值 */
        bsp_flash_param_restore_default();
        result = HAL_ERR_IO;
    }

    s_inited = true;
    return result;
}

/**
 * @brief  保存参数到 Flash (先备份区, 再主区)
 * @return HAL_OK 或 HAL 错误码
 */
hal_status_t bsp_flash_param_save(void)
{
    /* ---- validate ---- */
    if (!s_inited) {
        return HAL_ERR_NOT_INIT;
    }

    /* ---- 计算 CRC32 ---- */
    g_sys_config.crc32 = calc_crc32(&g_sys_config,
                                    sizeof(sys_config_t) - 4U);

    /* ---- 先写备份区 (掉电安全: 主区仍完好) ---- */
    hal_status_t ret;
    ret = flash_write_area(FLASH_PARAM_BACKUP_BASE,
                           &g_sys_config, s_boot_count);
    if (HAL_OK != ret) {
        return ret;
    }

    /* ---- 再写主区 (掉电安全: 备份区已完好) ---- */
    ret = flash_write_area(FLASH_PARAM_BASE,
                           &g_sys_config, s_boot_count);

    return ret;
}

/**
 * @brief  恢复出厂默认参数并保存到 Flash
 * @return HAL_OK 或 HAL 错误码
 */
hal_status_t bsp_flash_param_restore_default(void)
{
    sys_config_t defaults = SYS_CONFIG_DEFAULT;

    /* 计算默认参数的 CRC32 */
    defaults.crc32 = calc_crc32(&defaults,
                                sizeof(sys_config_t) - 4U);

    memcpy(&g_sys_config, &defaults, sizeof(sys_config_t));
    s_boot_count = 0U;

    /* 如果 Flash 已初始化则保存 */
    hal_status_t ret;
    ret = flash_write_area(FLASH_PARAM_BASE,
                           &g_sys_config, s_boot_count);
    if (HAL_OK != ret) {
        return ret;
    }
    ret = flash_write_area(FLASH_PARAM_BACKUP_BASE,
                           &g_sys_config, s_boot_count);

    return ret;
}

/**
 * @brief  校验参数结构有效性
 * @param  p_cfg  待校验参数
 * @return HAL_OK 或 HAL_ERR_CRC
 */
hal_status_t bsp_flash_param_validate(const sys_config_t *p_cfg)
{
    if (NULL == p_cfg) {
        return HAL_ERR_PARAM;
    }

    if (config_is_valid(p_cfg)) {
        return HAL_OK;
    }

    return HAL_ERR_CRC;
}

/**
 * @brief  读取启动计数
 * @return 启动次数
 */
uint32_t bsp_flash_param_get_boot_count(void)
{
    return s_boot_count;
}

/**
 * @brief  递增启动计数并保存到两区
 * @return HAL_OK 或 HAL 错误码
 */
hal_status_t bsp_flash_param_inc_boot_count(void)
{
    if (!s_inited) {
        return HAL_ERR_NOT_INIT;
    }

    s_boot_count++;

    /* 需要重写两个区域 (因为 boot_count 和 config 在同一页) */
    return bsp_flash_param_save();
}

/* ==================== 测试接口 ==================== */

/**
 * @brief  Flash 参数读写自检
 * @return HAL_OK 全部测试通过
 * @note   测试流程:
 *         1. 备份当前参数
 *         2. 写入测试参数 → 回读校验
 *         3. 恢复原参数
 *         4. 验证双区恢复逻辑
 */
hal_status_t bsp_flash_param_self_test(void)
{
    hal_status_t ret;
    sys_config_t saved_config;
    uint32_t     saved_boot_count;

    /* ---- 步骤 1: 备份当前参数 ---- */
    memcpy(&saved_config, &g_sys_config, sizeof(sys_config_t));
    saved_boot_count = s_boot_count;

    /* ---- 步骤 2: 写入测试参数 ---- */
    sys_config_t test_cfg = SYS_CONFIG_DEFAULT;
    test_cfg.node_addr    = 0xABCD;         /* 测试标记 */
    test_cfg.sw_version   = 0x9999;
    test_cfg.crc32        = calc_crc32(&test_cfg,
                                       sizeof(sys_config_t) - 4U);

    memcpy(&g_sys_config, &test_cfg, sizeof(sys_config_t));
    s_boot_count = 12345U;

    ret = bsp_flash_param_save();
    if (HAL_OK != ret) {
        goto restore;
    }

    /* ---- 步骤 3: 从 Flash 回读校验 ---- */
    sys_config_t verify_cfg;
    ret = flash_read_config(FLASH_PARAM_BASE, &verify_cfg);
    if (HAL_OK != ret) {
        goto restore;
    }

    if (0 != memcmp(&verify_cfg, &test_cfg, sizeof(sys_config_t))) {
        ret = HAL_ERR_IO;
        goto restore;
    }

    /* 校验备份区 */
    ret = flash_read_config(FLASH_PARAM_BACKUP_BASE, &verify_cfg);
    if (HAL_OK != ret) {
        goto restore;
    }

    if (0 != memcmp(&verify_cfg, &test_cfg, sizeof(sys_config_t))) {
        ret = HAL_ERR_IO;
        goto restore;
    }

    /* 校验 boot_count */
    uint32_t cnt_verify = 0U;
    ret = flash_read_boot_count(FLASH_PARAM_BASE, &cnt_verify);
    if (HAL_OK != ret || 12345U != cnt_verify) {
        ret = HAL_ERR_IO;
        goto restore;
    }

    /* ---- 步骤 4: 模拟单区损坏恢复 ---- */
    /* 擦除主区, 验证从备份区恢复 */
    ret = hal_flash_erase_page(g_hal_flash, FLASH_PARAM_BASE);
    if (HAL_OK != ret) {
        goto restore;
    }

    /* 重新 init 应从备份区恢复 */
    s_inited = false;
    ret = bsp_flash_param_init();
    if (HAL_ERR_CRC != ret) {
        /* 期望返回 HAL_ERR_CRC (修复成功) */
        ret = HAL_ERR_IO;
        goto restore;
    }

    /* 验证恢复后数据正确 */
    if (0xABCD != g_sys_config.node_addr ||
        0x9999 != g_sys_config.sw_version) {
        ret = HAL_ERR_IO;
        goto restore;
    }

    ret = HAL_OK; /* 全部通过 */

restore:
    /* ---- 步骤 5: 恢复原参数 ---- */
    memcpy(&g_sys_config, &saved_config, sizeof(sys_config_t));
    s_boot_count = saved_boot_count;
    s_inited     = false;

    /* 重新计算原参数 CRC 并保存 */
    g_sys_config.crc32 = calc_crc32(&g_sys_config,
                                    sizeof(sys_config_t) - 4U);
    flash_write_area(FLASH_PARAM_BASE,
                     &g_sys_config, s_boot_count);
    flash_write_area(FLASH_PARAM_BACKUP_BASE,
                     &g_sys_config, s_boot_count);
    s_inited = true;

    return ret;
}
