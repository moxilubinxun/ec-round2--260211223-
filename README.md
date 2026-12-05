 # ec-round2-<260211223>
MCU STM32F401CCU6

## 1. 构建
| 工具 | 版本 |  
|---|---|
|stm32cubemx| 6.18.1|
|gnu-tools-for-stm32|14.3.1+st.2  
|ninja              |    1.13.2+st.1
|programmer	|2.23.0\
|cmake |	--4.4.0+st.1\
|cmake --build --preset Debug
|stlink-gdbserver |	7.14.0+st.2

## 2. 目录结构
├── Core/              CubeMX 生成（只改 USER CODE 区）\
├── Drivers/           HAL 与 CMSIS\
├── USB_DEVICE/        USB CDC 设备类\
├── cmake/             工具链文件（由 CubeMX 生成，未手改）\
├── bsp/               板级驱动：PWM / I²C / USART / USB 传输层\
├── device/            外设组件：舵机映射、MPU6050 驱动\
├── docs/              pdf,图片\
├── protocol/          帧编解码与 CRC8（全工程唯一一份）\
├── application/       任务层：插补、状态机、上报\
├── ec_round2_xxx.ioc  CubeMX 工程文件（评审用其重新生成对照）\
├── CMakePresets.json  Debug / Release 预设\
├── AI.MD              AI 使用记录\
├── COST.md            采购清单与实际花销\
├── 供电说明.md          供电\
├── 设计说明.md\
├── 插补算法.MD\
└── README.md
## 3. 接线表
| 功能 | MCU 引脚 | 外设 / 资源 | 说明 |
|---|---|---|---|
| 底座舵机 | PA6 | TIM3_CH1 | 50Hz PWM |
| 肩舵机 | PA7 | TIM3_CH2 | 50Hz PWM，顺时针 |
| 肘舵机 | PB0 | TIM3_CH3 | 50Hz PWM，顺时针 |
| 夹爪舵机 | PB1 | TIM3_CH4 | 50Hz PWM |
| 调试串口 TX | PA9 | USART1 | 115200 8N1 → CH340 RXD |
| 调试串口 RX | PA10 | USART1 | ← CH340 TXD |
| USB D− | PA11 | USB_OTG_FS | 板载 USB 口 |
| USB D+ | PA12 | USB_OTG_FS | 板载 USB 口 |
| 用户 LED | PA5 | GPIO_Output | 外部 LED|
| 用户按键 | PA0 | GPIO_Input | 内部上拉，按下为低 |
| 用户按键 | PA1 | GPIO_Input | 内部上拉，按下为低 |
| SWD | PA13/PA14 | SYS | 接 ST-Link（不接 3V3） |
|mpu6050|   PB6 PB7|i2c|外部上拉|
## 4. AI 使用记录
见 [AI.md](AI.md)
## 5. 采购与成本
见[COST.MD](COST.MD)
## 6. 插补算法 
见[插补算法.MD](插补算法.MD)

## 7. 供电说明
见[供电说明.md](供电说明.md)

## 8. 补充
由于个人原因与技术原因，此项目工程缺少，t5，as5600控制360度舵机\
因项目不是完整，测试为按键测试，测试他到达指定角度，软件钳位，由于底座无法进行准确的位置转动，故一直定位在原地不动，否者会疯狂打转


<div align="center">
  <h3>🐳 DeepSeek 联合开发认证</h3>
  <p>
    <b>[ 人类（我） ]</b> 💡 提供灵感、烧板子、扫断齿轮 <br>
    <b>[ AI（DeepSeek）]</b> 💻 输出 CMake、写 S 曲线、解释 LDO <br>
    <i>"代码是你写的，Bug 也是你调的" —— 赛博包工头 🐳</i>
  </p>
</div>