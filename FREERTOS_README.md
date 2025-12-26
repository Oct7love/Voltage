# FreeRTOS移植说明 - 工业电压系统

## 概述
本项目已成功从轮询式调度迁移至**FreeRTOS实时操作系统**，使用STM32CubeMX标准配置和CMSIS-RTOS包装层。

---

## 编译器适配

### ARM Compiler 6 (ARMCLANG) 支持
- **问题**: 原RVDS/ARM_CM4F portable层不兼容ARM Compiler 6
- **解决方案**: 使用GCC/ARM_CM4F portable层（与ARMCLANG语法兼容）
- **修改内容**:
  - 创建 `Middlewares/Third_Party/FreeRTOS/Source/portable/GCC/ARM_CM4F/`
  - 修改项目包含路径: `RVDS` → `GCC`
  - 适配关键宏: `__forceinline` → `inline __attribute__((always_inline))`

---

## 系统架构

### 任务列表

| 任务名称 | 优先级 | 栈大小(字) | 周期 | 功能描述 |
|---------|--------|-----------|------|---------|
| LED_Task | High | 128 | 1ms | LED状态扫描显示 |
| Button_Task | High | 256 | 1ms | 按键事件检测与处理 |
| UART_Task | Normal | 512 | 10ms | 串口命令解析处理 |
| ADC_Task | Normal | 256 | 10ms | ADC数据采集处理 |
| Sampling_Task | BelowNormal | 1024 | 100ms | 周期采样与数据存储 |
| OLED_Task | BelowNormal | 256 | 500ms | OLED显示更新(预留) |

### 调度方式
- **抢占式调度**: 高优先级任务可抢占低优先级
- **时间片轮转**: 同优先级任务轮流执行
- **时钟节拍**: 1000Hz (1ms)

---

## 关键修改

### 1. FreeRTOS配置方式
- **配置工具**: STM32CubeMX自动生成
- **包装层**: CMSIS-RTOS v1.02
- **初始化**: `MX_FREERTOS_Init()` + `osKernelStart()`
- **时基**: SysTick (FreeRTOS标准配置)

### 2. 文件结构
```
Core/Src/
├── freertos.c          # FreeRTOS任务实现
└── main.c              # 主函数(调用MX_FREERTOS_Init)

Core/Inc/
└── FreeRTOSConfig.h    # FreeRTOS配置文件

Middlewares/Third_Party/FreeRTOS/Source/
├── tasks.c             # 任务调度核心
├── queue.c             # 队列管理
├── timers.c            # 软件定时器
└── portable/GCC/ARM_CM4F/  # ARM Compiler 6兼容层
    ├── port.c
    └── portmacro.h
```

### 3. 原调度器保留
- **scheduler.c/h**: 保留原轮询调度代码（已停用）
- **迁移方式**: 周期任务 → FreeRTOS任务 + osDelay()

---

## 编译配置

### Keil MDK-ARM 项目设置

**Include路径**（已修改）:
```
../Middlewares/Third_Party/FreeRTOS/Source/include
../Middlewares/Third_Party/FreeRTOS/Source/CMSIS_RTOS
../Middlewares/Third_Party/FreeRTOS/Source/portable/GCC/ARM_CM4F  # ✅ 使用GCC而非RVDS
```

**编译器**: ARM Compiler 6.22 (ARMCLANG)

**堆大小**: 15KB (`configTOTAL_HEAP_SIZE` in FreeRTOSConfig.h)

---

## 使用方法

### 启动流程
1. `main()` → 外设初始化
2. `MX_FREERTOS_Init()` → 创建所有任务
3. `osKernelStart()` → 启动调度器（不再返回）

### 添加新任务

在 `Core/Src/freertos.c` 的 USER CODE 区域：

```c
/* USER CODE BEGIN Variables */
osThreadId myTaskHandle;  // 声明任务句柄
/* USER CODE END Variables */

/* 在 MX_FREERTOS_Init() 中创建任务 */
/* USER CODE BEGIN RTOS_THREADS */
osThreadDef(myTask, MyTaskFunc, osPriorityNormal, 0, 128);
myTaskHandle = osThreadCreate(osThread(myTask), NULL);
/* USER CODE END RTOS_THREADS */

/* 实现任务函数 */
/* USER CODE BEGIN Application */
void MyTaskFunc(void const * argument)
{
  for(;;)
  {
    // 任务代码
    osDelay(10); // 10ms延时
  }
}
/* USER CODE END Application */
```

---

## 故障排查

### 编译错误
1. **`__forceinline` 未定义** → 检查是否使用了GCC portable层
2. **`htim2` 未定义** → main.c中已删除TIM2相关代码
3. **portmacro.h路径错误** → 确认项目Include路径使用GCC而非RVDS

### 运行时问题
1. **栈溢出**: 增加任务栈大小（`osThreadDef`的倒数第2个参数）
2. **堆不足**: 增加`configTOTAL_HEAP_SIZE`
3. **任务饿死**: 检查优先级配置和阻塞调用

---

## 迁移对比

| 项目 | 原系统（轮询调度） | FreeRTOS系统 |
|------|------------------|--------------|
| 调度方式 | 时间片轮询 | 抢占式多任务 |
| CPU利用率 | 100%(忙等) | 动态(空闲任务可休眠) |
| 响应时间 | 取决于循环周期 | 优先级决定(μs级) |
| 任务隔离 | 无 | 独立栈空间 |
| 同步机制 | 标志位 | 信号量/互斥锁/队列 |

---

## 参考资源
- [FreeRTOS官方文档](https://www.freertos.org/Documentation/RTOS_book.html)
- [CMSIS-RTOS API参考](https://www.keil.com/pack/doc/CMSIS/RTOS/html/index.html)
- [STM32CubeMX用户手册](https://www.st.com/resource/en/user_manual/um1718-stm32cubemx-for-stm32-configuration-and-initialization-c-code-generation-stmicroelectronics.pdf)

---

**移植日期**: 2025年12月26日  
**FreeRTOS版本**: V10.3.1  
**编译器**: ARM Compiler 6.22 (ARMCLANG)
