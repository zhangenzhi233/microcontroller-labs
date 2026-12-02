# 实验六 LCD1602 液晶显示

[PDF 报告](report.pdf) · [Word 报告](report.docx)

## 实验过程

1. 用 [Keil C51 工程](exp06.uvproj) 编译 [main.c](main.c)。8 位目标 A6_LCD1602_8bit 将 AT89C52 的 P0.0～P0.7 分别接 LM016L 的 D0～D7，并各加 10 kΩ 上拉。RS、RW、E 依次接 P2.6、P2.5、P2.7。
2. 用 0x38 初始化双行显示，用 0x80 和 0xC0 选择两行首地址。修改 line1、line2 后重新编译。
3. 打开 [exp06.pdsprj](exp06.pdsprj)，加载 [8 位 HEX](Objects/LCD_8bit/exp06_8bit.hex)，时钟设为 11.0592 MHz。备用的 [4 位 HEX](Objects/LCD_4bit/exp06_4bit.hex)用于相应的 A6 转接板。

## 实验结果

原仿真完成了两行文字显示。[原电路截图](Evidence/lcd1602-simulation.png)遮盖了其中的身份文字。公开源码和固件使用演示文本 LCD Demo 06! 和 0123456789，[8 位](Objects/A6_LCD1602_8bit-public.log)和[4 位](Objects/A6_LCD1602_4bit_adapter-public.log)重新编译记录均为 0 错误、0 警告。
