# 重庆邮电大学《微控制器原理与应用开发实验》

这里收录了重庆邮电大学（重邮，CQUPT）《微控制器原理与应用开发实验》的 12 次课程实验。

实验从 8051 单片机的 Keil 工程、固件生成和 Proteus 最小系统开始，逐步完成流水灯、UART、直流与步进电机、LCD1602，再在 STM32F103 上实现 GPIO、数码管、中断、串口和 DS18B20 测温。最后把 NEC 红外解码、OLED 和温控逻辑接到普中精灵开发板，做出可遥控、可按温度启停的风扇。

每次实验都提供过程说明和报告。进入对应目录可找到源码、工程、预编译固件、仿真画面、接线图，以及已有的实物照片、演示视频或测量记录。

## 12 次实验

| 实验 | 做了什么 | 观察到的结果 | 报告 |
| --- | --- | --- | --- |
| [01 Keil C51 工程与固件](labs/EXP01/) | 新建 AT89C51 工程，编译 P1.0 闪灯程序并生成 Intel HEX。 | Keil 输出 0 错误、0 警告，生成的固件用于实验二。 | [PDF](labs/EXP01/report.pdf) · [Word](labs/EXP01/report.docx) |
| [02 Proteus 最小系统](labs/EXP02/) | 搭建 AT89C51 最小系统，配置 12 MHz 时钟并加载实验一的固件。 | 仿真观察到 P1.0 上的 LED 亮灭。[电路与运行截图](labs/EXP02/Evidence/simulation.png) | [PDF](labs/EXP02/report.pdf) · [Word](labs/EXP02/report.docx) |
| [03 单灯与 8 灯流水](labs/EXP03/) | 以 P2 低电平点亮 LED，编写常亮、闪烁、8 灯循环三个独立工程。 | 仿真修正极性后从 D1 到 D8 循环，[实物视频](labs/EXP03/Evidence/led-chase-board.mp4)记录了流水效果。 | [PDF](labs/EXP03/report.pdf) · [Word](labs/EXP03/report.docx) |
| [04 UART 中断回显](labs/EXP04/) | 用定时器 1 设置波特率，串口中断读取 SBUF 并原样发送。 | 实物改用 11.0592 MHz 对应的重载值后，在 4800 8N1 下回显 A、123 和 hello。 | [PDF](labs/EXP04/report.pdf) · [Word](labs/EXP04/report.docx) |
| [05 直流与步进电机](labs/EXP05/) | 使用 ULN2003A 驱动电机，分别实现单键启停和三键正转、反转、停止。 | 仿真记录了直流电机运行和步进电机三种状态。 | [PDF](labs/EXP05/report.pdf) · [Word](labs/EXP05/report.docx) |
| [06 LCD1602 并行显示](labs/EXP06/) | 完成 8 位并行接口、命令与数据写入、两行 DDRAM 定位，保留备用 4 位目标。 | 仿真完成两行显示，公开版两种固件重编译均是 0 错误、0 警告。 | [PDF](labs/EXP06/report.pdf) · [Word](labs/EXP06/report.docx) |
| [07 STM32 GPIO](labs/EXP07/) | 配置 GPIO、低电平 LED 与按键消抖，在 Proteus 跟踪松开后的灯态。 | 上电及连续三次点按后依次为灭、亮、灭、亮。 | [PDF](labs/EXP07/report.pdf) · [Word](labs/EXP07/report.docx) |
| [08 共阳数码管与倒计时](labs/EXP08/) | 实现 0～F 段码循环和 9～0 倒计时，补充普中精灵板蜂鸣提示目标。 | 仿真记录了倒计时至 0 后保持，保留精灵板扩展源码和固件。 | [PDF](labs/EXP08/report.pdf) · [Word](labs/EXP08/report.docx) |
| [09 外部中断与定时器](labs/EXP09/) | 用 EXTI 和消抖选定亮灯数，增加 PWM 蜂鸣和定时翻转练习。 | K1～K4 对应 1、2、3、0 盏灯，精灵板演示版每次有效按键短鸣。 | [PDF](labs/EXP09/report.pdf) · [Word](labs/EXP09/report.docx) |
| [10 串口回显、OLED 与电机](labs/EXP10/) | 完成 USART1 和 USART3 回显，在精灵板加入 OLED 显示和逐行解析的电机指令。 | 实物回显与两行 OLED 显示正常。持续指令使电机旋转，1.5 秒点动仅观察到驱动状态变化。 | [PDF](labs/EXP10/report.pdf) · [Word](labs/EXP10/report.docx) |
| [11 DS18B20 采集和温控](labs/EXP11/) | 实现单总线采集、CRC 校验、上下限显示与报警，并加入高温电机扩展。 | 实物上限为 28 ℃，升至 28.25 ℃ 启动电机，回落至 28.00 ℃ 停转。 | [PDF](labs/EXP11/report.pdf) · [Word](labs/EXP11/report.docx) |
| [12 NEC 红外与温控风扇](labs/EXP12/) | 测量红外边沿并校验地址、命令反码，从遥控开关两灯和蜂鸣器扩展到手动、自动风扇。 | 实测遥控启停，以及 25.5 ℃ 启动、24.9 ℃ 保持、24.0 ℃ 停机。 | [PDF](labs/EXP12/report.pdf) · [Word](labs/EXP12/report.docx) |

## 复现方法

1. 下载或克隆整个仓库，保持目录层级。实验二引用相邻实验一的 HEX。
2. 实验一到六用安装了 C51 工具链的 Keil µVision 5 打开 .uvproj。实验七到十二用 MDK-ARM 打开 .uvprojx，工程配套 Arm Compiler 6 和 Keil.STM32F1xx_DFP 2.4.1。
3. 仿真可直接用 Proteus 8 打开 .pdsprj。按该实验 README 的对应关系选择 HEX，重编译后停止仿真、更新固件再运行。
4. 上板前根据 README 确认目标板、引脚及串口参数。部分 STM32 实验提供了 R6 仿真、通用 C8 接线和普中精灵板的独立目标。

## 实物结果

- [实验十](labs/EXP10/)记录 USART1 实物回显、OLED 文本和电机控制，也保留了短时点动时转轴未动的观察。
- [实验十一](labs/EXP11/)把 DS18B20 的阈值判断用于电机启停。设上限为 28 ℃ 后，实物记录了 28.25 ℃ 启动和 28.00 ℃ 停转。
- [实验十二](labs/EXP12/)保留了两套成果。基础版用红外切换灯和蜂鸣器，风扇版加入 OLED、手自动模式以及不同的启动和停止门槛。

## 关于资料

公开报告保留实验正文、代码及图表。报告身份字段和实验六截图中的身份信息已处理，实验六公开固件以演示文本重新编译。仓库收录实验交付材料。第三方库的许可保存在对应工程的 Licenses 目录，Keil 和 Proteus 软件需自行安装。
