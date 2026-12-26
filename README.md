# 玄武 STM32F103ZET6 智能密码锁与多传感器系统

玄武 STM32F103ZET6 运行 FreeRTOS，直接驱动外接 ST7920 LCD12864 并处理密码。CT107D 保留 51 芯片，扫描板载矩阵键盘、采集传感器并控制继电器。51 不保存密码，也不做身份判断。两板只交换串口数据，不并接 GPIO 总线。

[Keil 工程](SmartLock.uvprojx) · [STM32 固件](Output/F103ZE.hex) · [CT107D 固件](Output/CT107D.hex) · [协议定义](Common/link.h)

> **升级提醒**　请同时烧录本次提交的两份 HEX。新版下行从 71 字节缩短为 7 字节，帧头也已更换。旧版两端不能和新版混用。

**验证进度**　已完成两端编译、门禁逻辑测试、CRC 和 HEX 文件检查。实板通信、LCD 时序、继电器动作和传感器精度仍待验证。项目用于教学演示，请勿直接作为实际门禁使用。

### 界面预览

![LCD12864 开机进度条和密码输入界面模拟](Output/boot-preview.gif)

[完整演示视频（83 秒）](Output/LCD12864-demo.mp4) · [完整屏幕动图](Output/LCD12864-demo.gif)

模拟使用主控的状态机和排版函数，传感器数据为示例。主控上电后独立播放约 1.2 秒的进度条，通信正常后允许输入密码，离线时提示检查 CT107D。屏幕同时显示时间、温度、距离、频率、光照和电位器读数。

### 一次开锁如何完成

```mermaid
sequenceDiagram
    participant B as CT107D
    participant S as STM32F103ZET6
    B->>S: UART2 上报键值和传感器数据（16 字节）
    S->>S: Receive 校验帧，Access 判断口令与超时
    S->>S: Access 分别向 Transmit 和 Display 投递消息
    S->>B: USART1 返回同序号的应答（7 字节）
    B->>B: 校验通过后更新继电器
    S->>S: Display 通过 PC0 至 PC3 刷新 ST7920
    Note over B: 应答超时或无效时释放继电器
```

F103 通过串口中断接收字节，四个 FreeRTOS 任务用队列传递数据。开锁期间仍处理每次上报，通过截止时间判断何时恢复上锁。具体逻辑见 [门禁状态机](App/control.h) 和 [任务调度](App/main.c)。

## 1　先确认硬件

- 玄武板按 STM32F103ZET6、512 KB Flash、64 KB RAM 配置。主频由内部 HSI 经 PLL 产生 64 MHz，无需指定外部晶振。默认 USART1 用 PA9、PA10。玄武板 P4 将 USART1 引到 CH340，连接 CT107D 前拔掉 P4 的 1–2、3–4 跳帽，使用 MCU 侧 1、3 脚。
- CT107D 按 CT107D V1.0–V2.0 原理图 U1 的 IAP15F2K61S2 和 STC15 系列双串口寄存器设计，系统时钟设为 **11.0592 MHz**。若实际装 STC89C52，当前 51 固件不适用。请先核对芯片丝印。
- 外接 ST7920 LCD12864 使用串行模式和内置字符库。屏幕接玄武 P1，不接玄武 34 针 TFTLCD 插座或 CT107D 的 LCD2。
- 演示用 K1 和板载 L10 模拟开锁。先不接外部负载。本项目没有真实门锁的位置检测，UNLOCKED 表示主控的开锁指令。

## 2　断电接线

### 玄武 P1 接外置 ST7920

以下为本工程选择的 GPIO。PC0～PC3 与摄像头数据线共用，请不要同时接摄像头。核对 LCD 模块丝印、供电和输入阈值，5 V 模块建议在四路输出之间加 5 V 供电的 74AHCT125 等 3.3 V 转 5 V 缓冲器，启用对应输出。电源、对比度和背光按模块规格接线，所有设备共地。

| 玄武 P1 | ST7920 信号 | 作用 |
|---|---|---|
| P1-20 / PC0 | RS / CS | 高电平片选 |
| P1-19 / PC1 | R/W / SID | 串行数据 |
| P1-22 / PC2 | E / SCLK | 串行时钟 |
| P1-21 / PC3 | /RST | 低有效复位 |
| GND | PSB | 串行模式，确认模块允许切换 |

驱动见 [App/lcd.c](App/lcd.c)，采用 [ST7920 串行写入格式](https://www.digole.com/images/file/Digole_12864_LCD.pdf#page=20)。只写变化的行，显示任务独占接口。即使不接 51，主控也应先显示开机动画，再显示 OFFLINE LOCKED。

### 玄武 P4 和 CT107D J10 连接

两板分别正常供电，连接公共地。串口按 3.3 V 与 5 V 域使用适合推挽 UART 的双向分通道电平转换模块，两个通道的方向相反。不要把两板电源输出接在一起。不要使用 RS-232 电平。

| 玄武板 | 方向 | CT107D | 用途 |
|---|---|---|---|
| P4-3 / PA9 / USART1_TX | 经电平转换 → | J10-1 / P1.0 / RXD2 | 下发继电器命令及 RTC 初值 |
| P4-1 / PA10 / USART1_RX | 经电平转换 ← | J10-2 / P1.1 / TXD2 | 接收键值及传感器数据 |
| GND | 共地 | J10-9 或 J10-20 | 信号参考 |

**必须拔掉 J2 原有的两只短接帽。** 默认超声波占用 UART2 的 P1.0、P1.1。按下表用两根母对母跳线改接，J2 的 3、4 脚不再短接。以下编号以所给 PDF 中的网络标号为准。

| CT107D 操作 | 功能 |
|---|---|
| J2-1 (N_A1) 接 J11-18 (P2.2) | 超声发射 |
| J2-2 (N_B1) 接 J11-16 (P2.4) | 超声接收，J3-1 与 J3-2 不短接 |
| J3-15 (NET_SIG) 短接 J3-16 (P3.4) | NE555 接计数器 T0 |
| J5 短接 1–2 | 矩阵键盘，第一列接 P4.4 |
| J13 短接 2–3 | WR 接地，I/O 模式控制锁存器 |

P3.4 用于 NE555，**不要按 S16–S19**。PCF8591 使用 P2.0/P2.1，LCD2 留空。DS18B20 用 P1.4，DS1302 用 P1.3、P1.7、P2.3，无需额外飞线。

## 3　烧录与使用

1. STC-ISP 选择实际的 51 型号，设置 11.0592 MHz，加载 Output/CT107D.hex，通过 CT107D 自带 USB 下载口按提示冷启动。单独运行时 51 只发送传感器帧，继电器保持关闭。板载 CH340 接 UART1，不能代替两板间的 UART2。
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

- 先看 LCD。空白先查 PSB、PC0～PC3、复位、模块对比度和电平转换。持续离线则检查共地、UART 交叉方向、J2 是否拔帽和 51 下载时钟。用逻辑分析仪按 38400、8N1 解码，先看 P1.1 上的 A6，再看 PA9 上的 6A。
- 按 S7、S11、S15、S6、S10、S14、S12。检查星号、L10、继电器以及约 5 秒后释放。开锁时断开串口的一条信号线，51 在下一次通信超时后应释放继电器。再接回检查不会自行重开。失联保护依赖 51 仍在正常运行。
- 旋转 Rb2 看 POT，遮挡 RD1 看 LDR，范围均为 0–255。旋转 Rb3 看频率，约每秒更新。T0 为 16 位计数，超过一个采样周期 65535 个脉冲会回卷。未接 NE555 时可能为 0 Hz。
- DS18B20 首次有效结果约需 2 秒。DS1302 使用 24 小时制，有效读数会保留，停振或时间字段越界时用主控编译时刻初始化，不提供自动对时。时间有偏差可在 App/display.c 调整初值并按需初始化。
- 超声波前放置平整硬板，在 20、50、100 cm 三点比对。发射约 40 kHz，距离由计时估算，未校准。现场偏差可在 Bridge/sensors.h 的 distance 中修正。未收到回波显示横线。

## 5　工程和协议

| 文件 | 职责 |
|---|---|
| App/main.c | 4 个 FreeRTOS 任务。Receive 收帧，Access 做密码和超时处理，Display 生成画面，Transmit 发送。rx 缓冲 64 字节，reports 按顺序保留最多 4 帧，screens 与 commands 各保留 1 项。任务优先级依次为 Receive 5、Access 4、Transmit 3、Display 1 |
| App/control.h、App/session.h | 口令状态机、失联检测、应答生成 |
| App/display.c、App/panel.h、App/lcd.c | 本地动画、4 行排版、ST7920 串行写入 |
| Bridge/ct107d.c、board.h | 51 串口轮询、按键消抖、继电器超时保护 |
| Bridge/sensors.h | RTC、单总线、超声波、计频和 I²C |
| Common/link.h | 两端共用的字段偏移和 CRC-8/MAXIM |
| FreeRTOS、CMSIS | 来自本机 STM32CubeF1 V1.8.6，内核 V10.3.1 |

51 约每 100 ms 发起一次交换，多字节字段低字节在前。CRC 初值 0，反射多项式 0x8C，覆盖末字节前的全部内容。

- 上行 16 字节。0 为 A6，1 序号，2 ASCII 按键或 0，3–5 时分秒，6–7 有符号温度（0.1 ℃），8–9 厘米，10–11 Hz，12–13 AIN1 和 AIN3，14 的 bit0–4 依次表示时钟、温度、距离、频率、ADC 有效，bit7 表示上次应答成功，15 为 CRC。
- 下行 7 字节。0 为 6A，1 同序号，2 为继电器命令 0 或 1，3–5 备用初始化时分秒，6 为 CRC。38400 8N1 时纯下行耗时约 1.82 ms。51 等待约 41 ms。应答超时、序号不符或 CRC 错误时关闭继电器。F103 约 300 ms 未收到有效帧、收到非连续序号或上次应答失败时清空输入并取消开锁。重新联通后须重新验证。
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

[门禁测试](tests/test.c) 覆盖退格、输入超时、自动上锁、连续输错、锁定恢复、断线重连、序号回卷与跳变、LCD 排版和 CRC 检错。[HEX 检查](tests/hex.py) 验证校验和、地址范围和中断向量。仅在 Keil 中编译时，请使用 `build/SmartLock.hex`，运行完整构建脚本才会同步到 `Output/`。

## 7　第三方组件

项目包含 STM32CubeF1 V1.8.6 中的 [CMSIS 与 STM32 设备文件](CMSIS/) 和 [FreeRTOS V10.3.1](FreeRTOS/)。相关条款见 [STM32 设备文件许可证](CMSIS/LICENSE.txt)、[FreeRTOS 许可证](FreeRTOS/License/license.txt) 及各源文件头部声明。
