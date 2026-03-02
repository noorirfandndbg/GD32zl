/**
  ******************************************************************************
  * @file    task_lora.c
  * @brief   LoRa 通信线程实现
  * @note    等待传感器数据邮箱 → 打包上行帧 → PAN3029 发送 →
  *          开 RX 窗口 → 处理下行 → LoRa Sleep → 发 EVENT_LORA_DONE
  ******************************************************************************
  */

/* Private includes ----------------------------------------------------------*/
#include "task_lora.h"
#include "app_event.h"
#include "bsp_led.h"
#include "hal_types.h"

/* Private define ------------------------------------------------------------*/

/** @brief 最大重发次数 */
#define LORA_MAX_RETRY              (3U)

/** @brief 重发基础延迟 (ms) */
#define LORA_RETRY_BASE_MS          (200U)

/** @brief RX 窗口超时 (ms) */
#define LORA_RX_WINDOW_MS           (500U)

/** @brief LoRa 帧最大长度 */
#define LORA_FRAME_MAX_LEN          (256U)

/* Private typedef -----------------------------------------------------------*/

/* Private variables ---------------------------------------------------------*/

/** @brief LoRa 发送计数 */
static uint32_t s_tx_count = 0U;

/** @brief LoRa 发送失败计数 */
static uint32_t s_fail_count = 0U;

/* Private function prototypes -----------------------------------------------*/
static hal_status_t lora_send_data(const void *p_data);
static int lora_receive_data(uint8_t *p_buf, uint16_t buf_size,
                             uint32_t timeout_ms);

/* Private user code ---------------------------------------------------------*/

/**
 * @brief  LoRa 发送数据 (框架桩函数)
 * @param  p_data  传感器数据指针
 * @return HAL_OK=成功
 * @note   TODO: M2 阶段接入 PAN3029 + 协议栈
 */
static hal_status_t lora_send_data(const void *p_data)
{
    (void)p_data;

    /* --- 桩实现: 模拟发送成功 --- */
    return HAL_OK;
}

/**
 * @brief  LoRa 接收数据 (框架桩函数)
 * @param  p_buf       接收缓冲区
 * @param  buf_size    缓冲区大小
 * @param  timeout_ms  超时时间
 * @return 接收到的字节数, 0=无数据, <0=错误
 * @note   TODO: M2 阶段接入 PAN3029 接收
 */
static int lora_receive_data(uint8_t *p_buf, uint16_t buf_size,
                             uint32_t timeout_ms)
{
    (void)p_buf;
    (void)buf_size;
    (void)timeout_ms;

    /* --- 桩实现: 无下行数据 --- */
    return 0;
}

/* ==================== 线程入口 ==================== */

/**
 * @brief  LoRa 通信线程入口函数
 * @param  parameter  线程参数 (未使用)
 */
void task_lora_entry(void *parameter)
{
    rt_ubase_t  mail_value;
    uint8_t     rx_buf[128];

    (void)parameter;

    while (1) {
        /* 1. 等待传感器数据 (邮箱阻塞) */
        if (RT_EOK != rt_mb_recv(g_sensor_data_mb, &mail_value,
                                  RT_WAITING_FOREVER)) {
            continue;
        }

        /* 2. 发送上行数据 (含重试) */
        uint8_t retry = 0U;
        bool send_ok = false;

        while (retry < LORA_MAX_RETRY && !send_ok) {
            if (HAL_OK == lora_send_data((const void *)mail_value)) {
                send_ok = true;
            } else {
                retry++;
                rt_thread_mdelay(LORA_RETRY_BASE_MS << retry);
            }
        }

        s_tx_count++;

        /* 3. 开启 RX 窗口接收下行 */
        if (send_ok) {
            int rx_len = lora_receive_data(rx_buf, sizeof(rx_buf),
                                           LORA_RX_WINDOW_MS);
            if (rx_len > 0) {
                /* TODO: 解析下行帧, 处理配置/命令 */
            }
        } else {
            s_fail_count++;
        }

        /* 4. 更新 LED 状态 */
        if (send_ok) {
            bsp_led_set(BSP_LED_BLE, BSP_LED_MODE_BLINK_SLOW);
        } else {
            bsp_led_set(BSP_LED_ERR, BSP_LED_MODE_BLINK_FAST);
        }

        /* 5. 更新心跳标志 */
        g_thread_heartbeat |= HEARTBEAT_LORA;

        /* 6. 通知 power_mgr 完成 */
        rt_event_send(g_cycle_event, EVENT_LORA_DONE);
    }
}
