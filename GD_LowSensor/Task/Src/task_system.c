/**
  ******************************************************************************
  * @file    task_system.c
  * @brief   系统监控线程实现
  * @note    EVENT_START_CYCLE 驱动 → 电池检测 + 看门狗 + 参数保存 +
  *          LED 状态 → EVENT_SYSTEM_DONE
  ******************************************************************************
  */

/* Private includes ----------------------------------------------------------*/
#include "task_system.h"
#include "app_event.h"
#include "bsp_led.h"
#include "hal_types.h"

/* Private define ------------------------------------------------------------*/

/* Private typedef -----------------------------------------------------------*/

/** @brief 电池信息 (框架定义) */
typedef struct {
    uint16_t voltage_mv;    /**< 电池电压 (mV)     */
    uint8_t  percentage;    /**< 电量百分比 (0~100) */
} battery_info_t;

/* Private variables ---------------------------------------------------------*/

/** @brief 最新电池信息 */
static battery_info_t s_battery = { .voltage_mv = 4200U, .percentage = 100U };

/* Private function prototypes -----------------------------------------------*/
static void battery_read(battery_info_t *p_info);
static void watchdog_feed(void);
static void check_thread_health(void);

/* Private user code ---------------------------------------------------------*/

/**
 * @brief  读取电池电压 (框架桩函数)
 * @param  p_info  输出电池信息
 * @note   TODO: M2 阶段接入 ADC (PB0=ADC_IN8)
 */
static void battery_read(battery_info_t *p_info)
{
    /* --- 桩实现: 返回模拟电池数据 --- */
    p_info->voltage_mv = 3800U;
    p_info->percentage = 60U;
}

/**
 * @brief  喂看门狗 (框架桩函数)
 * @note   TODO: M2 阶段接入 FWDGT
 */
static void watchdog_feed(void)
{
    /* --- 桩实现 --- */
}

/**
 * @brief  检查线程心跳健康
 * @note   若某线程未在当前周期内汇报心跳, 记录异常
 */
static void check_thread_health(void)
{
    if ((g_thread_heartbeat & HEARTBEAT_ALL) != HEARTBEAT_ALL) {
        /* 有线程未报告心跳 → 记录异常 */
        bsp_led_set(BSP_LED_ERR, BSP_LED_MODE_BLINK_FAST);
    }
    /* 清零, 下一周期重新检查 */
    g_thread_heartbeat = 0U;
}

/* ==================== 线程入口 ==================== */

/**
 * @brief  系统监控线程入口函数
 * @param  parameter  线程参数 (未使用)
 */
void task_system_entry(void *parameter)
{
    rt_uint32_t recv_event;

    (void)parameter;

    while (1) {
        /* 1. 等待周期开始 (不清除, 多线程共用) */
        rt_event_recv(g_cycle_event, EVENT_START_CYCLE,
                      RT_EVENT_FLAG_AND,
                      RT_WAITING_FOREVER, &recv_event);

        /* 2. 电池电压检测 */
        battery_read(&s_battery);

        /* 3. 喂看门狗 */
        watchdog_feed();

        /* 4. 检查线程心跳 */
        check_thread_health();

        /* 5. LED 周期 tick (驱动闪烁状态机) */
        bsp_led_tick();

        /* 6. 更新心跳标志 */
        g_thread_heartbeat |= HEARTBEAT_SYSTEM;

        /* 7. 通知 power_mgr 完成 */
        rt_event_send(g_cycle_event, EVENT_SYSTEM_DONE);
    }
}
