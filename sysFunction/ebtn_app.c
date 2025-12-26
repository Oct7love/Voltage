#include "ebtn_app.h"
#include "ebtn.h"
#include "string.h"
#include "gpio.h"
#include "oled_app.h"
#include "adc_app.h"
#include "selftest_app.h"
#include "uart_app.h"
#include "gd25qxx.h"

typedef enum
{
    USER_BUTTON_0 = 0,
    USER_BUTTON_1,
    USER_BUTTON_2,
    USER_BUTTON_3,
    USER_BUTTON_4,
    USER_BUTTON_5,
    USER_BUTTON_MAX,
} user_button_t;

// 采样状态变量
static uint8_t sampling_state = 0; // 0=停止，1=运行
// 采样周期变量
static uint32_t sample_cycle = 5000; // 默认5秒周期（毫秒）

extern uint8_t ucLed[6]; // 外部LED状态数组

/* 按键参数实例 */
const ebtn_btn_param_t key_param_normal = EBTN_PARAMS_INIT(
    20,     // time_debounce: 按键稳定 20ms
    20,     // time_debounce_release: 释放稳定 20ms
    50,     // time_click_pressed_min: 最短按键时间 50ms
    500,    // time_click_pressed_max: 最长按键时间 500ms
    300,    // time_click_multi_max: 多次点击间隔 300ms
    500,    // time_keepalive_period: 长按事件周期 500ms
    10      // max_consecutive: 最多支持10连击
);

/* 静态按键列表 */
ebtn_btn_t static_buttons[] = {
    EBTN_BUTTON_INIT(USER_BUTTON_0, &key_param_normal), // KEY1
    EBTN_BUTTON_INIT(USER_BUTTON_1, &key_param_normal), // KEY2
    EBTN_BUTTON_INIT(USER_BUTTON_2, &key_param_normal), // KEY3
    EBTN_BUTTON_INIT(USER_BUTTON_3, &key_param_normal), // KEY4
    EBTN_BUTTON_INIT(USER_BUTTON_4, &key_param_normal), // KEY5
    EBTN_BUTTON_INIT(USER_BUTTON_5, &key_param_normal), // KEY6
};

/* 获取按键状态的回调函数 */
uint8_t my_get_key_state(struct ebtn_btn *btn)
{
    switch (btn->key_id)
    {
        case USER_BUTTON_0: // KEY1 - PE14
            return (HAL_GPIO_ReadPin(GPIOE, GPIO_PIN_14) == GPIO_PIN_RESET);
        case USER_BUTTON_1: // KEY2 - PE13
            return (HAL_GPIO_ReadPin(GPIOE, GPIO_PIN_13) == GPIO_PIN_RESET);
        case USER_BUTTON_2: // KEY3 - PE12
            return (HAL_GPIO_ReadPin(GPIOE, GPIO_PIN_12) == GPIO_PIN_RESET);
        case USER_BUTTON_3: // KEY4 - PE11
            return (HAL_GPIO_ReadPin(GPIOE, GPIO_PIN_11) == GPIO_PIN_RESET);
        case USER_BUTTON_4: // KEY5 - PE10
            return (HAL_GPIO_ReadPin(GPIOE, GPIO_PIN_10) == GPIO_PIN_RESET);
        case USER_BUTTON_5: // KEY6 - PE9
            return (HAL_GPIO_ReadPin(GPIOE, GPIO_PIN_9) == GPIO_PIN_RESET);
        default:
            return 0;
    }
}

/**
 * @brief 保存采样周期到Flash
 * @param cycle 采样周期（毫秒）
 */
void save_sample_cycle_to_flash(uint32_t cycle)
{
    #define CYCLE_FLASH_ADDR 0x2000
    #define CYCLE_MAGIC 0x87654321

    typedef struct {
        uint32_t magic;
        uint32_t cycle;
        uint32_t checksum;
    } cycle_param_t;

    cycle_param_t param;
    param.magic = CYCLE_MAGIC;
    param.cycle = cycle;
    param.checksum = param.magic + param.cycle;

    // 初始化Flash
    spi_flash_init();

    // 擦除扇区
    spi_flash_sector_erase(CYCLE_FLASH_ADDR);
    HAL_Delay(100);

    // 写入数据
    spi_flash_buffer_write((uint8_t*)&param, CYCLE_FLASH_ADDR, sizeof(cycle_param_t));
    HAL_Delay(10);
}

/**
 * @brief 从Flash读取采样周期
 * @return 采样周期（毫秒），失败返回5000
 */
uint32_t load_sample_cycle_from_flash(void)
{
    #define CYCLE_FLASH_ADDR 0x2000
    #define CYCLE_MAGIC 0x87654321

    typedef struct {
        uint32_t magic;
        uint32_t cycle;
        uint32_t checksum;
    } cycle_param_t;

    cycle_param_t param;

    // 初始化Flash
    spi_flash_init();

    // 读取数据
    spi_flash_buffer_read((uint8_t*)&param, CYCLE_FLASH_ADDR, sizeof(cycle_param_t));

    // 验证魔数和校验和
    if(param.magic == CYCLE_MAGIC && param.checksum == (param.magic + param.cycle)) {
        // 验证周期值有效性
        if(param.cycle == 5000 || param.cycle == 10000 || param.cycle == 15000) {
            return param.cycle;
        }
    }

    return 5000; // 默认5秒
}

/**
 * @brief 按键事件回调函数
 * @param btn 按键实例
 * @param evt 事件类型
 */
void my_handle_key_event(struct ebtn_btn *btn, ebtn_evt_t evt)
{
    uint8_t key_id = btn->key_id;
    uint8_t click_cnt = btn->click_cnt;

    if (evt == EBTN_EVT_ONCLICK) {
        if (key_id == USER_BUTTON_0) {
            // KEY1 - 采样控制
            if (click_cnt == 1) {
                // 状态翻转：停止→启动，启动→停止
                if (sampling_state == 0) {
                    // 当前停止，启动采样前先重置周期为默认5秒
                    reset_sample_cycle_to_default();
                    start_periodic_sampling();
                    sampling_state = 1;
                    ucLed[0] = 1; // LED指示采样状态
                } else {
                    // 当前运行，停止采样
                    stop_periodic_sampling();
                    sampling_state = 0;
                    ucLed[0] = 0; // LED指示停止状态
                }
            } else if (click_cnt == 2) {
                // 双击保留原有功能
            }
        } else if (key_id == USER_BUTTON_1) {
            // KEY2 - 设置5秒周期
            if (click_cnt == 1) {
                sample_cycle = 5000;
                save_sample_cycle_to_flash(sample_cycle);
                my_printf(&huart1,"sample cycle adjust: 5s\r\n");
               
            } else if(click_cnt == 2) {
               
            }
        } else if (key_id == USER_BUTTON_2) {
            // KEY3 - 设置10秒周期
            if (click_cnt == 1) {
                sample_cycle = 10000;
                save_sample_cycle_to_flash(sample_cycle);
                my_printf(&huart1,"sample cycle adjust: 10s\r\n");
                
            } else if(click_cnt == 2) {
               
            }
        } else if (key_id == USER_BUTTON_3) {
            // KEY4 - 设置15秒周期
            if (click_cnt == 1) {
                sample_cycle = 15000;
                save_sample_cycle_to_flash(sample_cycle);
                my_printf(&huart1,"sample cycle adjust: 15s\r\n");
                
            } else if(click_cnt == 2) {
              
            }
        } else if (key_id == USER_BUTTON_4) {
            // KEY5 - 保留原功能
            if (click_cnt == 1) {
               
                my_printf(&huart1,"Button4\n");
            } else if(click_cnt == 2) {
               
            }
        }
    }
}

/**
 * @brief 系统初始化
 */
void my_system_init(void)
{
    // 每次上电都恢复默认采样周期5秒
    sample_cycle = 5000;

    // 初始化按键系统
    ebtn_init(static_buttons, sizeof(static_buttons) / sizeof(static_buttons[0]),
              NULL, 0, my_get_key_state, my_handle_key_event);
}

/**
 * @brief 按键任务处理
 */
void ebtn_task(void)
{
    ebtn_process(HAL_GetTick());
}

/**
 * @brief 获取按键控制的采样状态
 * @return 0=停止，1=运行
 */
uint8_t get_sampling_state_from_key(void)
{
    return sampling_state;
}

/**
 * @brief 获取按键设置的采样周期
 * @return 采样周期（毫秒）
 */
uint32_t get_sample_cycle_from_key(void)
{
    return sample_cycle;
}

/**
 * @brief 重置采样周期为默认值5秒
 */
void reset_sample_cycle_to_default(void)
{
    sample_cycle = 5000; // 恢复默认5秒周期
}
