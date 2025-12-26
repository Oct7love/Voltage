#ifndef __UART_APP_H
#define __UART_APP_H
#include "mydefine.h"

/*************���ڳ�ʱ����******************************/
//void uart_task(void);
int my_printf(UART_HandleTypeDef *huart, const char *format, ...); //自定义printf函数声明
uint8_t get_hide_mode(void); //获取当前数据格式模式
/*************���ڳ��н���******************************/

void uart_proc(void);



#endif
