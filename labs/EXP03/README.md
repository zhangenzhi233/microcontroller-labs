# 实验三 51 单片机流水灯

[PDF 报告](report.pdf) · [Word 报告](report.docx)

## 实验过程

1. 按版本打开 Keil C51 工程。三种程序分别位于[单灯常亮](led-on/)、[单灯闪烁](led-blink/)、[8 灯流水](led-chase/)。
2. AT89C52 使用 12 MHz 时钟。LED 负极接 P2.0～P2.7，正极各经 330 Ω 电阻接电源，输出为低时点亮。流水程序以 0xFE 为起始段，循环左移。
3. 在 [Proteus 工程](led-chase/exp03.pdsprj)中检查 LED 极性并加载同项目 Objects 下的 HEX，再将三个工程各自的固件烧写到 89C52 实验板。

## 实验结果

- [仿真画面](Evidence/chase-simulation.png)中，D1～D8 依次点亮，每次只亮一盏。P2 的循环序列为 FE、FD、FB、F7、EF、DF、BF、7F。
- 实物记录包括[单灯常亮照片](Evidence/single-on-board.jpg)、[单灯闪烁视频](Evidence/led-blink-board.mp4)和[流水灯视频](Evidence/led-chase-board.mp4)。
