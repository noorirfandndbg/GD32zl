/**
  ******************************************************************************
  * @file    main.c
  * @brief   RT-Thread Nano entry - BSP init + create work threads
  ******************************************************************************
  */

/* Includes ------------------------------------------------------------------*/
#include "gd32l23x.h"
#include <rtthread.h>
#include "bsp_led.h"
#include "bsp_power.h"
#include "bsp_battery.h"
#include "sensor_manager.h"
#include "app_event.h"

/* Private function prototypes -----------------------------------------------*/
static void bsp_init_all(void);

/* Private user code ---------------------------------------------------------*/

/**
 * @brief  Initialize all BSP peripherals
 */
static void bsp_init_all(void)
{
    /* LED init (PB5/PB6/PB7) */
    bsp_led_init();

    /* Power control init (PWR_EN = PC12) */
    bsp_power_init();

    /* Battery ADC init (PB0 = ADC_IN8) */
    bsp_battery_init();

    /* LoRa init (PAN3029 via SPI0) — 使用默认配置 */
    {
//        bsp_lora_config_t lora_cfg = {
//            .freq_hz  = 433000000UL,
//            .sf       = 8,
//            .bw       = 7,     /* 125 kHz */
//            .cr       = 1,     /* 4/5 */
//            .tx_power = 22,
//            .preamble = 8,
//            .crc_on   = 1,
//        };
//        bsp_lora_init(&lora_cfg);
    }

    /* Sensor framework init (auto-detect) */
    sensor_manager_init(SENSOR_TYPE_AUTO);
}

/**
 * @brief  Main function (called by RT-Thread main thread)
 */
int main(void)
{
    /* 1. BSP init */
    bsp_init_all();

    /* 2. Boot indication: WAKEUP LED slow blink */
    bsp_led_set(BSP_LED_WAKEUP, BSP_LED_MODE_BLINK_SLOW);

    /* 3. Create all work threads and IPC objects */
    task_manager_create_all();

    /* 4. main thread idle loop */
    while (1) {
        rt_thread_mdelay(10000);
    }
}