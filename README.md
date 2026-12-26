# 玄武 STM32F103ZET6 智能密码锁与多传感器系统

主控运行 FreeRTOS。CT107D 保留 51 芯片，通过 UART2 转接键盘、LCD、传感器与继电器。51 不保存密码，也不做身份判断。两板只交换串口数据，不并接 GPIO 总线。

[Keil 工程](SmartLock.uvprojx) · [STM32 固件](Output/F103ZE.hex) · [CT107D 固件](Output/CT107D.hex) · [协议定义](Common/link.h)

**验证进度**　已完成两端编译、门禁逻辑测试、CRC 和 HEX 文件检查。实板通信、LCD 时序、继电器动作和传感器精度仍待验证。项目用于教学演示，请勿直接作为实际门禁使用。

### 界面预览

![LCD12864 开机进度条和密码输入界面模拟](Output/boot-preview.gif)

动画根据固件的字符布局模拟，数值为示例。主控收到第 10 帧有效上报后进入密码输入界面。屏幕同时显示时间、温度、距离、频率、光照和电位器读数。

### 一次开锁如何完成

```mermaid
sequenceDiagram
    participant B as CT107D
    participant S as STM32F103ZET6
    B->>S: UART2 上报键值和传感器数据（16 字节）
    S->>S: Receive 校验帧，Access 判断口令与超时
    S->>S: Display 生成四行字符，Transmit 添加 CRC
    S->>B: USART1 返回同序号的应答（71 字节）
    B->>B: 校验通过后更新 LCD 和继电器
    Note over B: 应答超时或无效时释放继电器
```

F103 通过串口中断接收字节，四个 FreeRTOS 任务用队列传递数据。开锁期间仍处理每次上报，通过截止时间判断何时恢复上锁。具体逻辑见 [门禁状态机](App/control.h) 和 [任务调度](App/main.c)。

## 1　先确认硬件

- 玄武板按 STM32F103ZET6、512 KB Flash、64 KB RAM 配置。主频由内部 HSI 经 PLL 产生 64 MHz，无需指定外部晶振。默认 USART1 用 PA9、PA10。若板载 USB 转串口的 TX 也接在 PA10，先断开该跳线，避免两个输出同时驱动。
- CT107D 按 CT107D V1.0–V2.0 原理图 U1 的 IAP15F2K61S2 和 STC15 系列双串口寄存器设计，系统时钟设为 **11.0592 MHz**。若实际装 STC89C52，当前 51 固件不适用。请先核对芯片丝印。
- LCD2 需要 20 针 ST7920 兼容 LCD12864，8 位并口，自带字符库。核对 1 脚及背光极性，调 Rb1 对比度。屏幕用 ASCII，避免不同字库的汉字编码差异。
- 演示用 K1 和板载 L10 模拟开锁。先不接外部负载。本项目没有真实门锁的位置检测，UNLOCKED 表示主控的开锁指令。

## 2　断电接线

两板分别正常供电，连接公共地。串口按 3.3 V 与 5 V 域使用适合推挽 UART 的双向分通道电平转换模块，两个通道的方向相反。不要把两板电源输出接在一起。不要使用 RS-232 电平。

| 玄武板 | 方向 | CT107D | 用途 |
|---|---|---|---|
| PA9 / USART1_TX | 经电平转换 → | J10-1 / P1.0 / RXD2 | 下发屏幕和继电器命令 |
| PA10 / USART1_RX | 经电平转换 ← | J10-2 / P1.1 / TXD2 | 接收键值及传感器数据 |
| GND | 共地 | J10-9 或 J10-20 | 信号参考 |

**必须拔掉 J2 原有的两只短接帽。** 默认超声波占用 UART2 的 P1.0、P1.1。按下表用两根母对母跳线改接，J2 的 3、4 脚不再短接。以下编号以所给 PDF 中的网络标号为准。

| CT107D 操作 | 功能 |
|---|---|
| J2-1 (N_A1) 接 J11-18 (P2.2) | 超声发射 |
| J2-2 (N_B1) 接 J11-16 (P2.4) | 超声接收，J3-1 与 J3-2 不短接 |
| J3-15 (NET_SIG) 短接 J3-16 (P3.4) | NE555 接计数器 T0 |
| J5 短接 1–2 | 矩阵键盘，第一列接 P4.4 |
| J13 短接 2–3 | WR 接地，I/O 模式控制锁存器 |
| LCD2 插上屏幕 | P0 数据，P2.0 RS，P2.1 RW，P1.2 E，P2.6 PSB |

P3.4 用于 NE555，**不要按 S16–S19**。PCF8591 与屏幕共用 P2.0/P2.1，51 在 LCD 的 E 为低时串行执行 I²C 操作。DS18B20 用 P1.4，DS1302 用 P1.3、P1.7、P2.3，无需额外飞线。

## 3　烧录与使用

1. STC-ISP 选择实际的 51 型号，设置 11.0592 MHz，加载 Output/CT107D.hex，通过 CT107D 自带 USB 下载口按提示冷启动。单独运行时应显示 OFFLINE LOCKED。板载 CH340 接 UART1，不能代替两板间的 UART2。
2. 玄武板通过 ST-Link / SWD 下载 Output/F103ZE.hex，BOOT0 置低，从 Flash 复位运行。也可以打开 SmartLock.uvprojx 在 Keil 中编译下载。
3. 上电联通后约 1 秒进度条，随后第一行显示 PIN 输入状态，第二行时间、温度，第三行距离、频率，第四行光照和电位器的 ADC 原始值。无效数据为横线。若只重启 51，主控仍在运行，不会重新播放动画。
4. 每次单击并松开一个键，建议按住约 150 ms。默认密码 **123456**，按 # 确认。星号退格。满 6 位后忽略更多数字。15 秒无输入清除，验证通过开锁约 5 秒，连续三次输错锁定 30 秒。修改 App/board.h 的 ACCESS_PIN 后重新编译主控，保持 6 位数字。

| 第一列 | 第二列 | 第三列 |
|---|---|---|
| S7 → 1 | S11 → 2 | S15 → 3 |
| S6 → 4 | S10 → 5 | S14 → 6 |
| S5 → 7 | S9 → 8 | S13 → 9 |
| S4 → 删除 | S8 → 0 | S12 → 确认 |

## 4　联调与验收

- 先看 LCD。空白先查 LCD2 方向、控制器和 Rb1。持续离线则检查共地、UART 交叉方向、J2 是否拔帽和 51 下载时钟。用逻辑分析仪按 38400、8N1 解码，先看 P1.1 上的 A5，再看 PA9 上的 5A。
- 按 S7、S11、S15、S6、S10、S14、S12。检查星号、L10、继电器以及约 5 秒后释放。开锁时断开串口的一条信号线，51 在下一次通信超时后应释放继电器。再接回检查不会自行重开。失联保护依赖 51 仍在正常运行。
- 旋转 Rb2 看 POT，遮挡 RD1 看 LDR，范围均为 0–255。旋转 Rb3 看频率，约每秒更新。T0 为 16 位计数，超过一个采样周期 65535 个脉冲会回卷。未接 NE555 时可能为 0 Hz。
- DS18B20 首次有效结果约需 2 秒。DS1302 使用 24 小时制，有效读数会保留，停振或时间字段越界时用主控编译时刻初始化，不提供自动对时。时间有偏差可在 App/display.c 调整初值并按需初始化。
- 超声波前放置平整硬板，在 20、50、100 cm 三点比对。发射约 40 kHz，距离由计时估算，未校准。现场偏差可在 Bridge/sensors.h 的 distance 中修正。未收到回波显示横线。

## 5　工程和协议

| 文件 | 职责 |
|---|---|
| App/main.c | 4 个 FreeRTOS 任务。Receive 收帧，Access 做密码和超时处理，Display 生成画面，Transmit 发送。中断送字节队列，任务间用长度为 1 的快照队列 |
| App/control.h、App/display.c | 口令状态机、动画和 4 行字符画面 |
| Bridge/ct107d.c、board.h | 51 串口轮询、按键消抖、继电器超时保护 |
| Bridge/sensors.h、display.h | RTC、单总线、超声波、计频、I²C 和 LCD 写入 |
| Common/link.h | 两端共用的字段偏移和 CRC-8/MAXIM |
| FreeRTOS、CMSIS | 来自本机 STM32CubeF1 V1.8.6，内核 V10.3.1 |

51 约每 100 ms 发起一次交换，多字节字段低字节在前。CRC 初值 0，反射多项式 0x8C，覆盖末字节前的全部内容。

- 上行 16 字节。0 为 A5，1 序号，2 ASCII 按键或 0，3–5 时分秒，6–7 有符号温度（0.1 ℃），8–9 厘米，10–11 Hz，12–13 AIN1 和 AIN3，14 的 bit0–4 依次表示时钟、温度、距离、频率、ADC 有效，bit7 表示上次应答成功，15 为 CRC。
- 下行 71 字节。0 为 5A，1 同序号，2 为继电器命令 0 或 1，3–5 备用初始化时分秒，6–69 为 LCD 四行各 16 字符，70 为 CRC。51 等待约 41 ms。应答超时、序号不符或 CRC 错误时关闭继电器。F103 检测到掉线后清除未完成输入并取消开锁。
- 教学演示使用固定密码，复位主机会清除失败次数。串口明文且 CRC 仅用于检错，不提供命令认证。不要直接部署为实际安防门禁。

## 6　从源码编译与测试

```powershell
git clone https://github.com/sansuizye/stm32f103zet6_code_block.git
cd stm32f103zet6_code_block
```

| 目标 | 工具与操作 |
|---|---|
| STM32F103ZET6 | Keil µVision 5、ARM Compiler 6.16 和 STM32F1xx_DFP 2.4.1。打开 [SmartLock.uvprojx](SmartLock.uvprojx) 并 Rebuild，产物为 `build/SmartLock.hex`。 |
| CT107D | 安装 SDCC 4.4.0，将 `sdcc`、`packihx` 加入 PATH。入口为 [Bridge/ct107d.c](Bridge/ct107d.c)。 |
| 本地测试 | 安装 GCC 与 Python 3。无需连接开发板即可执行门禁状态机、CRC 和固件格式检查。 |

Windows 下可运行以下脚本。编译器与本机缓存不随仓库分发。若本机安装路径不同，先调整 [build.ps1](build.ps1) 的 µVision 路径，并确保 GCC 在 PATH 中。

```powershell
./build.ps1
./tests.ps1
```

只想验证仓库中已有的固件与逻辑，可直接执行 `./tests.ps1`。在 Linux 或 macOS 下也可运行以下命令。

```sh
mkdir -p build
gcc -std=c99 -Wall -Wextra -IApp -ICommon tests/test.c -o build/test
./build/test
python3 tests/hex.py
```

[门禁测试](tests/test.c) 覆盖退格、输入超时、自动上锁、连续输错、锁定恢复与 CRC 检错。[HEX 检查](tests/hex.py) 验证校验和、地址范围和中断向量。仅在 Keil 中编译时，请使用 `build/SmartLock.hex`，运行完整构建脚本才会同步到 `Output/`。

## 7　第三方组件

项目包含 STM32CubeF1 V1.8.6 中的 [CMSIS 与 STM32 设备文件](CMSIS/) 和 [FreeRTOS V10.3.1](FreeRTOS/)。相关条款见 [STM32 设备文件许可证](CMSIS/LICENSE.txt)、[FreeRTOS 许可证](FreeRTOS/License/license.txt) 及各源文件头部声明。
