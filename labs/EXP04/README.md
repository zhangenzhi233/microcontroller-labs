# 实验四 51 单片机 UART 串口通信

[PDF 报告](report.pdf) · [Word 报告](report.docx)

## 实验过程

1. 用 [exp04.uvproj](exp04.uvproj) 编译 [main.c](main.c)。定时器 1 使用方式 2，SMOD = 1，TH1 和 TL1 均为 0xF4。串口以中断方式收发。
2. 用 [exp04.pdsprj](exp04.pdsprj) 仿真。P3.1/TXD 接终端 RXD，P3.0/RXD 接终端 TXD。时钟设为 11.0592 MHz，终端设为 4800 bit/s、8N1，并关闭本地回显。
3. 在 12T 模式下把 [HEX](Objects/exp04.hex) 下载到 STC89C5xx-RC 实验板，用 CH340 串口测试。发现错码后，将按 12 MHz 设置的重载值 0xF3 改为适配实物时钟的 0xF4。

## 实验结果

[仿真回显](Evidence/uart-simulation.png)和[实物回显](Evidence/board-echo.png)均记录原样返回。实物接收区显示 3 组测试字符串，共 36 个字符。串口助手操作见[演示视频](Evidence/uart-board.mp4)。
