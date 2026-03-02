/**
  ******************************************************************************
  * @file    task_sensor.c
  * @brief   传感器采集线程实现
  * @note    事件驱动: 等待 EVENT_START_CYCLE, 采集数据后通过邮箱
  *          发送给 LoRa 线程, 完成后发送 EVENT_SENSOR_DONE
  ******************************************************************************
  */

/* Private includes ----------------------------------------------------------*/
#include "task_sensor.h"
#include "app_event.h"
#include "bsp_power.h"
#include "bsp_led.h"
#include "hal_types.h"

/* Private define ------------------------------------------------------------*/

/** @brief 传感器上电稳定等待时间 (ms) */
#define SENSOR_POWERUP_DELAY_MS     (50U)

/** @brief 传感器连续失败阈值 */
#define SENSOR_FAIL_THRESHOLD       (3U)

/* Private typedef -----------------------------------------------------------*/

/**
 * @brief  传感器数据 (通过邮箱传递给 LoRa 线程)
 * @note   暂为框架定义, 待 M2 传感器驱动完善后填充
 */
typedef struct {
    uint32_t    timestamp;      /**< 采集时间戳              */
    float       value;          /**< 主通道数据              */
    uint8_t     channel_count;  /**< 有效通道数              */
    uint8_t     error_code;     /**< 错误码 (0=正常)         */
    bool        valid;          /**< 数据是否有效            */
} sensor_data_t;

/* Private variables ---------------------------------------------------------*/

/** @brief 最新传感器数据 (常驻, 供邮箱传递地址) */
static sensor_data_t s_last_data;

/** @brief 连续采集失败计数 */
static uint8_t s_fail_count = 0U;

/* Private function prototypes -----------------------------------------------*/
static hal_status_t sensor_read_data(sensor_data_t *p_data);

/* Private user code ---------------------------------------------------------*/

/**
 * @brief  传感器数据采集 (框架桩函数)
 * @param  p_data  输出数据
 * @return HAL_OK=成功
 * @note   TODO: M2 阶段接入实际传感器驱动
 */
static hal_status_t sensor_read_data(sensor_data_t *p_data)
{
    /* --- 桩实现: 返回模拟数据 --- */
    p_data->timestamp     = rt_tick_get();
    p_data->value         = 25.0f;      /* 模拟温度值 */
    p_data->channel_count = 1U;
    p_data->error_code    = 0U;
    p_data->valid         = true;

    return HAL_OK;
}

/* ==================== 线程入口 ==================== */

/**
 * @brief  传感器采集线程入口函数
 * @param  parameter  线程参数 (未使用)
 */
void task_sensor_entry(void *parameter)
{
    rt_uint32_t recv_event;

    (void)parameter;

    while (1) {
        /* 1. 等待周期开始事件 */
        rt_event_recv(g_cycle_event, EVENT_START_CYCLE,
                      RT_EVENT_FLAG_AND | RT_EVENT_FLAG_CLEAR,
                      RT_WAITING_FOREVER, &recv_event);

        /* 2. 使能外设电源 */
        bsp_power_enable();
        rt_thread_mdelay(SENSOR_POWERUP_DELAY_MS);

        /* 3. 采集传感器数据 */
        hal_status_t ret = sensor_read_data(&s_last_data);

        if (HAL_OK == ret && s_last_data.valid) {
            s_fail_count = 0U;
        } else {
            /* 采集失败处理 */
            s_last_data.valid      = false;
            s_last_data.error_code = 0xFFU;
            s_fail_count++;
        }

        /* 4. 通过邮箱将数据发给 LoRa 线程 */
        rt_mb_send(g_sensor_data_mb, (rt_ubase_t)&s_last_data);

        /* 5. 更新心跳标志 */
        g_thread_heartbeat |= HEARTBEAT_SENSOR;

        /* 6. 通知 power_mgr 本线程完成 */
        rt_event_send(g_cycle_event, EVENT_SENSOR_DONE);
    }
}
