#include "sd_app.h"
#include "string.h"
#include "sdio.h"
#include "ff.h"
#include "fatfs.h"
#include "usart.h"
#include "uart_app.h"

void test_sd_fatfs(void)
{
    FRESULT res;           // FatFs 文件系统
    DIR dir;               // 目录指针
    FILINFO fno;           // 文件信息结构体
    uint32_t byteswritten; // 写入字节数
    uint32_t bytesread;    // 读取字节数
    char ReadBuffer[256];  // 读取缓冲区
    char WriteBuffer[] = "这是一个测试用的文件 - GD32 SD FATFS 文件系统的示例，可以用来测试数据读写功能。"; // 写入数据
    UINT bw, br;           // 写入和读取字节数量
    const char *TestFileName = "/SD_TEST.TXT"; // 测试文件名

    my_printf(&huart1, "\r\n--- SD FATFS 文件系统初始化 ---\r\n");

    // 挂载文件系统
    if (f_mount(&SDFatFS, SDPath, 1) != FR_OK)
    {
        my_printf(&huart1, "SD 卡初始化失败，请检查SD卡是否正确插入\r\n");
        return;
    }
    my_printf(&huart1, "SD 卡初始化成功\r\n");
    
    // 创建目录
    res = f_mkdir("测试目录");
    if (res == FR_OK)
    {
        my_printf(&huart1, "创建目录成功\r\n");
    }
    else if (res == FR_EXIST)
    {
        my_printf(&huart1, "目录已经存在\r\n");
    }
    else
    {
        my_printf(&huart1, "创建目录失败，错误码: %d\r\n", res);
    }

    // 写入文件
    my_printf(&huart1, "准备写入文件...\r\n");
    
    
    // 检查 SD 卡状态
    if(HAL_SD_GetCardState(&hsd) != HAL_SD_CARD_TRANSFER)
    {
        my_printf(&huart1, "SD 卡状态不正确，无法进行读写操作\r\n");
        return;
    }
    
    res = f_open(&SDFile, TestFileName, FA_CREATE_ALWAYS | FA_WRITE);
    if (res == FR_OK)
    {
        // 写入数据
        res = f_write(&SDFile, WriteBuffer, strlen(WriteBuffer), &bw);
        if (res == FR_OK && bw == strlen(WriteBuffer))
        {
            my_printf(&huart1, "写入文件成功: %u 字节\r\n", bw);
        }
        else
        {
            my_printf(&huart1, "写入文件失败，错误码: %d\r\n", res);
        }

        // 关闭文件
        f_close(&SDFile);
    }
    else
    {
        my_printf(&huart1, "打开文件失败，错误码: %d\r\n", res);
    }

    // 读取文件
    my_printf(&huart1, "准备读取文件...\r\n");
    memset(ReadBuffer, 0, sizeof(ReadBuffer));
    res = f_open(&SDFile, TestFileName, FA_READ);
    if (res == FR_OK)
    {
        // 读取数据
        res = f_read(&SDFile, ReadBuffer, sizeof(ReadBuffer) - 1, &br);
        if (res == FR_OK)
        {
            ReadBuffer[br] = '\0'; // 确保字符串终止
            my_printf(&huart1, "读取文件成功: %u 字节\r\n", br);
            my_printf(&huart1, "文件内容: %s\r\n", ReadBuffer);

            // 验证数据是否一致
            if (strcmp(ReadBuffer, WriteBuffer) == 0)
            {
                my_printf(&huart1, "数据验证成功: 写入和读取数据一致\r\n");
            }
            else
            {
                my_printf(&huart1, "数据验证失败: 写入和读取数据不一致\r\n");
            }
        }
        else
        {
            my_printf(&huart1, "读取文件失败，错误码: %d\r\n", res);
        }

        // 关闭文件
        f_close(&SDFile);
    }
    else
    {
        my_printf(&huart1, "打开文件失败，错误码: %d\r\n", res);
    }

    // 列出目录中的文件
    my_printf(&huart1, "\r\n目录文件列表:\r\n");
    res = f_opendir(&dir, "/");
    if (res == FR_OK)
    {
        for (;;)
        {
            // 获取目录项
            res = f_readdir(&dir, &fno);
            if (res != FR_OK || fno.fname[0] == 0)
                break;

            // 显示文件/目录信息
            if (fno.fattrib & AM_DIR)
            {
                my_printf(&huart1, "[DIR] %s\r\n", fno.fname);
            }
            else
            {
                my_printf(&huart1, "[FILE] %s (%lu 字节)\r\n", fno.fname, (unsigned long)fno.fsize);
            }
        }
        f_closedir(&dir);
    }
    else
    {
        my_printf(&huart1, "打开目录失败，错误码: %d\r\n", res);
    }

    // 卸载文件系统
    f_mount(NULL, SDPath, 0);
    my_printf(&huart1, "--- SD FATFS 文件系统已卸载 ---\r\n");
}

