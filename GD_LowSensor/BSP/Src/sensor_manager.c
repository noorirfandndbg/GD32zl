/**
  ******************************************************************************
  * @file    sensor_manager.c
  * @brief   传感器管理框架实现 — 注册表 + 自动探测 + 实例管理
  * @note    M2 阶段逐步注册实际传感器驱动 (SHT30/BMP280/ADC 等)
  ******************************************************************************
  */

/* Private includes ----------------------------------------------------------*/
#include "sensor_manager.h"
#include <string.h>

/* Private define ------------------------------------------------------------*/

/** @brief 最大可注册传感器驱动数 */
#define SENSOR_DRIVER_MAX       (8U)

/* Private typedef -----------------------------------------------------------*/

/** @brief 驱动注册表条目 */
typedef struct {
    sensor_type_t       type;
    const sensor_ops_t *ops;
} sensor_driver_entry_t;

/* Private variables ---------------------------------------------------------*/

/** @brief 驱动注册表 */
static sensor_driver_entry_t s_drivers[SENSOR_DRIVER_MAX];
static uint8_t s_driver_count = 0U;

/** @brief 当前活跃传感器实例 */
static sensor_t s_current_sensor;
static bool s_manager_inited = false;

/* ==================== 公共接口实现 ==================== */

/**
 * @brief  注册一个传感器驱动
 */
hal_status_t sensor_manager_register(sensor_type_t type,
                                      const sensor_ops_t *ops)
{
    if (s_driver_count >= SENSOR_DRIVER_MAX) {
        return HAL_ERR_NOMEM;
    }
    if (NULL == ops) {
        return HAL_ERR_PARAM;
    }

    s_drivers[s_driver_count].type = type;
    s_drivers[s_driver_count].ops  = ops;
    s_driver_count++;

    return HAL_OK;
}

/**
 * @brief  传感器管理器初始化
 * @param  type  SENSOR_TYPE_AUTO = 遍历注册表尝试初始化
 */
hal_status_t sensor_manager_init(sensor_type_t type)
{
    memset(&s_current_sensor, 0, sizeof(s_current_sensor));
    s_current_sensor.type = SENSOR_TYPE_NONE;

    if (SENSOR_TYPE_AUTO == type) {
        /* 自动探测: 逐个尝试已注册的驱动 */
        for (uint8_t i = 0U; i < s_driver_count; i++) {
            s_current_sensor.type = s_drivers[i].type;
            s_current_sensor.ops  = s_drivers[i].ops;

            if (SENSOR_OK == s_current_sensor.ops->pf_init(&s_current_sensor)) {
                s_current_sensor.is_inited = true;
                s_manager_inited = true;
                return HAL_OK;
            }
        }
        /* 无传感器探测成功 */
        s_current_sensor.type = SENSOR_TYPE_NONE;
        s_manager_inited = true;
        return HAL_ERR_IO;
    } else {
        /* 指定类型: 查找注册表 */
        for (uint8_t i = 0U; i < s_driver_count; i++) {
            if (s_drivers[i].type == type) {
                s_current_sensor.type = type;
                s_current_sensor.ops  = s_drivers[i].ops;

                if (SENSOR_OK == s_current_sensor.ops->pf_init(&s_current_sensor)) {
                    s_current_sensor.is_inited = true;
                    s_manager_inited = true;
                    return HAL_OK;
                }
                return HAL_ERR_IO;
            }
        }
        return HAL_ERR_PARAM;
    }
}

/**
 * @brief  获取当前传感器实例
 */
sensor_t *sensor_manager_get_current(void)
{
    if (!s_manager_inited || SENSOR_TYPE_NONE == s_current_sensor.type) {
        return NULL;
    }
    return &s_current_sensor;
}
