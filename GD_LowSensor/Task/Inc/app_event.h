/**
  ******************************************************************************
  * @file    app_event.h
  * @brief   应用层事件标志与全局 IPC 对象声明
  * @note    基于 RT-Thread 事件集 + 邮箱 + 互斥量实现线程同步
  ******************************************************************************
  */
#ifndef APP_EVENT_H
#define APP_EVENT_H

#ifdef __cplusplus
extern "C" {
#endif

/* Includes ------------------------------------------------------------------*/
#include <rtthread.h>
#include <stdint.h>

/* ==================== 周期事件标志 ==================== */

/** @brief power_mgr → 所有线程: 开始新周期 */
#define EVENT_START_CYCLE       (1U << 0)

/** @brief sensor → power_mgr: 采集完成 */
#define EVENT_SENSOR_DONE       (1U << 1)

/** @brief lora → power_mgr: 通信完成 */
#define EVENT_LORA_DONE         (1U << 2)

/** @brief system → power_mgr: 监控完成 */
#define EVENT_SYSTEM_DONE       (1U << 3)

/** @brief 所有工作线程完成的组合标志 */
#define EVENT_ALL_DONE          (EVENT_SENSOR_DONE | EVENT_LORA_DONE | EVENT_SYSTEM_DONE)

/* ==================== 线程心跳标志 ==================== */

#define HEARTBEAT_SENSOR        (1U << 0)
#define HEARTBEAT_LORA          (1U << 1)
#define HEARTBEAT_SYSTEM        (1U << 2)
#define HEARTBEAT_ALL           (HEARTBEAT_SENSOR | HEARTBEAT_LORA | HEARTBEAT_SYSTEM)

/* ==================== 线程配置 ==================== */

/** @brief 线程栈大小 (字节) */
#define TASK_SENSOR_STACK_SIZE      (1024U)
#define TASK_LORA_STACK_SIZE        (1024U)
#define TASK_SYSTEM_STACK_SIZE      (768U)
#define TASK_POWER_MGR_STACK_SIZE   (512U)

/** @brief 线程优先级 (数字越小优先级越高) */
#define TASK_POWER_MGR_PRIO         (5U)
#define TASK_LORA_PRIO              (8U)
#define TASK_SENSOR_PRIO            (10U)
#define TASK_SYSTEM_PRIO            (12U)

/** @brief 线程时间片 */
#define TASK_TIME_SLICE             (10U)

/* ==================== 全局 IPC 对象 ==================== */

/** @brief 周期同步事件集 */
extern rt_event_t      g_cycle_event;

/** @brief 传感器数据邮箱 (sensor → lora) */
extern rt_mailbox_t    g_sensor_data_mb;

/** @brief 配置参数互斥量 */
extern rt_mutex_t      g_config_mutex;

/** @brief 线程心跳标志 (位图) */
extern volatile uint32_t g_thread_heartbeat;

/* ==================== 任务管理接口 ==================== */

/**
 * @brief  创建所有 IPC 对象和工作线程
 * @return None
 * @note   在 main() 中 BSP 初始化完成后调用
 */
void task_manager_create_all(void);

#ifdef __cplusplus
}
#endif

#endif /* APP_EVENT_H */
