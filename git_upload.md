# GitHub上传指南

## 📦 方法1: 使用GitHub Desktop（推荐新手）

1. **下载GitHub Desktop**
   - 访问: https://desktop.github.com/
   - 安装并登录你的GitHub账号 @Oct7love

2. **创建新仓库**
   - File → Add Local Repository
   - 选择项目文件夹: `C:\Users\13615\Desktop\2025216673-code-广东工业大学`
   - 点击 "Create Repository"

3. **填写仓库信息**
   - Name: `industrial-voltage-freertos`
   - Description: `工业电压采集系统 - FreeRTOS实时操作系统移植`
   - 取消勾选 "Keep this code private"（公开仓库）

4. **上传到GitHub**
   - 点击 "Publish repository"
   - 完成！✅

---

## 📦 方法2: 使用Git命令行（推荐进阶）

### 第一步：初始化Git仓库

打开PowerShell，进入项目目录：

```powershell
cd "C:\Users\13615\Desktop\2025216673-code-广东工业大学"
```

初始化Git仓库：

```bash
git init
git add .
git commit -m "🎉 Initial commit: STM32F429工业电压系统FreeRTOS移植完成"
```

### 第二步：在GitHub创建仓库

1. 访问 https://github.com/new
2. 填写信息：
   - Repository name: `industrial-voltage-freertos`
   - Description: `工业电压采集系统 - STM32F429 + FreeRTOS实时操作系统`
   - Public（公开）
   - ❌ 不要勾选 "Add a README file"（我们已经有了）

3. 点击 "Create repository"

### 第三步：关联并推送

```bash
# 添加远程仓库
git remote add origin https://github.com/Oct7love/industrial-voltage-freertos.git

# 推送到GitHub
git branch -M main
git push -u origin main
```

### 第四步：输入GitHub凭据

如果提示输入用户名和密码：
- Username: `Oct7love`
- Password: **使用Personal Access Token** (不是GitHub密码)

#### 如何获取Personal Access Token?

1. GitHub头像 → Settings → Developer settings
2. Personal access tokens → Tokens (classic)
3. Generate new token (classic)
4. 勾选权限: `repo` (完整控制)
5. 复制Token（只显示一次，保存好！）

---

## 📦 方法3: 使用VSCode（如果已安装）

1. **打开项目**
   - VSCode → 打开文件夹 → 选择项目目录

2. **安装Git插件**
   - 左侧扩展栏 → 搜索 "GitHub Pull Requests and Issues"
   - 安装并登录GitHub

3. **初始化并推送**
   - 源代码管理 → 初始化仓库
   - 输入提交信息: `🎉 Initial commit`
   - 发布到GitHub

---

## ✅ 上传后的操作

### 1. 添加GitHub Topics（标签）

进入你的仓库 → Settings → Topics，添加：

```
freertos
stm32f429
embedded-systems
rtos
adc-sampling
voltage-measurement
industrial-iot
arm-cortex-m4
keil-mdk
stm32cube
```

### 2. 创建Release（可选）

1. 仓库页面 → Releases → Create a new release
2. Tag version: `v1.0.0`
3. Release title: `工业电压系统FreeRTOS移植 v1.0`
4. Description:
   ```markdown
   ## ✨ 主要功能
   - ✅ FreeRTOS实时操作系统移植完成
   - ✅ 6个实时任务，抢占式调度
   - ✅ 支持ARM Compiler 6.22
   - ✅ 高精度ADC采集 + DMA传输
   - ✅ SD卡存储 + SPI Flash
   - ✅ 串口命令系统
   
   ## 📊 性能提升
   - 按键响应时间: 10ms → 1ms
   - CPU利用率: 100% → 动态优化
   - 实时性: 轮询 → 抢占式
   ```

5. 点击 "Publish release"

### 3. 更新个人主页README

编辑 https://github.com/Oct7love/Oct7love/blob/main/README.md
添加新项目：

```markdown
### 🔥 最新项目

- [industrial-voltage-freertos](https://github.com/Oct7love/industrial-voltage-freertos) - 工业电压采集系统 + FreeRTOS实时操作系统移植 🆕
```

---

## 🎓 推荐的仓库描述

粘贴到GitHub仓库的About部分：

```
🏭 工业电压采集系统 - STM32F429 + FreeRTOS实时操作系统 | 抢占式多任务 | 高精度ADC | DMA传输 | SD卡存储 | ARM Compiler 6适配
```

Website: 可以填写你的个人博客或学校主页（可选）

---

## 📸 建议添加的资源

在仓库中创建 `docs/` 文件夹，添加：

1. **系统框图** (`docs/architecture.png`)
2. **硬件连接图** (`docs/hardware.png`)
3. **演示视频** (上传到B站，README中添加链接)
4. **效果截图** (`docs/screenshots/`)

---

## 🔗 参考链接

- [GitHub官方文档](https://docs.github.com/zh)
- [Git教程](https://www.runoob.com/git/git-tutorial.html)
- [Markdown语法](https://www.markdownguide.org/basic-syntax/)

---

**上传完成后，你的仓库URL将是**:  
🔗 https://github.com/Oct7love/industrial-voltage-freertos

祝上传顺利！🚀

