/**
  ******************************************************************************
  * @file    task_power_mgr.c
  * @brief   电源管理线程 + 任务管理器实现
  * @note    最高优先级线程: 发 EVENT_START_CYCLE → 等待 EVENT_ALL_DONE →
  *          电池策略 → Deep-Sleep → 唤醒 → 循环
  *          同时包含 task_manager_create_all() 创建所有线程和 IPC 对象
  ******************************************************************************
  */

/* Private includes ----------------------------------------------------------*/
#include "task_power_mgr.h"
#include "task_sensor.h"
#include "task_lora.h"
#include "task_system.h"
#include "app_event.h"
#include "bsp_power.h"
#include "bsp_led.h"
#include "sys_clock.h"
#include "hal_types.h"
#include "gd32l23x.h"

/* Private define ------------------------------------------------------------*/

/** @brief 默认采样周期 (秒) */
#define DEFAULT_SAMPLE_PERIOD_S     (60U)

/** @brief 调试模式: 缩短睡眠时间 */
#ifdef DEBUG_MODE
#define EFFECTIVE_PERIOD_S          (5U)
#define ENABLE_DEEP_SLEEP           (0U)
#else
#define EFFECTIVE_PERIOD_S          DEFAULT_SAMPLE_PERIOD_S
#define ENABLE_DEEP_SLEEP           (1U)
#endif

/** @brief 邮箱容量 (条目数) */
#define SENSOR_MB_POOL_SIZE         (4U)

/* Private variables ---------------------------------------------------------*/

/** @brief 全局 IPC 对象 */
rt_event_t       g_cycle_event      = RT_NULL;
rt_mailbox_t     g_sensor_data_mb   = RT_NULL;
rt_mutex_t       g_config_mutex     = RT_NULL;

/** @brief 线程心跳标志 */
volatile uint32_t g_thread_heartbeat = 0U;

/** @brief 当前有效采样周期 (秒) */
static uint32_t s_effective_period  = EFFECTIVE_PERIOD_S;

/* Private function prototypes -----------------------------------------------*/
static void power_enter_deep_sleep(uint32_t sleep_seconds);
static void power_apply_battery_policy(uint8_t battery_pct);
static void power_gpio_enter_sleep_config(void);
static void power_gpio_exit_sleep_config(void);

/* Private user code ---------------------------------------------------------*/

/**
 * @brief  根据电池电量调整采样策略
 * @param  battery_pct  电量百分比 (0~100)
 */
static void power_apply_battery_policy(uint8_t battery_pct)
{
    if (battery_pct > 20U) {
        /* 正常模式 */
        s_effective_period = DEFAULT_SAMPLE_PERIOD_S;
    } else if (battery_pct > 10U) {
        /* 低电量: 周期加倍 */
        s_effective_period = DEFAULT_SAMPLE_PERIOD_S * 2U;
    } else if (battery_pct > 5U) {
        /* 极低电量: 周期×4 */
        s_effective_period = DEFAULT_SAMPLE_PERIOD_S * 4U;
    } else {
        /* 临界: 尽量延长存活时间 */
        s_effective_period = DEFAULT_SAMPLE_PERIOD_S * 8U;
    }
}

/**
 * @brief  睡眠前 GPIO 降功耗配置
 * @note   将未使用的引脚设为模拟输入, 关闭施密特触发器漏电
 */
static void power_gpio_enter_sleep_config(void)
{
    /*
     * TODO: 将 SPI/I2C/LPUART 引脚设为模拟输入
     * 仅保留 RTC 唤醒和 EXTI (如 LoRa IRQ PB1) 引脚
     */
}

/**
 * @brief  唤醒后恢复 GPIO 功能配置
 */
static void power_gpio_exit_sleep_config(void)
{
    /*
     * TODO: 重新初始化 SPI/I2C/LPUART GPIO
     * 通过调用各 BSP 模块的初始化函数实现
     */
}

/**
 * @brief  进入 Deep-Sleep 模式 (Stop 模式)
 * @param  sleep_seconds  睡眠时长 (秒)
 * @note   GD32L23x 使用 PMU + RTC 唤醒定时器实现
 */
static void power_enter_deep_sleep(uint32_t sleep_seconds)
{
#if ENABLE_DEEP_SLEEP
    /* 1. 关闭外设电源 */
    bsp_power_disable();

    /* 2. 关闭 LED */
    bsp_led_all_off();

    /* 3. GPIO 降功耗 */
    power_gpio_enter_sleep_config();

    /* 4. TODO: 配置 RTC 唤醒定时器 = sleep_seconds */

    /* 5. TODO: 喂看门狗 (确保超时 > 睡眠时间) */

    /* 6. 进入 Deep-Sleep (Stop) 模式 */
    /* pmu_to_deepsleepmode(PMU_LDO_LOWPOWER, WFI_CMD); */

    /* ====== 以下代码在唤醒后执行 ====== */

    /* 7. 恢复系统时钟 (唤醒后默认 HSI16M) */
    sys_clock_restore();

    /* 8. 恢复 GPIO 功能 */
    power_gpio_exit_sleep_config();
#else
    /* 调试模式: 不进入真正深度睡眠, 用延时替代 */
    (void)sleep_seconds;
    rt_thread_mdelay(s_effective_period * 1000U);
#endif
}

/* ==================== 线程入口 ==================== */

/**
 * @brief  电源管理线程入口
 * @param  parameter  线程参数 (未使用)
 */
void task_power_mgr_entry(void *parameter)
{
    rt_uint32_t recv_event;

    (void)parameter;

    while (1) {
        /* 1. 发送周期开始事件, 唤醒所有工作线程 */
        rt_event_send(g_cycle_event, EVENT_START_CYCLE);

        /* 2. 等待所有线程完成 */
        rt_event_recv(g_cycle_event, EVENT_ALL_DONE,
                      RT_EVENT_FLAG_AND | RT_EVENT_FLAG_CLEAR,
                      RT_WAITING_FOREVER, &recv_event);

        /* 3. 电池策略调整 (TODO: 从 task_system 获取电量) */
        power_apply_battery_policy(60U);

        /* 4. 进入深度睡眠 */
        power_enter_deep_sleep(s_effective_period);

        /* 5. (唤醒后) 循环回到步骤 1 */
    }
}

/* ==================== 任务管理器 ==================== */

/**
 * @brief  创建所有 IPC 对象和工作线程
 */
void task_manager_create_all(void)
{
    rt_thread_t tid;

    /* ---- 1. 创建同步对象 ---- */
    g_cycle_event = rt_event_create("cycle", RT_IPC_FLAG_FIFO);
    RT_ASSERT(g_cycle_event != RT_NULL);

    g_sensor_data_mb = rt_mb_create("sdata", SENSOR_MB_POOL_SIZE,
                                     RT_IPC_FLAG_FIFO);
    RT_ASSERT(g_sensor_data_mb != RT_NULL);

    g_config_mutex = rt_mutex_create("cfg", RT_IPC_FLAG_PRIO);
    RT_ASSERT(g_config_mutex != RT_NULL);

    /* ---- 2. 创建工作线程 (先创建, 阻塞在 START 事件前) ---- */

    /* sensor 线程 */
    tid = rt_thread_create("sensor",
                           task_sensor_entry, RT_NULL,
                           TASK_SENSOR_STACK_SIZE,
                           TASK_SENSOR_PRIO,
                           TASK_TIME_SLICE);
    RT_ASSERT(tid != RT_NULL);
    rt_thread_startup(tid);

    /* lora 线程 */
//    tid = rt_thread_create("lora",
//                           task_lora_entry, RT_NULL,
//                           TASK_LORA_STACK_SIZE,
//                           TASK_LORA_PRIO,
//                           TASK_TIME_SLICE);
//    RT_ASSERT(tid != RT_NULL);
//    rt_thread_startup(tid);

    /* system 线程 */
    tid = rt_thread_create("system",
                           task_system_entry, RT_NULL,
                           TASK_SYSTEM_STACK_SIZE,
                           TASK_SYSTEM_PRIO,
                           TASK_TIME_SLICE);
    RT_ASSERT(tid != RT_NULL);
    rt_thread_startup(tid);

    /* ---- 3. 最后创建 power_mgr (发送第一个 START 事件) ---- */
    tid = rt_thread_create("power",
                           task_power_mgr_entry, RT_NULL,
                           TASK_POWER_MGR_STACK_SIZE,
                           TASK_POWER_MGR_PRIO,
                           TASK_TIME_SLICE);
    RT_ASSERT(tid != RT_NULL);
    rt_thread_startup(tid);
}
