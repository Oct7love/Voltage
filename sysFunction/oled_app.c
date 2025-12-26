#include "oled_app.h"
#include "stdarg.h"
#include "stdio.h"
#include "i2c.h"
#include "string.h"
/**
 * @brief 将 WouoUI 缓冲区的数据发送到 OLED 显示
 * @param buff WouoUI 提供的缓冲区指针，大小为 [高度/8][宽度] 或 [4][128] for 128x32
 */
void OLED_SendBuff(uint8_t buff[4][128])
{  
    // 遍历每一页 (0-3)  初始方法，可能比较卡
    for(uint8_t page = 0; page < 4; page++)  
    {  
        // 设置 OLED 的页地址
        OLED_Write_cmd(0xb0 + page); // 0xB0 - 0xB3
        
        // 设置 OLED 的列地址 (从第 0 列开始)
        OLED_Write_cmd(0x00); // 低半字节列地址
        OLED_Write_cmd(0x10); // 高半字节列地址 (0x10 | 0 = 0)

        // 循环写入该页的 128 列数据
        for (uint8_t column = 0; column < 128; column++)  
        {
            // 从 WouoUI 缓冲区取数据，并通过基础驱动的数据写入函数发送
            OLED_Write_data(buff[page][column]); 
        }
    }


}

//假设 OLED 宽度为 128 像素，使用 6x8 字体
// 每行 8 像素高，最多 64/8 = 8 行 (y=0~7) 或 32/8 = 4 行 (y=0~3)
// 每列 6 像素宽，最多 128/6 = 21 个字符 (x=0~20? 驱动库可能基于像素位置)
// **注意:** Oled_Printf 的 x, y 参数单位需要参考 OLED_ShowStr 实现，可能是字符位置或像素位置
// 文档中的注释 (0-127, 0-3) 暗示可能是 128x32 屏幕的像素 x 坐标和字符行 y 坐标

/**
 * @brief	使用类似printf的方式显示字符串，显示6x8大小的ASCII字符
 * @param x  起始 X 坐标 (像素) 或 字符列位置 (需要看 OLED_ShowStr)
 * @param y  起始 Y 坐标 (像素) 或 字符行位置 (需要看 OLED_ShowStr, 0-3 或 0-7)
 * @param format, ... 格式化字符串及参数
 * 例如：Oled_Printf(0, 0, "Data = %d", dat);
**/
int Oled_Printf(uint8_t x, uint8_t y, const char *format, ...)
{
	char buffer[128]; // 缓冲区大小根据需要调整
	va_list arg;
	int len;

	va_start(arg, format);
	len = vsnprintf(buffer, sizeof(buffer), format, arg);
	va_end(arg);

	// 假设 OLED_ShowStr 使用像素坐标 x 和字符行 y
	OLED_ShowStr(x, y, (uint8_t*)buffer, 8); // 将 buffer 转为 uint8_t*
	return len;
}

/* Oled 显示任务 */
void oled_task(void)
{
  // 清屏通常是需要的，否则旧内容会保留
//  OLED_Cls();
//  Oled_Printf(0, 0, "Hello World!");
//  Oled_Printf(0, 2, "Welcome to MCU!");
  // 刷新显示到屏幕 (如果驱动库需要)
//   OLED_Refresh_Gram(); // 取决于驱动库是否有显存刷新机制
    

}