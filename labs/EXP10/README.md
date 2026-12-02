# 实验十 STM32 异步通信与串口扩展

[PDF 报告](report.pdf) · [Word 报告](report.docx)

## 实验过程

1. 基础 [USART1](Proteus/EXP10.pdsprj) 使用 9600 bit/s、8N1。课后 [USART3](Proteus/USART3_C8.pdsprj) 使用 115200 bit/s、8N1，发送文本核对虚拟终端回显。
2. 在 [Exp10.uvprojx](Keil5/Exp10.uvprojx) 中选择 PRECHIN_C8_USART1_IO，把字节回显接入 OLED 和逐行指令处理。串口助手关闭本地回显，再发送文本、STATUS 或 MOTOR ON 等独立命令。
3. 原实例中 OLED 走 PB6/PB7 的 I²C，7 位地址 0x3C。J10 的 O1 经 ULN2003 接 PB8，驱动小直流电机。接线与命令格式见[实物操作说明](先读我.txt)。

## 实验结果

- 仿真保存了 [USART1](Evidence/proteus_echo.png)和 [USART3](Evidence/proteus_usart3.png)的回显画面。
- 实物字节原样返回，OLED 显示 UART10 OK 和 Hello 123。MOTOR TEST 令驱动输出约 1.5 秒后恢复，现场未见转轴移动。MOTOR ON 后观察到持续转动，最终断开 USB 后确认停转。收发、照片和回读记录见 [Evidence](Evidence/)。
