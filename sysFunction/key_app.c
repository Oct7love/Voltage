#include "key_app.h"
uint8_t key_val;//实时读取按键键值变量
uint8_t key_down;//按键按下变量
uint8_t key_up;//按键抬起变量
uint8_t key_old;//按键常按变量

// 新增变量（放在 key_app.h 或全局变量区）
uint32_t key_last_press_time = 0;  // 记录上次按键按下时间（用于双击检测）
uint8_t key_double_click_flag = 0; // 双击标志位
uint8_t key_combination_flag = 0;  // 组合键标志位（如同时按下 KEY1+KEY2）

//读取原来按键，无消抖
uint8_t key_read()
{
    uint8_t key_val = 0;//初始化为0
    if(HAL_GPIO_ReadPin(GPIOE,GPIO_PIN_14) == GPIO_PIN_RESET) key_val = 1;
    if(HAL_GPIO_ReadPin(GPIOE,GPIO_PIN_13) == GPIO_PIN_RESET) key_val = 2;
    if(HAL_GPIO_ReadPin(GPIOE,GPIO_PIN_12) == GPIO_PIN_RESET) key_val = 3;
    if(HAL_GPIO_ReadPin(GPIOE,GPIO_PIN_11) == GPIO_PIN_RESET) key_val = 4;
    if(HAL_GPIO_ReadPin(GPIOE,GPIO_PIN_10)  == GPIO_PIN_RESET) key_val = 5;
    if(HAL_GPIO_ReadPin(GPIOE,GPIO_PIN_9)  == GPIO_PIN_RESET) key_val = 6;
    return key_val;
}
void key_proc()//按键处理函数
{
    key_val = key_read();
    key_down = key_val ^ (key_old & key_val);
    key_up = ~key_val ^ (key_old & key_val);
    key_old = key_val;
    
    uint32_t current_time = HAL_GetTick();  // 获取当前系统时间（ms）
    if(key_down == 1)//按下按键1
    {

    }
}