#include "uart_app.h"
#include "string.h"
#include "stdarg.h"
#include "stdio.h"
#include "led_app.h"
#include "selftest_app.h"

// RTC配置状态标志
static uint8_t rtc_config_mode = 0; // 0=正常模式，1=等待时间输入模式
// 变比配置状态标志
static uint8_t ratio_config_mode = 0; // 0=正常模式，1=等待变比输入模式
// 阈值配置状态标志
static uint8_t limit_config_mode = 0; // 0=正常模式，1=等待阈值输入模式
// 采样控制状态标志
static uint8_t sampling_active = 0; // 0=停止采样，1=正在采样
// 数据格式状态标志
static uint8_t hide_mode = 0; // 0=正常格式，1=HEX格式

#define UART_RX_DMA_BUFFER_SIZE 128
#define UART_DMA_BUFFER_SIZE  128
uint8_t uart_rx_dma_buffer[UART_RX_DMA_BUFFER_SIZE]; // 用于DMA接收时暂时存储接收到的数据
uint8_t uart_dma_buffer[UART_DMA_BUFFER_SIZE]; // 用于存储处理完数据后，传递给上层模块的数据
volatile uint8_t uart_flag = 0; // 表示数据接收标志位，当DMA接收到数据时为1，volatile表示该变量可能被DMA修改


/**
 * @brief UART DMA接收完成后回调函数
 * @param huart UART句柄
 * @param Size 传输的字节数，表示DMA已经接收的字节数
 * @retval None
 */
void HAL_UARTEx_RxEventCallback(UART_HandleTypeDef *huart, uint16_t Size)
{
    // 1. 确认正确的串口 (USART1)
    if (huart->Instance == USART1)
    {
        HAL_UART_DMAStop(huart);
        memcpy(uart_dma_buffer, uart_rx_dma_buffer, Size); 
        uart_flag = 1;
        memset(uart_rx_dma_buffer, 0, sizeof(uart_rx_dma_buffer));
        HAL_UARTEx_ReceiveToIdle_DMA(&huart1, uart_rx_dma_buffer, sizeof(uart_rx_dma_buffer));
    }
}

int my_printf(UART_HandleTypeDef *huart, const char *format, ...)
{
    char buffer[512];
    va_list arg;
    int len;
    va_start(arg, format);
    len = vsnprintf(buffer, sizeof(buffer), format, arg);
    va_end(arg);
    HAL_UART_Transmit(huart, (uint8_t *)buffer, (uint16_t)len, 0xFF);
    return len;
}

/**
 * @brief UART处理函数，检测接收到的数据
 * @param None
 * @retval None
 */
void uart_proc(void)
{
    if(uart_flag == 0)
        return;
    uart_flag = 0;

    // 调试信息：显示接收到的命令
    // my_printf(&huart1, "DEBUG: Received command: [%s] (length: %d)\r\n",
    //           uart_dma_buffer, strlen((char*)uart_dma_buffer));

    // 检测test命令，执行系统自检
    if(strncmp((char *)uart_dma_buffer, "test", 4) == 0)
			{
        write_log("Command: test");
        system_selftest();
        memset(uart_dma_buffer, 0, sizeof(uart_dma_buffer));
        return;
			}

    // 检测RTC Config命令，进入RTC配置模式
    if(strncmp((char *)uart_dma_buffer, "RTC Config", 10) == 0)
			{
        rtc_config_mode = 1; // 进入等待时间输入模式
        my_printf(&huart1, "Input Datatime:\r\n"); // 请输入时间 (格式: YYYY-MM-DD HH:MM:SS):
        write_log("Command: RTC Config - Entering time input mode");
        memset(uart_dma_buffer, 0, sizeof(uart_dma_buffer));
        return;
			}

    // 如果处于RTC配置模式，处理时间输入
    if(rtc_config_mode == 1)
			{
        rtc_time_input_handler((char *)uart_dma_buffer);
        rtc_config_mode = 0; // 退出配置模式
        memset(uart_dma_buffer, 0, sizeof(uart_dma_buffer));
        return;
			}

    // 如果处于变比配置模式，处理变比输入
    if(ratio_config_mode == 1)
			{
        ratio_input_handler((char *)uart_dma_buffer);
        ratio_config_mode = 0; // 退出配置模式
        memset(uart_dma_buffer, 0, sizeof(uart_dma_buffer));
        return;
			}

    // 如果处于阈值配置模式，处理阈值输入
    if(limit_config_mode == 1)
			{
        limit_input_handler((char *)uart_dma_buffer);
        limit_config_mode = 0; // 退出配置模式
        memset(uart_dma_buffer, 0, sizeof(uart_dma_buffer));
        return;
			}

    // 检测config save命令（同时检测完整和缩短版本）
    if(strncmp((char *)uart_dma_buffer, "config save", 11) == 0 ||
       strncmp((char *)uart_dma_buffer, "conf save", 9) == 0)
			{
//        my_printf(&huart1, "DEBUG: Detected config save command\r\n");
        write_log("Command: config save");
        config_save_to_flash();
        memset(uart_dma_buffer, 0, sizeof(uart_dma_buffer));
        return;
			}

    // 检测config read命令（同时检测完整和缩短版本）
    if(strncmp((char *)uart_dma_buffer, "config read", 11) == 0 ||
       strncmp((char *)uart_dma_buffer, "conf read", 9) == 0)
			{
//        my_printf(&huart1, "DEBUG: Detected config read command\r\n");
        write_log("Command: config read");
        config_read_from_flash();
        memset(uart_dma_buffer, 0, sizeof(uart_dma_buffer));
        return;
			}

    // 检测RTC now命令，显示当前时间
    if(strncmp((char *)uart_dma_buffer, "RTC now", 7) == 0)
			{
        write_log("Command: RTC now");
        rtc_show_current_time();
        memset(uart_dma_buffer, 0, sizeof(uart_dma_buffer));
        return;
			}

    // 检测ratio命令，进入变比配置模式
    if(strncmp((char *)uart_dma_buffer, "ratio", 5) == 0)
			{
        ratio_config_mode = 1; // 进入等待变比输入模式
        write_log("Command: ratio - Entering ratio config mode");
        ratio_config_start();
        memset(uart_dma_buffer, 0, sizeof(uart_dma_buffer));
        return;
			}

    // 检测limit命令，进入阈值配置模式
    if(strncmp((char *)uart_dma_buffer, "limit", 5) == 0)
			{
        limit_config_mode = 1; // 进入等待阈值输入模式
        write_log("Command: limit - Entering limit config mode");
        limit_config_start();
        memset(uart_dma_buffer, 0, sizeof(uart_dma_buffer));
        return;
			}

    // 检测start命令，启动周期采样
    if(strncmp((char *)uart_dma_buffer, "start", 5) == 0)
			{
        write_log("Command: start");
        // 启动采样前先重置周期为默认5秒
        reset_sample_cycle_to_default();
        start_periodic_sampling();
        memset(uart_dma_buffer, 0, sizeof(uart_dma_buffer));
        return;
			}

    // 检测stop命令，停止周期采样
    if(strncmp((char *)uart_dma_buffer, "stop", 4) == 0)
			{
        write_log("Command: stop");
        stop_periodic_sampling();
        memset(uart_dma_buffer, 0, sizeof(uart_dma_buffer));
        return;
			}

    // 检测hide命令，切换到HEX格式并启用加密存储
    if(strncmp((char *)uart_dma_buffer, "hide", 4) == 0)
			{
        hide_mode = 1;
        set_encrypt_storage_mode(1); // 同时启用加密存储模式
//        my_printf(&huart1, "Data format switched to HEX\r\n");
//        my_printf(&huart1, "Encrypt storage mode enabled\r\n");
        write_log("Command: hide - Data format switched to HEX and encrypt storage enabled");
        memset(uart_dma_buffer, 0, sizeof(uart_dma_buffer));
        return;
			}

    // 检测unhide命令，切换回正常格式并禁用加密存储
    if(strncmp((char *)uart_dma_buffer, "unhide", 6) == 0)
			{
        hide_mode = 0;
        set_encrypt_storage_mode(0); // 同时禁用加密存储模式
//        my_printf(&huart1, "Data format switched to normal\r\n");
//        // my_printf(&huart1, "Encrypt storage mode disabled\r\n");
        write_log("Command: unhide - Data format switched to normal and encrypt storage disabled");
        memset(uart_dma_buffer, 0, sizeof(uart_dma_buffer));
        return;
			}

    // 检测test_folder命令，测试文件夹创建
    if(strncmp((char *)uart_dma_buffer, "test_folder", 11) == 0)
			{
        write_log("Command: test_folder");
        create_sample_folder();
        memset(uart_dma_buffer, 0, sizeof(uart_dma_buffer));
        return;
			}

    // 检测reset_boot命令，重置上电次数
    if(strncmp((char *)uart_dma_buffer, "reset_boot", 10) == 0)
			{
        write_log("Command: reset_boot");
        reset_boot_count();
        memset(uart_dma_buffer, 0, sizeof(uart_dma_buffer));
        return;
			}

    // 检测show_boot命令，显示当前上电次数
    if(strncmp((char *)uart_dma_buffer, "show_boot", 9) == 0)
			{
        uint32_t count = get_current_boot_count();
        char log_msg[64];
        sprintf(log_msg, "Command: show_boot - Current count: %lu", count);
        write_log(log_msg);
        my_printf(&huart1, "Current boot count: %lu\r\n", count);
        memset(uart_dma_buffer, 0, sizeof(uart_dma_buffer));
        return;
			}

    // 检测encrypt_on命令，启用加密存储
    if(strncmp((char *)uart_dma_buffer, "encrypt_on", 10) == 0)
			{
        write_log("Command: encrypt_on");
        set_encrypt_storage_mode(1);
        memset(uart_dma_buffer, 0, sizeof(uart_dma_buffer));
        return;
			}

    // 检测encrypt_off命令，禁用加密存储
    if(strncmp((char *)uart_dma_buffer, "encrypt_off", 11) == 0)
			{
        write_log("Command: encrypt_off");
        set_encrypt_storage_mode(0);
        memset(uart_dma_buffer, 0, sizeof(uart_dma_buffer));
        return;
			}

    // 检测encrypt_status命令，显示加密存储状态
    if(strncmp((char *)uart_dma_buffer, "encrypt_status", 14) == 0)
			{
        uint8_t status = get_encrypt_storage_mode();
        char log_msg[64];
        sprintf(log_msg, "Command: encrypt_status - Mode: %s", status ? "ON" : "OFF");
        write_log(log_msg);
        my_printf(&huart1, "Encrypt storage mode: %s\r\n", status ? "ON" : "OFF");
        memset(uart_dma_buffer, 0, sizeof(uart_dma_buffer));
        return;
			}

    // 检测conf命令，读取配置文件（确保不匹配conf save和conf read）
    if(strncmp((char *)uart_dma_buffer, "conf", 4) == 0 &&
       strncmp((char *)uart_dma_buffer, "conf save", 9) != 0 &&
       strncmp((char *)uart_dma_buffer, "conf read", 9) != 0)
			{
//        my_printf(&huart1, "DEBUG: Detected conf command\r\n");
        write_log("Command: conf");
        read_config_file();
        memset(uart_dma_buffer, 0, sizeof(uart_dma_buffer));
        return;
			}

    my_printf(&huart1, "data content: %s\n", uart_dma_buffer);
    memset(uart_dma_buffer, 0, sizeof(uart_dma_buffer));
}

/**
 * @brief 获取当前数据格式模式
 * @return 0=正常格式，1=HEX格式
 */
uint8_t get_hide_mode(void)
{
    return hide_mode;
}
