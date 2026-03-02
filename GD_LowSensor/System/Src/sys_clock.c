/**
  ******************************************************************************
  * @file    sys_clock.c
  * @brief   系统时钟配置实现 — GD32L23x 平台
  * @note    时钟树: HXTAL 8MHz → PLL → SYSCLK 64MHz
  ******************************************************************************
  */

/* Private includes ----------------------------------------------------------*/
#include "gd32l23x.h"
#include "sys_clock.h"

/* Private define ------------------------------------------------------------*/

/** @brief PLL 等待超时计数 */
#define PLL_STARTUP_TIMEOUT     (0xFFFFU)

/* Private function prototypes -----------------------------------------------*/
static void clock_config_64m_pll_hxtal(void);

/* Private user code ---------------------------------------------------------*/

/**
 * @brief  配置系统时钟为 64MHz
 * @note   HXTAL 8MHz → PLL (x8) → SYSCLK 64MHz
 *         AHB = 64MHz, APB1 = 64MHz, APB2 = 64MHz
 */
void sys_clock_init(void)
{
    clock_config_64m_pll_hxtal();
}

/**
 * @brief  深度睡眠唤醒后恢复系统时钟
 * @note   唤醒后 MCU 运行在 IRC16M (16MHz),
 *         需重新启动 HXTAL + PLL 恢复到 64MHz
 */
void sys_clock_restore(void)
{
    clock_config_64m_pll_hxtal();
}

/**
 * @brief  获取当前系统时钟频率
 * @return 系统时钟频率 (Hz)
 */
uint32_t sys_clock_get_freq(void)
{
    return SystemCoreClock;
}

/**
 * @brief  配置 64MHz 时钟 (HXTAL 8MHz → PLL)
 * @note   参考 system_gd32l23x.c 中的 system_clock_64m_hxtal()
 *
 *   时钟树:
 *     HXTAL 8MHz → PREDV(/1) → PLL(x8) → SYSCLK 64MHz
 *     SYSCLK → AHB(/1)  → 64MHz
 *     AHB    → APB1(/1) → 64MHz
 *     AHB    → APB2(/1) → 64MHz
 */
static void clock_config_64m_pll_hxtal(void)
{
    uint32_t timeout = 0U;
    uint32_t stab_flag = 0U;

    /* ---- 1. 启用 HXTAL ---- */
    RCU_CTL |= RCU_CTL_HXTALEN;

    do {
        timeout++;
        stab_flag = (RCU_CTL & RCU_CTL_HXTALSTB);
    } while ((0U == stab_flag) && (timeout < HXTAL_STARTUP_TIMEOUT));

    if (0U == (RCU_CTL & RCU_CTL_HXTALSTB)) {
        /* HXTAL 启动失败, 保持 IRC16M 运行 */
        return;
    }

    /* ---- 2. 配置 Flash 等待周期: 64MHz 需要 1 个等待周期 ---- */
    FMC_WS = (FMC_WS & (~FMC_WS_WSCNT)) | WS_WSCNT(1);

    /* ---- 3. 配置 AHB/APB1/APB2 预分频 ---- */
    /* AHB  = SYSCLK / 1 */
    RCU_CFG0 |= RCU_AHB_CKSYS_DIV1;
    /* APB2 = AHB / 1 */
    RCU_CFG0 |= RCU_APB2_CKAHB_DIV1;
    /* APB1 = AHB / 1 */
    RCU_CFG0 |= RCU_APB1_CKAHB_DIV1;

    /* ---- 4. 配置 PLL ---- */
    /* PLL 源 = HXTAL, PREDV = /1, PLL 倍频 = x8 → 64MHz */
    RCU_CFG0 &= ~(RCU_CFG0_PLLSEL | RCU_CFG0_PLLMF | RCU_CFG0_PLLDV);
    RCU_CFG0 |= (RCU_PLLSRC_HXTAL | RCU_PLL_MUL8);

    RCU_CFG1 &= ~(RCU_CFG1_PREDV);
    RCU_CFG1 |= RCU_PLL_PREDV1;

    /* ---- 5. 启用 PLL ---- */
    RCU_CTL |= RCU_CTL_PLLEN;

    timeout = 0U;
    while ((0U == (RCU_CTL & RCU_CTL_PLLSTB)) &&
           (timeout < PLL_STARTUP_TIMEOUT)) {
        timeout++;
    }

    if (0U == (RCU_CTL & RCU_CTL_PLLSTB)) {
        /* PLL 锁定失败 */
        return;
    }

    /* ---- 6. 切换系统时钟到 PLL ---- */
    RCU_CFG0 = (RCU_CFG0 & (~RCU_CFG0_SCS)) | RCU_CKSYSSRC_PLL;

    timeout = 0U;
    while ((RCU_SCSS_PLL != (RCU_CFG0 & RCU_CFG0_SCSS)) &&
           (timeout < PLL_STARTUP_TIMEOUT)) {
        timeout++;
    }

    /* ---- 7. 更新 SystemCoreClock ---- */
    SystemCoreClock = SYS_CLOCK_FREQ_HZ;
}
