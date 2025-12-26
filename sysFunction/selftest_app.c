#include "selftest_app.h"
#include "uart_app.h"
#include "gd25qxx.h"
#include "ff.h"
#include "fatfs.h"
#include "string.h"
#include "stdio.h"
#include "rtc.h"
#include "adc_app.h"
#include "ebtn_app.h"

// 备份域安全操作的状态跟踪（已禁用）
// static uint8_t backup_domain_tested = 0;
// static uint8_t backup_domain_available = 0;

// 设备ID存储地址定义（Flash扇区）
#define DEVICE_ID_FLASH_ADDR    0x08010000  // 使用Flash的第64KB位置存储设备ID
#define DEVICE_ID_LENGTH        32          // 设备ID字符串长度
/**
 * @brief 系统自检主函数
 */
void system_selftest(void)
{
    uint32_t flash_id = 0;
    uint32_t sd_size_kb = 0;
    uint8_t flash_result, sd_result;
    char rtc_time[32];
    char log_msg[128];

    my_printf(&huart1, "======System selftest======\r\n");
    write_log("Command: test - System selftest started");
    // Flash自检
    flash_result = flash_selftest(&flash_id);
    if(flash_result) {
        my_printf(&huart1, "flash..........ok\r\n");
        sprintf(log_msg, "Flash selftest: OK, ID=0x%08lX", flash_id);
        write_log(log_msg);
    } else {
        my_printf(&huart1, "flash..........fail\r\n");
        write_log("Flash selftest: FAIL");
    }
    // SD卡自检
    sd_result = sd_selftest(&sd_size_kb);
    if(sd_result) {
        my_printf(&huart1, "TF card..........ok\r\n");
        sprintf(log_msg, "TF card selftest: OK, Size=%lu KB", sd_size_kb);
        write_log(log_msg);
    } else {
        my_printf(&huart1, "TF card..........fail\r\n");
        write_log("TF card selftest: FAIL");
    }
    // 显示详细信息
    if(flash_result) {
        my_printf(&huart1, "flash ID:0x%lX\r\n", flash_id);
    }
    if(sd_result) {
        my_printf(&huart1, "TF card memory: %lu KB\r\n", sd_size_kb);
    }
    // 显示RTC时间
    get_rtc_time_string(rtc_time);
    my_printf(&huart1, "RTC:%s\r\n", rtc_time);
    sprintf(log_msg, "RTC time: %s", rtc_time);
    write_log(log_msg);

    my_printf(&huart1, "======System selftest======\r\n");

    // 记录自检完成
    if(flash_result && sd_result) {
        write_log("System selftest completed: ALL OK");
    } else {
        write_log("System selftest completed: SOME FAILED");
    }
}

/**
 * @brief SPI	通信测试函数
 * @return 1成�	�，0失败
 */
uint8_t spi_communication_test(void)
{
    uint8_t test_data = 0xAA;
    uint8_t received_data = 0;

    // 测试SPI通信（不选择Flash芯片，只测试SPI本身）
    HAL_StatusTypeDef status = HAL_SPI_TransmitReceive(&hspi2, &test_data, &received_data, 1, 1000);

    return (status == HAL_OK) ? 1 : 0;
}

/**
 * @brief Flash自检函数
 * @param flash_id 返回的Flash ID
 * @return 1成功，0失败
 */
uint8_t flash_selftest(uint32_t *flash_id)
{
    uint32_t alt_id = 0;

    // 首先测试SPI通信
    if(!spi_communication_test()) {
        return 0;
    }

    // 初始化SPI Flash
    spi_flash_init();

    // 添加小延时确保初始化完成
    HAL_Delay(10);

    // 方法1：使用JEDEC ID命令(0x9F)读取Flash ID
    *flash_id = spi_flash_read_id();

    // 检查JEDEC ID是否有效
    if(*flash_id != 0 && *flash_id != 0xFFFFFF) {
        uint8_t manufacturer = (*flash_id >> 16) & 0xFF;

        // 检查是否为常见的Flash制造商ID
        if(manufacturer == 0xC8 || manufacturer == 0xEF || manufacturer == 0x20 ||
           manufacturer == 0x1F || manufacturer == 0xBF || manufacturer == 0x01) {
            return 1; // 成功
        }
    }

    // 方法2：如果JEDEC ID失败，尝试备用方法(0x90)
    alt_id = spi_flash_read_id_alt();

    if(alt_id != 0 && alt_id != 0xFFFF) {
        uint8_t manufacturer = (alt_id >> 8) & 0xFF;

        // 检查备用方法的制造商ID
        if(manufacturer == 0xC8 || manufacturer == 0xEF || manufacturer == 0x20 ||
           manufacturer == 0x1F || manufacturer == 0xBF || manufacturer == 0x01) {
            *flash_id = alt_id; // 使用备用ID
            return 1; // 成功
        }
    }

    return 0; // 失败
}

/**
 * @brief SD卡自检函数
 * @param sd_size_kb 返回的SD卡容量（KB）
 * @return 1成功，0失败
 */
uint8_t sd_selftest(uint32_t *sd_size_kb)
{
    FRESULT res;
    FATFS *fs;
    DWORD fre_clust, fre_sect, tot_sect;
    
    // 尝试挂载文件系统
    res = f_mount(&SDFatFS, SDPath, 1);
    if(res != FR_OK) {
        return 0; // 挂载失败
    }
    
    // 获取磁盘信息
    res = f_getfree(SDPath, &fre_clust, &fs);
    if(res != FR_OK) {
        return 0; // 获取信息失败
    }
    
    // 计算总扇区数
    tot_sect = (fs->n_fatent - 2) * fs->csize;
    
    // 转换为KB（假设扇区大小为512字节）
    *sd_size_kb = tot_sect / 2;
    
    return 1; // 成功
}

/**
 * @brief 获取RTC时间字符串
 * @param time_str 时间字符串缓冲区
 */
void get_rtc_time_string(char *time_str)
{
    RTC_TimeTypeDef sTime = {0};
    RTC_DateTypeDef sDate = {0};

    // 获取RTC时间和日期
    if(HAL_RTC_GetTime(&hrtc, &sTime, RTC_FORMAT_BIN) == HAL_OK) {
        if(HAL_RTC_GetDate(&hrtc, &sDate, RTC_FORMAT_BIN) == HAL_OK) {
            // 格式化时间字符串：YYYY-MM-DD HH:MM:SS
            // 注意：RTC的年份是从2000年开始的偏移量
            sprintf(time_str, "20%02d-%02d-%02d %02d:%02d:%02d",
                    sDate.Year, sDate.Month, sDate.Date,
                    sTime.Hours, sTime.Minutes, sTime.Seconds);
        } else {
            // 获取日期失败
            sprintf(time_str, "RTC Date Error");
        }
    } else {
        // 获取时间失败
        sprintf(time_str, "RTC Time Error");
    }
}

/*
// 备份域相关函数已禁用，确保系统稳定
uint8_t safe_backup_access_enable(void)
{
    __HAL_RCC_PWR_CLK_ENABLE();
    HAL_Delay(1);
    HAL_PWR_EnableBkUpAccess();
    HAL_Delay(1);
    return 1;
}

void safe_backup_access_disable(void)
{
    HAL_PWR_DisableBkUpAccess();
}

uint8_t safe_backup_read(uint32_t *value)
{
    if(!backup_domain_available) {
        return 0;
    }
    *value = HAL_RTCEx_BKUPRead(&hrtc, RTC_BKP_DR1);
    return 1;
}

uint8_t safe_backup_write(uint32_t value)
{
    if(!backup_domain_available) {
        return 0;
    }
    HAL_RTCEx_BKUPWrite(&hrtc, RTC_BKP_DR1, value);
    return 1;
}

uint8_t test_backup_domain(void)
{
    if(backup_domain_tested) {
        return backup_domain_available;
    }

    uint32_t test_value = 0;
    uint32_t read_value = 0;

    if(!safe_backup_access_enable()) {
        backup_domain_tested = 1;
        backup_domain_available = 0;
        return 0;
    }

    test_value = HAL_RTCEx_BKUPRead(&hrtc, RTC_BKP_DR1);
    HAL_RTCEx_BKUPWrite(&hrtc, RTC_BKP_DR1, 0xABCD1234);
    read_value = HAL_RTCEx_BKUPRead(&hrtc, RTC_BKP_DR1);
    HAL_RTCEx_BKUPWrite(&hrtc, RTC_BKP_DR1, test_value);
    safe_backup_access_disable();

    if(read_value == 0xABCD1234) {
        backup_domain_available = 1;
        my_printf(&huart1, "Backup domain test: OK\r\n");
    } else {
        backup_domain_available = 0;
        my_printf(&huart1, "Backup domain test: FAIL\r\n");
    }

    backup_domain_tested = 1;
    return backup_domain_available;
}
*/

/**
 * @brief 简单的RTC状态显示
 */
void rtc_backup_init(void)
{
    char time_str[32];
    get_rtc_time_string(time_str);
//    my_printf(&huart1, "RTC time: %s\r\n", time_str);
}

/**
 * @brief RTC时间输入处理函数
 * @param time_input 时间输入字符串
 * 注意：如果中文显示乱码，可以修改输出为英文
 */
void rtc_time_input_handler(char *time_input)
{
    int year, month, day, hour, minute, second;
    RTC_TimeTypeDef sTime = {0};
    RTC_DateTypeDef sDate = {0};
    char time_str[32];

    // 解析时间格式：YYYY-MM-DD HH:MM:SS
    // 例如：2025-01-01 12:00:30
    if(sscanf(time_input, "%d-%d-%d %d:%d:%d",
              &year, &month, &day, &hour, &minute, &second) == 6) {

        // 验证时间参数有效性
        if(year >= 2000 && year <= 2099 &&
           month >= 1 && month <= 12 &&
           day >= 1 && day <= 31 &&
           hour >= 0 && hour <= 23 &&
           minute >= 0 && minute <= 59 &&
           second >= 0 && second <= 59) {

            // 设置日期
            sDate.Year = year - 2000; // RTC年份从2000年开始
            sDate.Month = month;
            sDate.Date = day;
            sDate.WeekDay = RTC_WEEKDAY_MONDAY; // 简化处理，固定为周一

            // 设置时间
            sTime.Hours = hour;
            sTime.Minutes = minute;
            sTime.Seconds = second;
            sTime.DayLightSaving = RTC_DAYLIGHTSAVING_NONE;
            sTime.StoreOperation = RTC_STOREOPERATION_RESET;

            // 写入RTC
            if(HAL_RTC_SetTime(&hrtc, &sTime, RTC_FORMAT_BIN) == HAL_OK &&
               HAL_RTC_SetDate(&hrtc, &sDate, RTC_FORMAT_BIN) == HAL_OK) {

                // 配置成功，读取并显示当前时间
                get_rtc_time_string(time_str);
                my_printf(&huart1, "RTC Config success\r\n"); // RTC配置成功
                my_printf(&huart1, "Time: %s\r\n", time_str); // 时间:

                // 记录日志
                char log_msg[128];
                sprintf(log_msg, "RTC time set to: %s", time_str);
                write_log(log_msg);

                // 备份域功能已禁用
                // if(backup_domain_available) {
                //     if(safe_backup_access_enable()) {
                //         if(safe_backup_write(0x32F2)) {
                //             my_printf(&huart1, "Backup flag set\r\n");
                //         }
                //         safe_backup_access_disable();
                //     }
                // }

            } else {
                my_printf(&huart1, "RTC\xC5\xE4\xD6\xC3\xCA\xA7\xB0\xDC\r\n"); // RTC配置失败
                write_log("RTC time setting failed");
            }
        } else {
            my_printf(&huart1, "\xCA\xB1\xBC\xE4\xB2\xCE\xCA\xFD\xCE\xDE\xD0\xA7\r\n"); // 时间参数无效
            my_printf(&huart1, "\xD3\xD0\xD0\xA7\xB7\xB6\xCE\xA7: \xC4\xEA\xB7\xDD(2000-2099), \xD4\xC2\xB7\xDD(1-12), \xC8\xD5\xC6\xDA(1-31), \xCA\xB1\xB7\xD6\xC3\xEB(0-59)\r\n"); // 有效范围: 年份(2000-2099), 月份(1-12), 日期(1-31), 时分秒(0-59)
        }
    } else {
        my_printf(&huart1, "\xCA\xB1\xBC\xE4\xB8\xF1\xCA\xBD\xB4\xED\xCE\xF3\r\n"); // 时间格式错误
        my_printf(&huart1, "\xD5\xFD\xC8\xB7\xB8\xF1\xCA\xBD: YYYY-MM-DD HH:MM:SS\r\n"); // 正确格式: YYYY-MM-DD HH:MM:SS
        my_printf(&huart1, "\xC0\xFD\xC8\xE7: 2025-01-01 12:00:30\r\n"); // 例如: 2025-01-01 12:00:30
    }
}

/**
 * @brief 读取配置文件函数
 */
void read_config_file(void)
{
    FRESULT res;
    FIL config_file;
    char line_buffer[128];
    char ratio_value[32] = {0};
    char limit_value[32] = {0};
    UINT bytes_read;
    uint8_t ratio_found = 0, limit_found = 0;

    // 挂载文件系统
    res = f_mount(&SDFatFS, SDPath, 1);
    if(res != FR_OK) {
        my_printf(&huart1, "SD card mount failed\r\n");
        return;
    }

    // 尝试打开config.ini文件
    res = f_open(&config_file, "/config.ini", FA_READ);
    if(res != FR_OK) {
        my_printf(&huart1, "config.ini file not found.\r\n");
        f_mount(NULL, SDPath, 0); // 卸载文件系统
        return;
    }

    // 逐行读取文件内容
    while(f_gets(line_buffer, sizeof(line_buffer), &config_file) != NULL) {
        // 去除行尾的换行符
        char *newline = strchr(line_buffer, '\n');
        if(newline) *newline = '\0';
        char *carriage = strchr(line_buffer, '\r');
        if(carriage) *carriage = '\0';

        // 查找Cho=值
        if(strncmp(line_buffer, "Cho=", 4) == 0) {
            strcpy(ratio_value, line_buffer + 4);
            ratio_found = 1;
        }
        // 查找Ch0=值
        else if(strncmp(line_buffer, "Ch0=", 4) == 0) {
            strcpy(limit_value, line_buffer + 4);
            limit_found = 1;
        }
    }

    // 关闭文件
    f_close(&config_file);

    // 卸载文件系统
    f_mount(NULL, SDPath, 0);

    // 输出结果
    if(ratio_found && limit_found) {
        my_printf(&huart1, "Ratio = %s\r\n", ratio_value);
        my_printf(&huart1, "Limit = %s\r\n", limit_value);
        my_printf(&huart1, "config read success\r\n");
    } else {
        my_printf(&huart1, "config.ini format error\r\n");
    }
}

/**
 * @brief 创建默认配置文件（仅在文件不存在时）
 */
void create_default_config(void)
{
    FRESULT res;
    FIL config_file;
    const char* config_content = "[Ratio]\r\nCho=10.5\r\n[Limit]\r\nCh0=100\r\n";
    UINT bytes_written;

    // 挂载文件系统
    res = f_mount(&SDFatFS, SDPath, 1);
    if(res != FR_OK) {
        // SD卡挂载失败，静默返回（避免启动时的错误信息）
        return;
    }

    // 检查config.ini文件是否存在
    res = f_open(&config_file, "/config.ini", FA_READ);
    if(res == FR_OK) {
        // 文件已存在，关闭并返回
        f_close(&config_file);
        f_mount(NULL, SDPath, 0);
        return;
    }

    // 文件不存在，创建默认配置文件
    res = f_open(&config_file, "/config.ini", FA_CREATE_NEW | FA_WRITE);
    if(res == FR_OK) {
        // 写入默认配置内容
        res = f_write(&config_file, config_content, strlen(config_content), &bytes_written);
        if(res == FR_OK && bytes_written == strlen(config_content)) {
            // 静默创建，不输出信息
        }
        f_close(&config_file);
    }

    // 卸载文件系统
    f_mount(NULL, SDPath, 0);
}

/**
 * @brief 显示当前RTC时间
 */
void rtc_show_current_time(void)
{
    char time_str[32];

    // 获取当前RTC时间
    get_rtc_time_string(time_str);

    // 输出当前时间
    my_printf(&huart1, "Current Time: %s\r\n", time_str);
}

/**
 * @brief 读取配置文件中的变比值
 * @param ratio_value 返回的变比值
 * @return 1成功，0失败
 */
uint8_t read_ratio_from_config(float *ratio_value)
{
    FRESULT res;
    FIL config_file;
    char line_buffer[128];
    char ratio_str[32] = {0};
    uint8_t ratio_found = 0;

    // 挂载文件系统
    res = f_mount(&SDFatFS, SDPath, 1);
    if(res != FR_OK) {
        return 0;
    }

    // 尝试打开config.ini文件
    res = f_open(&config_file, "/config.ini", FA_READ);
    if(res != FR_OK) {
        f_mount(NULL, SDPath, 0);
        return 0;
    }

    // 逐行读取文件内容
    while(f_gets(line_buffer, sizeof(line_buffer), &config_file) != NULL) {
        // 去除行尾的换行符
        char *newline = strchr(line_buffer, '\n');
        if(newline) *newline = '\0';
        char *carriage = strchr(line_buffer, '\r');
        if(carriage) *carriage = '\0';

        // 查找Cho=值
        if(strncmp(line_buffer, "Cho=", 4) == 0) {
            strcpy(ratio_str, line_buffer + 4);
            ratio_found = 1;
            break;
        }
    }

    // 关闭文件
    f_close(&config_file);
    f_mount(NULL, SDPath, 0);

    if(ratio_found) {
        *ratio_value = atof(ratio_str);
        return 1;
    }

    return 0;
}

/**
 * @brief 更新配置文件中的变比值
 * @param new_ratio 新的变比值
 * @return 1成功，0失败
 */
uint8_t update_ratio_in_config(float new_ratio)
{
    FRESULT res;
    FIL config_file;
    char line_buffer[128];
    char new_content[512] = {0};
    char temp_line[128];
    uint8_t ratio_updated = 0;

    // 挂载文件系统
    res = f_mount(&SDFatFS, SDPath, 1);
    if(res != FR_OK) {
        return 0;
    }

    // 读取原文件内容
    res = f_open(&config_file, "/config.ini", FA_READ);
    if(res != FR_OK) {
        f_mount(NULL, SDPath, 0);
        return 0;
    }

    // 逐行读取并修改Cho值
    while(f_gets(line_buffer, sizeof(line_buffer), &config_file) != NULL) {
        // 去除行尾的换行符
        char *newline = strchr(line_buffer, '\n');
        if(newline) *newline = '\0';
        char *carriage = strchr(line_buffer, '\r');
        if(carriage) *carriage = '\0';

        // 如果是Cho行，替换为新值
        if(strncmp(line_buffer, "Cho=", 4) == 0) {
            sprintf(temp_line, "Cho=%.1f\r\n", new_ratio);
            ratio_updated = 1;
        } else {
            sprintf(temp_line, "%s\r\n", line_buffer);
        }

        strcat(new_content, temp_line);
    }

    f_close(&config_file);

    // 重新写入文件
    if(ratio_updated) {
        res = f_open(&config_file, "/config.ini", FA_CREATE_ALWAYS | FA_WRITE);
        if(res == FR_OK) {
            UINT bytes_written;
            res = f_write(&config_file, new_content, strlen(new_content), &bytes_written);
            f_close(&config_file);

            if(res == FR_OK && bytes_written == strlen(new_content)) {
                f_mount(NULL, SDPath, 0);
                return 1;
            }
        }
    }

    f_mount(NULL, SDPath, 0);
    return 0;
}

/**
 * @brief 开始变比配置，显示当前值并提示输入
 */
void ratio_config_start(void)
{
    float current_ratio = 0.0;

    // 读取当前变比值
    if(read_ratio_from_config(&current_ratio)) {
        my_printf(&huart1, "Ratio=%.1f\r\n", current_ratio);
    } else {
        my_printf(&huart1, "Ratio=1.0\r\n"); // 默认值
    }

    my_printf(&huart1, "Input value(0~100):\r\n");
}

/**
 * @brief 处理变比输入
 * @param input 输入的变比字符串
 */
void ratio_input_handler(char *input)
{
    float new_ratio;
    float current_ratio = 0.0;

    // 读取当前变比值
    if(!read_ratio_from_config(&current_ratio)) {
        current_ratio = 1.0; // 默认值
    }

    // 解析输入的变比值
    new_ratio = atof(input);

    // 验证输入有效性
    if(new_ratio < 0.0 || new_ratio > 100.0) {
        my_printf(&huart1, "ratio invalid\r\n");
        my_printf(&huart1, "Ratio=%.1f\r\n", current_ratio);
        char log_msg[128];
        sprintf(log_msg, "Ratio setting failed: invalid value %.1f", new_ratio);
        write_log(log_msg);
        return;
    }

    // 更新配置文件
    if(update_ratio_in_config(new_ratio)) {
        my_printf(&huart1, "ratio modified success\r\n");
        my_printf(&huart1, "Ratio= %.1f\r\n", new_ratio);
        char log_msg[128];
        sprintf(log_msg, "Ratio set to: %.1f", new_ratio);
        write_log(log_msg);
    } else {
        my_printf(&huart1, "ratio update failed\r\n");
        my_printf(&huart1, "Ratio=%.1f\r\n", current_ratio);
        write_log("Ratio setting failed: file update error");
    }
}

/**
 * @brief 读取配置文件中的阈值
 * @param limit_value 返回的阈值
 * @return 1成功，0失败
 */
uint8_t read_limit_from_config(float *limit_value)
{
    FRESULT res;
    FIL config_file;
    char line_buffer[128];
    char limit_str[32] = {0};
    uint8_t limit_found = 0;

    // 挂载文件系统
    res = f_mount(&SDFatFS, SDPath, 1);
    if(res != FR_OK) {
        return 0;
    }

    // 尝试打开config.ini文件
    res = f_open(&config_file, "/config.ini", FA_READ);
    if(res != FR_OK) {
        f_mount(NULL, SDPath, 0);
        return 0;
    }

    // 逐行读取文件内容
    while(f_gets(line_buffer, sizeof(line_buffer), &config_file) != NULL) {
        // 去除行尾的换行符
        char *newline = strchr(line_buffer, '\n');
        if(newline) *newline = '\0';
        char *carriage = strchr(line_buffer, '\r');
        if(carriage) *carriage = '\0';

        // 查找Ch0=值
        if(strncmp(line_buffer, "Ch0=", 4) == 0) {
            strcpy(limit_str, line_buffer + 4);
            limit_found = 1;
            break;
        }
    }

    // 关闭文件
    f_close(&config_file);
    f_mount(NULL, SDPath, 0);

    if(limit_found) {
        *limit_value = atof(limit_str);
        return 1;
    }

    return 0;
}

/**
 * @brief 更新配置文件中的阈值
 * @param new_limit 新的阈值
 * @return 1成功，0失败
 */
uint8_t update_limit_in_config(float new_limit)
{
    FRESULT res;
    FIL config_file;
    char line_buffer[128];
    char new_content[512] = {0};
    char temp_line[128];
    uint8_t limit_updated = 0;

    // 挂载文件系统
    res = f_mount(&SDFatFS, SDPath, 1);
    if(res != FR_OK) {
        return 0;
    }

    // 读取原文件内容
    res = f_open(&config_file, "/config.ini", FA_READ);
    if(res != FR_OK) {
        f_mount(NULL, SDPath, 0);
        return 0;
    }

    // 逐行读取并修改Ch0值
    while(f_gets(line_buffer, sizeof(line_buffer), &config_file) != NULL) {
        // 去除行尾的换行符
        char *newline = strchr(line_buffer, '\n');
        if(newline) *newline = '\0';
        char *carriage = strchr(line_buffer, '\r');
        if(carriage) *carriage = '\0';

        // 如果是Ch0行，替换为新值
        if(strncmp(line_buffer, "Ch0=", 4) == 0) {
            sprintf(temp_line, "Ch0=%.2f\r\n", new_limit);
            limit_updated = 1;
        } else {
            sprintf(temp_line, "%s\r\n", line_buffer);
        }

        strcat(new_content, temp_line);
    }

    f_close(&config_file);

    // 重新写入文件
    if(limit_updated) {
        res = f_open(&config_file, "/config.ini", FA_CREATE_ALWAYS | FA_WRITE);
        if(res == FR_OK) {
            UINT bytes_written;
            res = f_write(&config_file, new_content, strlen(new_content), &bytes_written);
            f_close(&config_file);

            if(res == FR_OK && bytes_written == strlen(new_content)) {
                f_mount(NULL, SDPath, 0);
                return 1;
            }
        }
    }

    f_mount(NULL, SDPath, 0);
    return 0;
}

/**
 * @brief 开始阈值配置，显示当前值并提示输入
 */
void limit_config_start(void)
{
    float current_limit = 0.0;

    // 读取当前阈值
    if(read_limit_from_config(&current_limit)) {
        my_printf(&huart1, "limit=%.2f\r\n", current_limit);
    } else {
        my_printf(&huart1, "limit=1.0\r\n"); // 默认值
    }

    my_printf(&huart1, "Input value(0~200):\r\n");
}

/**
 * @brief 处理阈值输入
 * @param input 输入的阈值字符串
 */
void limit_input_handler(char *input)
{
    float new_limit;
    float current_limit = 0.0;

    // 读取当前阈值
    if(!read_limit_from_config(&current_limit)) {
        current_limit = 1.0; // 默认值
    }

    // 解析输入的阈值
    new_limit = atof(input);

    // 验证输入有效性
    if(new_limit < 0.0 || new_limit > 200.0) {
        my_printf(&huart1, "limit invalid\r\n");
        my_printf(&huart1, "limit = %.2f\r\n", current_limit);
        char log_msg[128];
        sprintf(log_msg, "Limit setting failed: invalid value %.2f", new_limit);
        write_log(log_msg);
        return;
    }

    // 更新配置文件
    if(update_limit_in_config(new_limit)) {
        my_printf(&huart1, "limit modified success\r\n");
        my_printf(&huart1, "limit =%.2f\r\n", new_limit);
        char log_msg[128];
        sprintf(log_msg, "Limit set to: %.2f", new_limit);
        write_log(log_msg);
    } else {
        my_printf(&huart1, "limit update failed\r\n");
        my_printf(&huart1, "limit = %.2f\r\n", current_limit);
        write_log("Limit setting failed: file update error");
    }
}

// Flash存储地址定义
#define FLASH_PARAM_ADDR 0x1000  // 参数存储地址（4KB偏移）
#define FLASH_PARAM_MAGIC 0x12345678  // 魔数，用于验证数据有效性

// 参数结构体
typedef struct {
    uint32_t magic;      // 魔数
    float ratio;         // 变比值
    float limit;         // 阈值
    uint32_t checksum;   // 校验和
} flash_param_t;

/**
 * @brief 计算校验和
 * @param data 数据指针
 * @param size 数据大小
 * @return 校验和
 */
uint32_t calculate_checksum(uint8_t *data, uint32_t size)
{
    uint32_t checksum = 0;
    for(uint32_t i = 0; i < size; i++) {
        checksum += data[i];
    }
    return checksum;
}

/**
 * @brief 保存参数到Flash
 */
void config_save_to_flash(void)
{
    flash_param_t param;
    float ratio_value = 0.0, limit_value = 0.0;

//    my_printf(&huart1, "Starting config save to flash...\r\n");

    // 读取当前参数
    if(!read_ratio_from_config(&ratio_value)) {
        ratio_value = 10.5; // 默认值
        my_printf(&huart1, "Using default ratio: %.1f\r\n", ratio_value);
    }
    if(!read_limit_from_config(&limit_value)) {
        limit_value = 100.0; // 默认值
        my_printf(&huart1, "Using default limit: %.2f\r\n", limit_value);
    }

    // 显示当前参数
    my_printf(&huart1, "ratio:%.1f\r\n", ratio_value);
    my_printf(&huart1, "limit: %.2f\r\n", limit_value);

    // 准备参数结构体
    param.magic = FLASH_PARAM_MAGIC;
    param.ratio = ratio_value;
    param.limit = limit_value;
    param.checksum = calculate_checksum((uint8_t*)&param, sizeof(flash_param_t) - sizeof(uint32_t));

//    my_printf(&huart1, "Initializing Flash...\r\n");
    // 初始化Flash
    spi_flash_init();

//    my_printf(&huart1, "Erasing Flash sector...\r\n");
    // 擦除扇区（4KB）
    spi_flash_sector_erase(FLASH_PARAM_ADDR);
    HAL_Delay(100); // 等待擦除完成

//    my_printf(&huart1, "Writing parameters to Flash...\r\n");
    // 写入参数
    spi_flash_buffer_write((uint8_t*)&param, FLASH_PARAM_ADDR, sizeof(flash_param_t));
    HAL_Delay(10); // 等待写入完成

    my_printf(&huart1, "save parameters to flash\r\n");
}

/**
 * @brief 从Flash读取参数
 */
void config_read_from_flash(void)
{
    flash_param_t param;
    uint32_t calculated_checksum;

    my_printf(&huart1, "read parameters from flash\r\n");

    // 初始化Flash
    spi_flash_init();
//    my_printf(&huart1, "Flash initialized\r\n");

    // 从Flash读取参数
    spi_flash_buffer_read((uint8_t*)&param, FLASH_PARAM_ADDR, sizeof(flash_param_t));
//    my_printf(&huart1, "Data read from flash, magic: 0x%lX\r\n", param.magic);

    // 验证魔数
    if(param.magic != FLASH_PARAM_MAGIC) {
        my_printf(&huart1, "no valid parameters in flash (expected: 0x%lX, got: 0x%lX)\r\n",
                  FLASH_PARAM_MAGIC, param.magic);
        return;
    }

    // 验证校验和
    calculated_checksum = calculate_checksum((uint8_t*)&param, sizeof(flash_param_t) - sizeof(uint32_t));
    if(calculated_checksum != param.checksum) {
        my_printf(&huart1, "flash parameters checksum error (expected: 0x%lX, got: 0x%lX)\r\n",
                  calculated_checksum, param.checksum);
        return;
    }

//    my_printf(&huart1, "Parameters validation successful\r\n");
    // 显示读取的参数
    my_printf(&huart1, "ratio: %.1f\r\n", param.ratio);
    my_printf(&huart1, "limit: %.2f\r\n", param.limit);
}

// 采样控制相关变量
static uint8_t sampling_mode = 0; // 0=停止，1=运行
static uint32_t sample_counter = 0; // 采样计数器
static uint32_t led_counter = 0; // LED闪烁计数器
// 文件存储相关变量
static uint8_t current_file_count = 0; // 当前文件中的数据条数
static char current_filename[64] = {0}; // 当前文件名
// 超限数据存储相关变量
static uint8_t overlimit_file_count = 0; // 当前超限文件中的数据条数
static char overlimit_filename[64] = {0}; // 当前超限文件名
// 日志存储相关变量
static uint32_t boot_count = 0; // 上电次数
static char log_filename[64] = {0}; // 当前日志文件名
// 加密数据存储相关变量
static uint8_t encrypt_storage_mode = 0; // 加密存储模式标志
static uint8_t hidedata_file_count = 0; // 当前加密文件中的数据条数
static char hidedata_filename[64] = {0}; // 当前加密文件名
static FIL file; // 文件对象
static DIR dir; // 目录对象

/**
 * @brief 获取ADC电压值（使用现有的DMA系统）
 * @return 电压值（V）
 */
float get_adc_voltage(void)
{
    // 使用现有的ADC DMA系统获取最新电压值
    return get_latest_adc_voltage();
}

/**
 * @brief 获取当前limit阈值
 * @return 阈值（V）
 */
float get_current_limit_value(void)
{
    float limit_value = 0.0;

    // 从配置文件读取limit值
    if(!read_limit_from_config(&limit_value)) 
			{
        limit_value = 100.0; // 默认值
    }

    return limit_value;
}

/**
 * @brief 获取FatFS错误代码的描述
 * @param res FatFS错误代码
 * @return 错误描述字符串
 */
const char* get_fatfs_error_desc(FRESULT res)
{
    switch(res) {
        case FR_OK: return "Success";
        case FR_DISK_ERR: return "Disk error";
        case FR_INT_ERR: return "Internal error";
        case FR_NOT_READY: return "Not ready";
        case FR_NO_FILE: return "No file";
        case FR_NO_PATH: return "No path";
        case FR_INVALID_NAME: return "Invalid name";
        case FR_DENIED: return "Access denied";
        case FR_EXIST: return "Already exists";
        case FR_INVALID_OBJECT: return "Invalid object";
        case FR_WRITE_PROTECTED: return "Write protected";
        case FR_INVALID_DRIVE: return "Invalid drive";
        case FR_NOT_ENABLED: return "Not enabled/No work area";
        case FR_NO_FILESYSTEM: return "No filesystem";
        case FR_MKFS_ABORTED: return "Format aborted";
        case FR_TIMEOUT: return "Timeout";
        case FR_LOCKED: return "File locked";
        case FR_NOT_ENOUGH_CORE: return "Not enough memory";
        case FR_TOO_MANY_OPEN_FILES: return "Too many open files";
        case FR_INVALID_PARAMETER: return "Invalid parameter";
        default: return "Unknown error";
    }
}

/**
 * @brief 将时间字符串转换为Unix时间戳
 * @param time_str 时间字符串格式："2025-01-01 12:30:45"
 * @return Unix时间戳
 */
uint32_t convert_time_to_unix(const char* time_str)
{
    int year, month, day, hour, minute, second;

    // 解析时间字符串
    sscanf(time_str, "%d-%d-%d %d:%d:%d", &year, &month, &day, &hour, &minute, &second);

    // 简化的Unix时间戳计算（基于2025-01-01 12:30:45 = 1735705845的示例）
    // 2025-01-01 00:00:00对应的Unix时间戳约为1735689600（UTC时间）
    // 但我们的RTC是北京时间（UTC+8），需要减去8小时偏移
    uint32_t base_timestamp = 1735689600 - (8 * 3600); // 2025-01-01 00:00:00 北京时间

    // 计算从2025-01-01 00:00:00开始的秒数
    uint32_t seconds_from_base = (day - 1) * 86400 + hour * 3600 + minute * 60 + second;

    // 简化月份处理（假设每月30天）
    seconds_from_base += (month - 1) * 30 * 86400;

    return base_timestamp + seconds_from_base;
}

/**
 * @brief 将电压值转换为HEX格式
 * @param voltage 电压值
 * @param hex_str 输出的HEX字符串（8字符）
 */
void convert_voltage_to_hex(float voltage, char* hex_str)
{
    // 分离整数部分和小数部分
    uint16_t integer_part = (uint16_t)voltage;
    float decimal_part = voltage - integer_part;

    // 小数部分转换：小数 * 65536
    uint16_t decimal_hex = (uint16_t)(decimal_part * 65536);

    // 格式化为8位HEX字符串（高位在前）
    sprintf(hex_str, "%04X%04X", integer_part, decimal_hex);
}

/**
 * @brief 输出HEX格式的采样数据
 * @param time_str 时间字符串
 * @param voltage 电压值
 * @param is_overlimit 是否超限
 */
void output_hex_format(const char* time_str, float voltage, uint8_t is_overlimit)
{
    char time_hex[9] = {0};
    char voltage_hex[9] = {0};

    // 转换时间戳为HEX
    uint32_t unix_time = convert_time_to_unix(time_str);
    sprintf(time_hex, "%08X", unix_time);

    // 转换电压为HEX
    convert_voltage_to_hex(voltage, voltage_hex);

    // 输出HEX格式数据
    if(is_overlimit) {
        my_printf(&huart1, "%s%s*\r\n", time_hex, voltage_hex);
    } else {
        my_printf(&huart1, "%s%s\r\n", time_hex, voltage_hex);
    }
}

/**
 * @brief 启动周期采样
 */
void start_periodic_sampling(void)
{
    sampling_mode = 1;
    sample_counter = 0;
    led_counter = 0;

    uint32_t cycle_ms = get_sample_cycle_from_key();
    uint32_t cycle_s = cycle_ms / 1000;

    my_printf(&huart1, "Periodic Sampling\r\n");
    my_printf(&huart1, "sample cycle: %lus\r\n", cycle_s);

    // 记录日志
    char log_msg[128];
    sprintf(log_msg, "Sampling started, cycle: %lus", cycle_s);
    write_log(log_msg);

    // 创建sample文件夹
    create_sample_folder();

    // 创建overLimit文件夹
    create_overlimit_folder();

    // 创建hideData文件夹
    create_hidedata_folder();

    // 重置文件计数，强制创建新文件
    current_file_count = 0;
    overlimit_file_count = 0;
    hidedata_file_count = 0;

    // 更新OLED显示
    update_oled_display();
}

/**
 * @brief 停止周期采样
 */
void stop_periodic_sampling(void)
{
    sampling_mode = 0;

    my_printf(&huart1, "Periodic Sampling STOP\r\n");

    // 记录日志
    write_log("Sampling stopped");

    // 关闭LED1和LED2
    HAL_GPIO_WritePin(LED1_GPIO_Port, LED1_Pin, GPIO_PIN_RESET);
    HAL_GPIO_WritePin(LED2_GPIO_Port, LED2_Pin, GPIO_PIN_RESET);

    // 更新OLED显示为idle状态
    OLED_Clear();
    OLED_ShowStr(0, 0, "system idle", 8);
}

/**
 * @brief 更新OLED显示
 */
void update_oled_display(void)
{
    char time_str[32];
    char voltage_str[32];
    float voltage;

    // 清屏
    OLED_Clear();

    if(sampling_mode) {
        // 采集状态：显示时间和电压
        RTC_TimeTypeDef sTime;
        HAL_RTC_GetTime(&hrtc, &sTime, RTC_FORMAT_BIN);
        sprintf(time_str, "%02d:%02d:%02d", sTime.Hours, sTime.Minutes, sTime.Seconds);

        // 获取电压值
        voltage = get_adc_voltage();
        sprintf(voltage_str, "%.2f V", voltage);

        OLED_ShowStr(0, 0, time_str, 8);    // 第一行显示时间
        OLED_ShowStr(0, 2, voltage_str, 8); // 第二行显示电压
    } else {
        // 非采集状态：第一行显示"system idle"，第二行为空
        OLED_ShowStr(0, 0, "system idle", 8);
        // 第二行不显示任何内容（已清屏）
    }
}

/**
 * @brief 采样任务处理函数（需要在主循环中调用）
 */
void sampling_task_handler(void)
{
    static uint32_t last_sample_time = 0;
    static uint32_t last_led_time = 0;
    static uint32_t last_oled_time = 0;
    static uint8_t last_sampling_mode = 0;
    uint32_t current_time = HAL_GetTick();

    // 检查采样模式是否改变
    if(last_sampling_mode != sampling_mode) {
        update_oled_display(); // 立即更新OLED显示
        last_sampling_mode = sampling_mode;
        last_oled_time = current_time;
    }

    if(sampling_mode) {
        // 动态周期采样
        uint32_t cycle_ms = get_sample_cycle_from_key();
        if(current_time - last_sample_time >= cycle_ms) {
            char time_str[32];
            float voltage = get_adc_voltage();
            float limit_value = get_current_limit_value();

            // 获取当前完整时间
            get_rtc_time_string(time_str);

            // 检查是否超限
            uint8_t is_overlimit = (voltage > limit_value) ? 1 : 0;

            if(is_overlimit) {
                // 超限：点亮LED2
                HAL_GPIO_WritePin(LED2_GPIO_Port, LED2_Pin, GPIO_PIN_SET);
            } else {
                // 正常：关闭LED2
                HAL_GPIO_WritePin(LED2_GPIO_Port, LED2_Pin, GPIO_PIN_RESET);
            }

            // 根据hide模式选择输出格式
            if(get_hide_mode()) {
                // HEX格式输出
                output_hex_format(time_str, voltage, is_overlimit);
            } else {
                // 正常格式输出
                if(is_overlimit) {
                    my_printf(&huart1, "%s ch0=%.2fV OverLimit(%.2f)!\r\n", time_str, voltage, limit_value);
                } else {
                    my_printf(&huart1, "%s ch0=%.2fV\r\n", time_str, voltage);
                }
            }

            // 根据hide模式选择存储位置
            if(get_hide_mode()) {
                // hide模式：数据存储到hideData文件夹，sample不存储
                save_hidedata_to_file(time_str, voltage, is_overlimit);
            } else {
                // 正常模式：数据存储到sample文件夹
                save_sample_data_to_file(time_str, voltage, is_overlimit);
            }

            // 如果超限，无论哪种模式都要存储到overLimit文件夹
            if(is_overlimit) {
                save_overlimit_data_to_file(time_str, voltage, limit_value);
            }

            last_sample_time = current_time;
        }

        // LED1闪烁（1秒周期）
        if(current_time - last_led_time >= 500) { // 500ms切换一次，形成1秒周期
            HAL_GPIO_TogglePin(LED1_GPIO_Port, LED1_Pin);
            last_led_time = current_time;
        }

        // OLED更新（动态周期，与采样同步）
        if(current_time - last_oled_time >= cycle_ms) {
            update_oled_display();
            last_oled_time = current_time;
        }
    } else {
        // 非采集状态，确保OLED显示"system idle"
        if(current_time - last_oled_time >= 1000) { // 每秒检查一次
            update_oled_display();
            last_oled_time = current_time;
        }
    }
}

/**
 * @brief 创建sample文件夹
 * @return 0=成功，1=失败
 */
uint8_t create_sample_folder(void)
{
    FRESULT res;

    // 首先确保文件系统已挂载
    res = f_mount(&SDFatFS, SDPath, 1);
    if(res != FR_OK) {
        my_printf(&huart1, "SD mount failed: %d (%s)\r\n", res, get_fatfs_error_desc(res));
        return 1;
    }

    // 检查sample文件夹是否存在
    res = f_opendir(&dir, "sample");
    if(res == FR_OK) {
        // 文件夹已存在
        f_closedir(&dir);
//        my_printf(&huart1, "sample folder exists\r\n");
        return 0;
    } else if(res == FR_NO_PATH) {
        // 文件夹不存在，创建它
        res = f_mkdir("sample");
        if(res == FR_OK) {
//					my_printf(&huart1, "sample folder created\r\n");
					return 0;
        } else {
//            my_printf(&huart1, "mkdir failed: %d (%s)\r\n", res, get_fatfs_error_desc(res));
            return 1;
        }
    } else {
        // 其他错误
        my_printf(&huart1, "opendir failed: %d (%s)\r\n", res, get_fatfs_error_desc(res));
        return 1;
    }
}

/**
 * @brief 生成新的文件名
 * @param filename 输出的文件名缓冲区
 */
void generate_new_filename(char* filename)
{
    RTC_TimeTypeDef sTime;
    RTC_DateTypeDef sDate;

    // 获取当前时间和日期
    HAL_RTC_GetTime(&hrtc, &sTime, RTC_FORMAT_BIN);
    HAL_RTC_GetDate(&hrtc, &sDate, RTC_FORMAT_BIN);

    // 格式化文件名：sampleData20250101003010.txt
    sprintf(filename, "sample/sampleData%04d%02d%02d%02d%02d%02d.txt",
            2000 + sDate.Year, sDate.Month, sDate.Date,
            sTime.Hours, sTime.Minutes, sTime.Seconds);
}

/**
 * @brief 保存采样数据到文件
 * @param time_str 时间字符串
 * @param voltage 电压值
 * @param is_overlimit 是否超限
 */
void save_sample_data_to_file(const char* time_str, float voltage, uint8_t is_overlimit)
{
    FRESULT res;
    UINT bw;
    char data_line[128];

    // 确保文件系统已挂载
    res = f_mount(&SDFatFS, SDPath, 0);
    if(res != FR_OK) {
        return; // 挂载失败，静默返回
    }

    // 如果当前文件计数为0或达到10条，需要创建新文件
    if(current_file_count == 0 || current_file_count >= 10) {
        // 生成新文件名
        generate_new_filename(current_filename);
        current_file_count = 0;
//        my_printf(&huart1, "New file: %s\r\n", current_filename);
    }

    // sample文件始终使用正常格式存储（不受hide模式影响）
    if(is_overlimit) {
        float limit_value = get_current_limit_value();
        sprintf(data_line, "%s ch0=%.2fV OverLimit(%.2f)!\r\n", time_str, voltage, limit_value);
    } else {
        sprintf(data_line, "%s ch0=%.2fV\r\n", time_str, voltage);
    }

    // 尝试打开文件（追加模式）
    res = f_open(&file, current_filename, FA_OPEN_APPEND | FA_WRITE);
    if(res != FR_OK) {
        // 文件不存在，创建新文件
        res = f_open(&file, current_filename, FA_CREATE_NEW | FA_WRITE);
        if(res != FR_OK) {
            // 创建文件失败，静默返回
            return;
        }
    }

    // 写入数据
    res = f_write(&file, data_line, strlen(data_line), &bw);
    if(res == FR_OK && bw == strlen(data_line)) {
        current_file_count++;
//        my_printf(&huart1, "Data saved [%d/10]\r\n", current_file_count);
    }

    f_close(&file);
}

/**
 * @brief 创建overLimit文件夹
 * @return 0=成功，1=失败
 */
uint8_t create_overlimit_folder(void)
{
    FRESULT res;

    // 首先确保文件系统已挂载
    res = f_mount(&SDFatFS, SDPath, 1);
    if(res != FR_OK) {
        my_printf(&huart1, "SD mount failed: %d (%s)\r\n", res, get_fatfs_error_desc(res));
        return 1;
    }

    // 检查overLimit文件夹是否存在
    res = f_opendir(&dir, "overLimit");
    if(res == FR_OK) {
        // 文件夹已存在
        f_closedir(&dir);
        return 0;
    } else if(res == FR_NO_PATH) {
        // 文件夹不存在，创建它
        res = f_mkdir("overLimit");
        if(res == FR_OK) {
            return 0;
        } else {
            return 1;
        }
    } else {
        // 其他错误
        return 1;
    }
}

/**
 * @brief 生成新的超限文件名
 * @param filename 输出的文件名缓冲区
 */
void generate_overlimit_filename(char* filename)
{
    RTC_TimeTypeDef sTime;
    RTC_DateTypeDef sDate;

    // 获取当前时间和日期
    HAL_RTC_GetTime(&hrtc, &sTime, RTC_FORMAT_BIN);
    HAL_RTC_GetDate(&hrtc, &sDate, RTC_FORMAT_BIN);

    // 格式化文件名：overLimit20250101003010.txt
    sprintf(filename, "overLimit/overLimit%04d%02d%02d%02d%02d%02d.txt",
            2000 + sDate.Year, sDate.Month, sDate.Date,
            sTime.Hours, sTime.Minutes, sTime.Seconds);
}

/**
 * @brief 保存超限数据到文件
 * @param time_str 时间字符串
 * @param voltage 电压值
 * @param limit_value 阈值
 */
void save_overlimit_data_to_file(const char* time_str, float voltage, float limit_value)
{
    FRESULT res;
    UINT bw;
    char data_line[128];

    // 确保文件系统已挂载
    res = f_mount(&SDFatFS, SDPath, 0);
    if(res != FR_OK) {
        return; // 挂载失败，静默返回
    }

    // 如果当前超限文件计数为0或达到10条，需要创建新文件
    if(overlimit_file_count == 0 || overlimit_file_count >= 10) {
        // 生成新文件名
        generate_overlimit_filename(overlimit_filename);
        overlimit_file_count = 0;
//        my_printf(&huart1, "New overlimit file: %s\r\n", overlimit_filename);
    }

    // 格式化数据行（根据hide模式选择格式）
    if(get_hide_mode()) {
        // HEX格式存储
        char time_hex[9] = {0};
        char voltage_hex[9] = {0};

        uint32_t unix_time = convert_time_to_unix(time_str);
        sprintf(time_hex, "%08X", unix_time);
        convert_voltage_to_hex(voltage, voltage_hex);

        sprintf(data_line, "%s%s*\r\n", time_hex, voltage_hex);
    } else {
        // 正常格式存储
        sprintf(data_line, "%s ch0=%.2fV OverLimit(%.2f)!\r\n", time_str, voltage, limit_value);
    }

    // 尝试打开文件（追加模式）
    res = f_open(&file, overlimit_filename, FA_OPEN_APPEND | FA_WRITE);
    if(res != FR_OK) {
        // 文件不存在，创建新文件
        res = f_open(&file, overlimit_filename, FA_CREATE_NEW | FA_WRITE);
        if(res != FR_OK) {
            // 创建文件失败，静默返回
            return;
        }
    }

    // 写入数据
    res = f_write(&file, data_line, strlen(data_line), &bw);
    if(res == FR_OK && bw == strlen(data_line)) {
        overlimit_file_count++;
//        my_printf(&huart1, "OverLimit saved [%d/10]\r\n", overlimit_file_count);
    }

    f_close(&file);
}

/**
 * @brief 保存上电次数到Flash
 * @param count 上电次数
 */
void save_boot_count_to_flash(uint32_t count)
{
    #define BOOT_COUNT_FLASH_ADDR 0x3000
    #define BOOT_COUNT_MAGIC 0x12345678

    typedef struct {
        uint32_t magic;
        uint32_t count;
        uint32_t checksum;
    } boot_count_param_t;

    boot_count_param_t param;
    param.magic = BOOT_COUNT_MAGIC;
    param.count = count;
    param.checksum = param.magic + param.count;

    // 初始化Flash
    spi_flash_init();

    // 擦除扇区
    spi_flash_sector_erase(BOOT_COUNT_FLASH_ADDR);
    HAL_Delay(100);

    // 写入数据
    spi_flash_buffer_write((uint8_t*)&param, BOOT_COUNT_FLASH_ADDR, sizeof(boot_count_param_t));
    HAL_Delay(10);
}

/**
 * @brief 从Flash读取上电次数
 * @return 上电次数，失败返回0
 */
uint32_t load_boot_count_from_flash(void)
{
    #define BOOT_COUNT_FLASH_ADDR 0x3000
    #define BOOT_COUNT_MAGIC 0x12345678

    typedef struct {
        uint32_t magic;
        uint32_t count;
        uint32_t checksum;
    } boot_count_param_t;

    boot_count_param_t param;

    // 初始化Flash
    spi_flash_init();

    // 读取数据
    spi_flash_buffer_read((uint8_t*)&param, BOOT_COUNT_FLASH_ADDR, sizeof(boot_count_param_t));

    // 验证魔数和校验和
    if(param.magic == BOOT_COUNT_MAGIC && param.checksum == (param.magic + param.count)) {
        return param.count;
    }

    return 0; // 默认从0开始
}

/**
 * @brief 创建log文件夹
 * @return 0=成功，1=失败
 */
uint8_t create_log_folder(void)
{
    FRESULT res;

    // 首先确保文件系统已挂载
    res = f_mount(&SDFatFS, SDPath, 1);
    if(res != FR_OK) {
        return 1;
    }

    // 检查log文件夹是否存在
    res = f_opendir(&dir, "log");
    if(res == FR_OK) {
        // 文件夹已存在
        f_closedir(&dir);
        return 0;
    } else if(res == FR_NO_PATH) {
        // 文件夹不存在，创建它
        res = f_mkdir("log");
        if(res == FR_OK) {
            return 0;
        } else {
            return 1;
        }
    } else {
        // 其他错误
        return 1;
    }
}

/**
 * @brief 生成日志文件名
 * @param filename 输出的文件名缓冲区
 * @param id 上电次数ID
 */
void generate_log_filename(char* filename, uint32_t id)
{
    // 格式化文件名：log0.txt, log1.txt, log2.txt...
    sprintf(filename, "log/log%lu.txt", id);
}

/**
 * @brief 初始化日志系统
 */
void init_log_system(void)
{
    FRESULT res;
    UINT bw;
    char init_message[128];
    char time_str[32];

    // 从Flash读取上电次数
    boot_count = load_boot_count_from_flash();

    // 上电次数+1
    boot_count++;

    // 保存新的上电次数到Flash
    save_boot_count_to_flash(boot_count);

    // 创建log文件夹
    create_log_folder();

    // 生成日志文件名
    generate_log_filename(log_filename, boot_count - 1); // 文件名从0开始

    // 确保文件系统已挂载
    res = f_mount(&SDFatFS, SDPath, 0);
    if(res != FR_OK) {
        return; // 挂载失败，静默返回
    }

    // 创建新的日志文件
    res = f_open(&file, log_filename, FA_CREATE_NEW | FA_WRITE);
    if(res != FR_OK) {
        return; // 创建文件失败，静默返回
    }

    // 获取当前时间
    get_rtc_time_string(time_str);

    // 写入初始化信息
    sprintf(init_message, "=== System Boot %lu ===\r\n", boot_count);
    f_write(&file, init_message, strlen(init_message), &bw);

    sprintf(init_message, "Boot Time: %s\r\n", time_str);
    f_write(&file, init_message, strlen(init_message), &bw);

    sprintf(init_message, "Log File: %s\r\n", log_filename);
    f_write(&file, init_message, strlen(init_message), &bw);

    sprintf(init_message, "=========================\r\n");
    f_write(&file, init_message, strlen(init_message), &bw);

    f_close(&file);

//    my_printf(&huart1, "Log system initialized: %s\r\n", log_filename);
}

/**
 * @brief 写入日志
 * @param log_message 日志消息
 */
void write_log(const char* log_message)
{
    FRESULT res;
    UINT bw;
    char time_str[32];
    char log_line[256];

    // 确保文件系统已挂载
    res = f_mount(&SDFatFS, SDPath, 0);
    if(res != FR_OK) {
        return; // 挂载失败，静默返回
    }

    // 获取当前时间
    get_rtc_time_string(time_str);

    // 格式化日志行
    sprintf(log_line, "[%s] %s\r\n", time_str, log_message);

    // 打开日志文件（追加模式）
    res = f_open(&file, log_filename, FA_OPEN_APPEND | FA_WRITE);
    if(res != FR_OK) {
        return; // 打开文件失败，静默返回
    }

    // 写入日志
    res = f_write(&file, log_line, strlen(log_line), &bw);

    f_close(&file);
}

/**
 * @brief 设置加密存储模式
 * @param enable 1=启用加密存储，0=禁用加密存储
 */
void set_encrypt_storage_mode(uint8_t enable)
{
    encrypt_storage_mode = enable;
    if(enable) {
//        my_printf(&huart1, "Encrypt storage mode enabled\r\n");
        write_log("Encrypt storage mode enabled");
    } else {
//        my_printf(&huart1, "Encrypt storage mode disabled\r\n");
        write_log("Encrypt storage mode disabled");
    }
}

/**
 * @brief 获取加密存储模式状态
 * @return 1=启用，0=禁用
 */
uint8_t get_encrypt_storage_mode(void)
{
    return encrypt_storage_mode;
}

/**
 * @brief 创建hideData文件夹
 * @return 0=成功，1=失败
 */
uint8_t create_hidedata_folder(void)
{
    FRESULT res;

    // 首先确保文件系统已挂载
    res = f_mount(&SDFatFS, SDPath, 1);
    if(res != FR_OK) {
        return 1;
    }

    // 检查hideData文件夹是否存在
    res = f_opendir(&dir, "hideData");
    if(res == FR_OK) {
        // 文件夹已存在
        f_closedir(&dir);
        return 0;
    } else if(res == FR_NO_PATH) {
        // 文件夹不存在，创建它
        res = f_mkdir("hideData");
        if(res == FR_OK) {
            return 0;
        } else {
            return 1;
        }
    } else {
        // 其他错误
        return 1;
    }
}

/**
 * @brief 生成新的加密数据文件名
 * @param filename 输出的文件名缓冲区
 */
void generate_hidedata_filename(char* filename)
{
    RTC_TimeTypeDef sTime;
    RTC_DateTypeDef sDate;

    // 获取当前时间和日期
    HAL_RTC_GetTime(&hrtc, &sTime, RTC_FORMAT_BIN);
    HAL_RTC_GetDate(&hrtc, &sDate, RTC_FORMAT_BIN);

    // 格式化文件名：hideData20250101003010.txt
    sprintf(filename, "hideData/hideData%04d%02d%02d%02d%02d%02d.txt",
            2000 + sDate.Year, sDate.Month, sDate.Date,
            sTime.Hours, sTime.Minutes, sTime.Seconds);
}

/**
 * @brief 保存加密数据到文件
 * @param time_str 时间字符串
 * @param voltage 电压值
 * @param is_overlimit 是否超限
 */
void save_hidedata_to_file(const char* time_str, float voltage, uint8_t is_overlimit)
{
    FRESULT res;
    UINT bw;
    char data_line[256];

    // 确保文件系统已挂载
    res = f_mount(&SDFatFS, SDPath, 0);
    if(res != FR_OK) {
        return; // 挂载失败，静默返回
    }

    // 如果当前加密文件计数为0或达到10条，需要创建新文件
    if(hidedata_file_count == 0 || hidedata_file_count >= 10) {
        // 生成新文件名
        generate_hidedata_filename(hidedata_filename);
        hidedata_file_count = 0;
//        my_printf(&huart1, "New hideData file: %s\r\n", hidedata_filename);
    }

    // 格式化数据行（原始数据 + hide行）
    char time_hex[9] = {0};
    char voltage_hex[9] = {0};

    uint32_t unix_time = convert_time_to_unix(time_str);
    sprintf(time_hex, "%08X", unix_time);
    convert_voltage_to_hex(voltage, voltage_hex);

    if(is_overlimit) {
        // 超限数据格式：原始数据行 + hide行（带*）
        sprintf(data_line, "%s %.1fV OverLimit!\r\nhide: %s%s*\r\n",
                time_str, voltage, time_hex, voltage_hex);
    } else {
        // 正常数据格式：原始数据行 + hide行
        sprintf(data_line, "%s %.1fV\r\nhide: %s%s\r\n",
                time_str, voltage, time_hex, voltage_hex);
    }

    // 尝试打开文件（追加模式）
    res = f_open(&file, hidedata_filename, FA_OPEN_APPEND | FA_WRITE);
    if(res != FR_OK) {
        // 文件不存在，创建新文件
        res = f_open(&file, hidedata_filename, FA_CREATE_NEW | FA_WRITE);
        if(res != FR_OK) {
            // 创建文件失败，静默返回
            return;
        }
    }

    // 写入数据
    res = f_write(&file, data_line, strlen(data_line), &bw);
    if(res == FR_OK && bw == strlen(data_line)) {
        hidedata_file_count++;
//        my_printf(&huart1, "HideData saved [%d/10]\r\n", hidedata_file_count);
    }

    f_close(&file);
}

/**
 * @brief 重置上电次数
 */
void reset_boot_count(void)
{
    // 将上电次数重置为0并保存到Flash
    save_boot_count_to_flash(0);
    boot_count = 0;

    my_printf(&huart1, "Boot count reset to 0\r\n");
    write_log("Boot count reset to 0");
}

/**
 * @brief 获取当前上电次数
 * @return 当前上电次数
 */
uint32_t get_current_boot_count(void)
{
    return boot_count;
}

/**
 * @brief 从Flash读取设备ID
 * @param device_id 设备ID字符串缓冲区
 * @return 1成功，0失败
 */
uint8_t read_device_id_from_flash(char *device_id)
{
    uint32_t *flash_addr = (uint32_t *)DEVICE_ID_FLASH_ADDR;

    // 检查Flash中是否有有效的设备ID（前4字节不为0xFFFFFFFF）
    if(*flash_addr == 0xFFFFFFFF) {
        return 0; // Flash中没有设备ID
    }

    // 从Flash读取设备ID字符串
    memcpy(device_id, (char *)DEVICE_ID_FLASH_ADDR, DEVICE_ID_LENGTH);
    device_id[DEVICE_ID_LENGTH - 1] = '\0'; // 确保字符串结束

    // 检查读取的数据是否为有效的ASCII字符串
    for(int i = 0; i < DEVICE_ID_LENGTH - 1; i++) {
        if(device_id[i] == '\0') break; // 字符串结束
        if(device_id[i] < 0x20 || device_id[i] > 0x7E) {
            // 包含非可打印ASCII字符，认为是无效数据
            return 0;
        }
    }

    return 1; // 读取成功
}

/**
 * @brief 生成默认设备ID并保存到Flash
 * @param device_id 设备ID字符串缓冲区
 */
void generate_default_device_id(char *device_id)
{
    // 生成默认设备ID：完整格式
    sprintf(device_id, "2025-CIMC-2025216673");

    // 这里可以根据需要生成更复杂的设备ID
    // 例如基于芯片唯一ID、MAC地址等
}

/**
 * @brief 保存设备ID到Flash
 * @param device_id 设备ID字符串
 * @return 1成功，0失败
 */
uint8_t save_device_id_to_flash(const char *device_id)
{
    HAL_StatusTypeDef status;
    uint32_t sector_error = 0;
    FLASH_EraseInitTypeDef erase_init;

    // 解锁Flash
    status = HAL_FLASH_Unlock();
    if(status != HAL_OK) {
        return 0; // 解锁失败
    }

    // 配置擦除参数（擦除扇区4，地址0x08010000）
    erase_init.TypeErase = FLASH_TYPEERASE_SECTORS;
    erase_init.VoltageRange = FLASH_VOLTAGE_RANGE_3; // 2.7V-3.6V
    erase_init.Sector = FLASH_SECTOR_4; // 扇区4（64KB位置）
    erase_init.NbSectors = 1; // 擦除1个扇区

    // 擦除Flash扇区
    status = HAL_FLASHEx_Erase(&erase_init, &sector_error);
    if(status != HAL_OK) {
        HAL_FLASH_Lock(); // 重新锁定Flash
        return 0; // 擦除失败
    }

    // 写入设备ID数据（按字节写入）
    uint32_t write_address = DEVICE_ID_FLASH_ADDR;
    uint32_t data_length = strlen(device_id);

    // 确保数据长度不超过限制
    if(data_length > DEVICE_ID_LENGTH - 1) {
        data_length = DEVICE_ID_LENGTH - 1;
    }

    // 按字节写入数据
    for(uint32_t i = 0; i < data_length; i++) {
        status = HAL_FLASH_Program(FLASH_TYPEPROGRAM_BYTE,
                                   write_address + i,
                                   (uint64_t)device_id[i]);
        if(status != HAL_OK) {
            HAL_FLASH_Lock(); // 重新锁定Flash
            return 0; // 写入失败
        }
    }

    // 写入字符串结束符
    status = HAL_FLASH_Program(FLASH_TYPEPROGRAM_BYTE,
                               write_address + data_length,
                               (uint64_t)'\0');
    if(status != HAL_OK) {
        HAL_FLASH_Lock(); // 重新锁定Flash
        return 0; // 写入失败
    }

    // 重新锁定Flash
    HAL_FLASH_Lock();

    // 验证写入结果
    char verify_buffer[DEVICE_ID_LENGTH];
    memcpy(verify_buffer, (char*)DEVICE_ID_FLASH_ADDR, DEVICE_ID_LENGTH);
    verify_buffer[DEVICE_ID_LENGTH - 1] = '\0';

    if(strcmp(verify_buffer, device_id) == 0) {
        return 1; // 写入成功
    } else {
        return 0; // 验证失败
    }
}

/**
 * @brief 系统初始化信息打印
 */
void system_init_info(void)
{
    // 打印系统初始化开始
    my_printf(&huart1, "====system init====\r\n");

    // 直接显示固定的设备ID，避免Flash读取问题
    my_printf(&huart1, "	:2025-CIMC-2025216673\r\n");

    // 打印系统就绪 
	  my_printf(&huart1, "====system ready====\r\n");

}
