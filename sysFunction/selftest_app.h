#ifndef __SELFTEST_APP_H
#define __SELFTEST_APP_H
#include "mydefine.h"

void system_selftest(void); //系统自检主函数
uint8_t flash_selftest(uint32_t *flash_id); //Flash自检，返回1成功，0失败
uint8_t spi_communication_test(void); //SPI通信测试，返回1成功，0失败
uint8_t sd_selftest(uint32_t *sd_size_kb); //SD卡自检，返回1成功，0失败
void get_rtc_time_string(char *time_str); //获取真实RTC时间字符串
void rtc_backup_init(void); //RTC备份域初始化函数
void rtc_time_input_handler(char *time_input); //RTC时间输入处理函数
void rtc_show_current_time(void); //显示当前RTC时间函数
void read_config_file(void); //读取配置文件函数
void create_default_config(void); //创建默认配置文件函数
uint8_t read_ratio_from_config(float *ratio_value); //从配置文件读取变比值
uint8_t update_ratio_in_config(float new_ratio); //更新配置文件中的变比值
void ratio_config_start(void); //开始变比配置函数
void ratio_input_handler(char *input); //变比输入处理函数
uint8_t read_limit_from_config(float *limit_value); //从配置文件读取阈值
uint8_t update_limit_in_config(float new_limit); //更新配置文件中的阈值
void limit_config_start(void); //开始阈值配置函数
void limit_input_handler(char *input); //阈值输入处理函数
uint32_t calculate_checksum(uint8_t *data, uint32_t size); //计算校验和函数
void config_save_to_flash(void); //保存参数到Flash函数
void config_read_from_flash(void); //从Flash读取参数函数
float get_adc_voltage(void); //获取ADC电压值函数
float get_current_limit_value(void); //获取当前limit阈值函数
void start_periodic_sampling(void); //启动周期采样函数
void stop_periodic_sampling(void); //停止周期采样函数
void update_oled_display(void); //更新OLED显示
void update_oled_display_with_voltage(float voltage); //更新OLED显示（传入电压值）
void update_oled_display_idle_with_time(void); //更新OLED显示（空闲状态，第一行显示时间）函数
void sampling_task_handler(void); //采样任务处理函数
uint32_t convert_time_to_unix(const char* time_str); //时间字符串转Unix时间戳
void convert_voltage_to_hex(float voltage, char* hex_str); //电压值转HEX格式
void output_hex_format(const char* time_str, float voltage, uint8_t is_overlimit); //输出HEX格式数据
const char* get_fatfs_error_desc(FRESULT res); //获取FatFS错误描述
uint8_t create_sample_folder(void); //创建sample文件夹
void generate_new_filename(char* filename); //生成新的文件名
void save_sample_data_to_file(const char* time_str, float voltage, uint8_t is_overlimit); //保存采样数据到文件
uint8_t create_overlimit_folder(void); //创建overLimit文件夹
void generate_overlimit_filename(char* filename); //生成新的超限文件名
void save_overlimit_data_to_file(const char* time_str, float voltage, float limit_value); //保存超限数据到文件
void save_boot_count_to_flash(uint32_t count); //保存上电次数到Flash
uint32_t load_boot_count_from_flash(void); //从Flash读取上电次数
uint8_t create_log_folder(void); //创建log文件夹
void generate_log_filename(char* filename, uint32_t id); //生成日志文件名
void init_log_system(void); //初始化日志系统
void write_log(const char* log_message); //写入日志
void reset_boot_count(void); //重置上电次数
uint32_t get_current_boot_count(void); //获取当前上电次数
void system_init_info(void); //系统初始化信息打印
void check_rtc_status(void); //检查RTC状态并显示信息
void set_encrypt_storage_mode(uint8_t enable); //设置加密存储模式
uint8_t get_encrypt_storage_mode(void); //获取加密存储模式状态
uint8_t create_hidedata_folder(void); //创建hideData文件夹
void generate_hidedata_filename(char* filename); //生成新的加密数据文件名
void save_hidedata_to_file(const char* time_str, float voltage, uint8_t is_overlimit); //保存加密数据到文件

#endif
