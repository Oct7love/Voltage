
#include "adc_app.h"
#include "dac_app.h"
#include "selftest_app.h" // 包含read_ratio_from_config函数声明
#include "math.h"
#include "string.h"
#include "flash_app.h"

// --- 宏定义与外部变量 ---
#define BUFFER_SIZE 1000       // DMA 缓冲区大小 (总点数)

// Flash存储地址相关参数
#define ADC_FLASH_START_ADDR   0x08010000  // ADC数据在Flash中的起始地址 (注意：请根据你的MCU型号修改为合法地址)
#define ADC_FLASH_END_ADDR     0x08020000  // 结束地址 (根据实际Flash大小调整)
#define ADC_DATA_SIZE          4         // 每个ADC记录占4字节

// 全局变量，用于记录下一个写入的地址位置
static uint32_t next_adc_addr = ADC_FLASH_START_ADDR;

// --- 全局句柄声明 --- 
extern DMA_HandleTypeDef hdma_adc1; // 声明外部 ADC1 对应的 DMA 句柄
extern ADC_HandleTypeDef hadc1;    // ADC1 句柄
extern UART_HandleTypeDef huart1; // 用于 my_printf 的 UART 句柄
extern TIM_HandleTypeDef htim3;   // 声明用于触发ADC的定时器句柄

// --- 全局变量 ---
uint32_t adc_proc_val_buffer[BUFFER_SIZE]; // 用于存储处理后的 ADC 数据
__IO uint32_t adc_val_buffer[BUFFER_SIZE]; // DMA 目标缓冲区 (存储原始 ADC 数据)
__IO uint8_t AdcConvEnd = 0;             // ADC 转换完成标志 (一轮采集)
__IO uint32_t voltage;                   // 临时电压变量

// --- 初始化函数 (在 main 函数初始化部分调用) ---
void adc_tim_dma_init(void)
{
    // 启动 ADC 的 DMA 模式，采集 BUFFER_SIZE 个数据
    // 注意：在此函数调用前, hadc1 需已配置为定时器触发的扫描模式
    //       且 DMA 需配置为 Normal 模式 (非循环模式)
    HAL_ADC_Start_DMA(&hadc1, (uint32_t *)adc_val_buffer, BUFFER_SIZE);
    
    // 正式启动 DMA 的半传输中断 (如果需要处理半满事件)
    // 此处代码是禁用了半传输中断，只关心全满中断
    __HAL_DMA_DISABLE_IT(&hdma_adc1, DMA_IT_HT);
    
    // 注意：若使用定时器触发，需在此处启动定时器
    HAL_TIM_Base_Start(&htim3); // 替换 htimX 为实际的定时器句柄
}

// --- ADC 转换完成回调函数 (在 DMA TC 中断中被调用) ---
// 当 DMA 传输完成 (Normal 模式下采满 BUFFER_SIZE 个数据) 时被调用
void HAL_ADC_ConvCpltCallback(ADC_HandleTypeDef* hadc)
{
    // 判断是否是我们关注的 ADC (hadc1) 完成了转换
    if (hadc->Instance == ADC1) // 等同于 if(hadc == &hadc1)
    {
        HAL_ADC_Stop_DMA(hadc);

        // 设置转换完成标志，通知后台程序数据已准备好
        AdcConvEnd = 1;
    }
}

// --- ADC后台处理任务 --- 
// adc_task() 应该在主循环中被轮询调用
void adc_task(void)
{
    // 检查转换完成标志
    if (AdcConvEnd)
    {
        // 数据处理: 将原始 ADC 数据复制到处理缓冲区
        // 这里的示例逻辑是直接复制，可以根据需求进行滤波、计算等处理
        for(uint16_t i = 0; i < BUFFER_SIZE; i++)
        {
            adc_proc_val_buffer[i] = adc_val_buffer[i];
        }

        // 通过串口打印部分采集数据 (用于调试)
        for(uint16_t i = 0; i < 10; i++) // 仅打印前10个点作为示例
        {
            // 注意: my_printf 是自定义函数, 需确保其实现正确
            voltage = adc_proc_val_buffer[i] * 3300 / 4095; // 12位ADC，满量程为4095
//            my_printf(&huart1, "ADC Raw: %d, Voltage: %lu.%03luV\r\n", 
//                      (int)adc_proc_val_buffer[i], voltage / 1000, voltage % 1000);
        }

        // 清空处理缓冲区 (可选, 根据应用需求)
        // memset(adc_proc_val_buffer, 0, sizeof(adc_proc_val_buffer));

        // 清除转换完成标志，准备下一次采集
        AdcConvEnd = 0;

        // 重新启动 ADC 和 DMA，采集下一批数据
        // 注意: 需确保 ADC 状态适合重启 (没有错误发生)
        HAL_ADC_Start_DMA(&hadc1, (uint32_t *)adc_val_buffer, BUFFER_SIZE);
        
        // 再次禁用半传输中断 (因为 Start_DMA 可能会重新使能它)
        __HAL_DMA_DISABLE_IT(&hdma_adc1, DMA_IT_HT);
    }
}

// --- Flash 存储与读取 ---

/**
 * @brief 将最新采集到的一个ADC值保存到Flash
 */
void save_adc_to_flash(void)
{
    uint8_t data_buffer[ADC_DATA_SIZE];
    uint32_t latest_adc_value;
    
    // 获取最新的ADC值
    latest_adc_value = get_latest_adc_raw();
    
    // 准备数据缓冲区 (大端模式)
    data_buffer[0] = (latest_adc_value >> 24) & 0xFF; // 最高字节
    data_buffer[1] = (latest_adc_value >> 16) & 0xFF;
    data_buffer[2] = (latest_adc_value >> 8) & 0xFF;
    data_buffer[3] = latest_adc_value & 0xFF;         // 最低字节
    
    // 检查当前地址是否跨越扇区边界，如果是则先擦除扇区
    if ((next_adc_addr & 0xFFF) == 0) { // 假设Flash扇区大小为4KB
        my_printf(&huart1, "正在擦除扇区 0x%lX...\r\n", next_adc_addr);
        spi_flash_sector_erase(next_adc_addr);
        my_printf(&huart1, "擦除完成\r\n");
    }
    
    // 写入数据到Flash
    uint32_t voltage_mv = latest_adc_value * 3300 / 4095;
    my_printf(&huart1, "正在保存ADC值 %lu (电压: %lu.%03luV) 到地址 0x%lX...\r\n", 
              latest_adc_value, 
              voltage_mv / 1000, 
              voltage_mv % 1000,
              next_adc_addr);
              
    spi_flash_buffer_write(data_buffer, next_adc_addr, ADC_DATA_SIZE);
    
    // 更新下一个写入的地址
    next_adc_addr += ADC_DATA_SIZE;
    
    // 如果地址超出范围，则循环回到起始位置
    if (next_adc_addr >= ADC_FLASH_END_ADDR) {
        next_adc_addr = ADC_FLASH_START_ADDR;
        my_printf(&huart1, "Flash地址循环回到起始位置\r\n");
    }
    
    my_printf(&huart1, "ADC值已成功保存到Flash\r\n");
    
    // 可选：回读数据进行校验
    uint8_t verify_buffer[ADC_DATA_SIZE];
    spi_flash_buffer_read(verify_buffer, next_adc_addr - ADC_DATA_SIZE, ADC_DATA_SIZE);
    
    uint32_t read_value = (verify_buffer[0] << 24) | (verify_buffer[1] << 16) | 
                         (verify_buffer[2] << 8) | verify_buffer[3];
                         
    if (read_value == latest_adc_value) {
        my_printf(&huart1, "数据回读校验成功\r\n");
    } else {
        my_printf(&huart1, "错误：数据回读校验失败\r\n");
    }
}

/**
 * @brief 获取最新的ADC原始值
 * @return ADC原始值
 */
uint32_t get_latest_adc_raw(void)
{
    // 返回处理缓冲区中的最新值
    if(BUFFER_SIZE > 0) {
        // 通常我们认为缓冲区最后一个值是最新的
        return adc_proc_val_buffer[BUFFER_SIZE - 1];
    }
    return 0;
}

/**
 * @brief 获取最新的ADC电压值（应用变比计算）
 * @return 电压值（V）
 */
float get_latest_adc_voltage(void)
{
    uint32_t adc_raw = get_latest_adc_raw();
    float base_voltage, ratio_value;

    // 转换为基础电压值（参考电压3.3V，12位ADC）
    base_voltage = (float)adc_raw * 3.3f / 4095.0f;

    // 读取变比值并应用
    if(read_ratio_from_config(&ratio_value)) {
        // 应用变比计算：实际电压 = 基础电压 × 变比
        return base_voltage * ratio_value;
    } else {
        // 如果读取变比失败，使用默认变比1.0（即不变）
        return base_voltage * 1.0f;
    }
}



