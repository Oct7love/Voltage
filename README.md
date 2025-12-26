# 工业电压采集系统 - FreeRTOS实时操作系统移植

## 📖 项目简介

基于 **STM32F429** 的工业电压采集与监测系统，成功从轮询式调度迁移至 **FreeRTOS实时操作系统**。该项目实现了高精度电压采集、实时数据处理、SD卡存储和OLED显示等功能。

### 🎯 核心特性

- ✅ **抢占式多任务调度** - 6个实时任务，优先级可配置
- ✅ **高精度ADC采集** - DMA传输，1000点缓冲
- ✅ **实时数据处理** - 均值、RMS、峰峰值计算
- ✅ **多种存储方式** - SD卡(FatFS) + SPI Flash
- ✅ **串口命令控制** - 完整的命令解析系统
- ✅ **OLED实时显示** - I2C接口显示屏
- ✅ **DAC波形发生** - 支持正弦波/方波/三角波输出

---

## 🛠️ 硬件平台

| 组件 | 型号/规格 |
|------|----------|
| **主控芯片** | STM32F429IGT6 (ARM Cortex-M4F, 216MHz) |
| **ADC** | 12位ADC1 + DMA (定时器触发) |
| **DAC** | 12位DAC1 + DMA (波形发生器) |
| **存储** | SD卡 (SDIO) + SPI Flash (GD25QXX) |
| **显示** | OLED (I2C接口) |
| **通信** | USART1 (DMA收发) |
| **按键** | 5个独立按键 |
| **实时时钟** | RTC |

---

## 📊 FreeRTOS任务架构

### 任务列表

| 任务名称 | 优先级 | 栈大小 | 周期 | 功能描述 |
|---------|--------|--------|------|---------|
| **LED_Task** | High | 128字 | 1ms | LED状态指示 |
| **Button_Task** | High | 256字 | 1ms | 按键扫描处理 |
| **UART_Task** | Normal | 512字 | 10ms | 串口命令解析 |
| **ADC_Task** | Normal | 256字 | 10ms | ADC数据采集处理 |
| **Sampling_Task** | BelowNormal | 1024字 | 100ms | 周期采样与存储 |
| **OLED_Task** | BelowNormal | 256字 | 500ms | OLED显示更新 |

### 系统参数

```c
CPU频率:        216 MHz
系统节拍:       1000 Hz (1ms)
最大优先级:     7
堆内存:         15 KB
调度方式:       抢占式 + 时间片轮转
```

---

## 🚀 编译器适配

### ARM Compiler 6 支持 ⭐

本项目解决了FreeRTOS在ARM Compiler 6 (ARMCLANG)下的兼容性问题：

- **问题**: 默认的 `portable/RVDS/ARM_CM4F` 不支持ARM Compiler 6
- **解决**: 使用 `portable/GCC/ARM_CM4F`（兼容ARMCLANG语法）
- **关键适配**: 
  - `__forceinline` → `inline __attribute__((always_inline))`
  - 标准内联汇编语法

---

## 📁 项目结构

```
├── Core/
│   ├── Inc/
│   │   └── FreeRTOSConfig.h      # FreeRTOS配置文件
│   └── Src/
│       ├── main.c                # 主程序
│       └── freertos.c            # FreeRTOS任务实现
│
├── sysFunction/                  # 应用层功能模块
│   ├── adc_app.c/h               # ADC采集模块
│   ├── dac_app.c/h               # DAC输出模块
│   ├── uart_app.c/h              # UART通信模块
│   ├── led_app.c/h               # LED控制模块
│   ├── ebtn_app.c/h              # 按键处理模块
│   ├── sd_app.c/h                # SD卡存储模块
│   ├── flash_app.c/h             # Flash存储模块
│   ├── selftest_app.c/h          # 采样任务模块
│   └── scheduler.c/h             # 原调度器(已停用)
│
├── Middlewares/
│   └── Third_Party/FreeRTOS/     # FreeRTOS源码
│       └── Source/
│           ├── portable/GCC/ARM_CM4F/  # ARM Compiler 6适配层
│           └── ...
│
├── Component/                    # 硬件驱动组件
│   ├── oled/                     # OLED驱动
│   ├── GD25QXX/                  # Flash驱动
│   └── ebtn/                     # 按键驱动
│
├── FREERTOS_README.md            # FreeRTOS移植详细说明
└── README.md                     # 本文件
```

---

## 🔧 功能说明

### 1. ADC高精度采集

- **采样方式**: 定时器(TIM3)触发 + DMA传输
- **缓冲区**: 1000点循环缓冲
- **分辨率**: 12位 (0-4095)
- **采样率**: 可配置

### 2. 数据处理算法

```c
✓ 均值计算 (Mean)
✓ 有效值计算 (RMS)
✓ 峰峰值检测 (Peak-to-Peak)
✓ 频率分析 (FFT)
✓ 标定系数应用
```

### 3. 串口命令系统

| 命令 | 功能 | 示例 |
|------|------|------|
| `ADC_START` | 启动ADC采集 | `ADC_START` |
| `ADC_STOP` | 停止ADC采集 | `ADC_STOP` |
| `READ_DATA` | 读取采样数据 | `READ_DATA` |
| `SET_RATIO` | 设置标定系数 | `SET_RATIO 2.5` |
| `SAVE_SD` | 保存到SD卡 | `SAVE_SD` |
| `DAC_SINE` | 输出正弦波 | `DAC_SINE 1000` |

### 4. 存储系统

**SD卡存储**:
- 文件系统: FatFS
- 数据格式: CSV/二进制
- 自动创建文件夹和日期命名

**SPI Flash存储**:
- 芯片: GD25QXX系列
- 用途: 配置参数、校准数据

---

## 🎓 技术亮点

### 1. FreeRTOS移植优化

- ✅ 完美适配ARM Compiler 6.22
- ✅ 合理的优先级分配策略
- ✅ 高效的任务间通信（未来可扩展信号量/队列）
- ✅ 低功耗支持（Tickless Idle）

### 2. 实时性能提升

| 指标 | 轮询调度 | FreeRTOS |
|------|---------|----------|
| 按键响应 | 最坏10ms | 1ms ⚡ |
| 任务切换 | 顺序执行 | 抢占式 |
| CPU利用率 | 100% | 动态 💡 |

### 3. 代码质量

- 📝 完整的中文注释
- 🎯 模块化设计
- 🔒 任务独立栈空间
- 📊 清晰的任务优先级

---

## 📚 编译与烧录

### 环境要求

- **IDE**: Keil MDK-ARM 5.38+
- **编译器**: ARM Compiler 6.22 (ARMCLANG)
- **调试器**: ST-Link V2/V3
- **SDK**: STM32CubeF4

### 编译步骤

1. 打开项目文件 `MDK-ARM/GD32_User_Test.uvprojx`
2. 选择编译器 ARM Compiler 6
3. 编译项目 (F7)
4. 下载到目标板 (F8)

### 重要配置

```c
// FreeRTOSConfig.h
#define configCPU_CLOCK_HZ              216000000  // 216MHz
#define configTICK_RATE_HZ              1000       // 1ms
#define configTOTAL_HEAP_SIZE           15360      // 15KB
#define configMAX_PRIORITIES            7
```

---

## 📖 使用说明

### 快速开始

1. **上电初始化**
   - OLED显示 "system idle"
   - 串口输出 "====FreeRTOS Init===="

2. **启动采集**
   ```
   串口发送: ADC_START
   ```

3. **读取数据**
   ```
   串口发送: READ_DATA
   返回: 均值、RMS、峰峰值
   ```

4. **保存数据**
   ```
   串口发送: SAVE_SD
   数据保存至SD卡
   ```

---

## 🔍 故障排查

详见 [FREERTOS_README.md](./FREERTOS_README.md)

常见问题：
- ❓ 编译错误 → 检查编译器版本和portable层路径
- ❓ 任务不运行 → 检查栈大小和堆内存配置
- ❓ SD卡无法写入 → 检查FatFS配置和卡格式化

---

## 📜 开源协议

本项目采用 **MIT License** 开源协议。

---

## 👨‍💻 作者信息

**陈琪琦 (Chen Qiqi)**  
- 🎓 广东工业大学 - 电子信息专业本科生
- 🔬 研究方向：嵌入式软件开发
- 🌐 GitHub: [@Oct7love](https://github.com/Oct7love)
- 📍 位置：广东 · 日本东京

### 其他项目

- [smart-helmet-ai](https://github.com/Oct7love/smart-helmet-ai) - ESP32+STM32智能安全帽（小智AI语音助手）
- [smart_car](https://github.com/Oct7love/smart_car) - 电赛智能寻迹小车
- [RTThread-ESP8266-DHT11-OneNet](https://github.com/Oct7love/RTThread-ESP8266-DHT11-OneNet) - RT-Thread温湿度监测系统

---

## 🙏 致谢

- FreeRTOS官方社区
- STMicroelectronics
- ARM官方文档

---

## 📞 联系方式

如有问题或建议，欢迎：
- 🐛 提交Issue
- 💬 发起Discussion
- ⭐ Star本项目

---

**最后更新**: 2025年12月26日  
**项目状态**: ✅ 已完成移植，编译通过


