#include "main.h"
#include "scheduler.h"
#include "stdio.h"
#include "string.h"
#include "stdarg.h"
#include "stdint.h"
#include "stdlib.h"
#include "spi.h"
#include "usart.h"
#include "adc.h"
#include "oled.h"
#include "i2c.h"
#include "gd25qxx.h"
#include "sdio.h"
#include "rtc.h"
#include "ff.h"
#include "fatfs.h"

#include "sd_app.h"
#include "led_app.h"
#include "key_app.h"
#include "ebtn_app.h"
#include "uart_app.h"
#include "adc_app.h"
#include "dac_app.h"
#include "oled_app.h"
#include "flash_app.h"
#include "selftest_app.h"

extern uint8_t ucLed[6];
extern uint8_t uart_send_flag;
extern uint8_t wave_analysis_flag;
extern DMA_HandleTypeDef hdma_usart1_rx;//�ⲿ����
extern uint8_t uart_rx_dma_buffer[128];
extern uint8_t uart_dma_buffer[128];

extern ADC_HandleTypeDef hadc1;
extern TIM_HandleTypeDef htim3;
extern TIM_HandleTypeDef htim6;
extern DAC_HandleTypeDef hdac;
extern RTC_HandleTypeDef hrtc;
extern SPI_HandleTypeDef hspi2;


