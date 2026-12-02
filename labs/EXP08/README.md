# 实验八 共阳数码管与倒计时

[PDF 报告](report.pdf) · [Word 报告](report.docx)

## 实验过程

1. 打开 [Keil 工程](Keil5/Exp08_7SEG.uvprojx)。R6 仿真用 PC0～PC7，C8 配 A6 静态数码管改用 PB8～PB15 开漏输出。段码取反后驱动共阳数码管。
2. 用 [0～F 仿真](Proteus/01_Hex_Display.pdsprj)和[倒计时仿真](Proteus/02_Countdown.pdsprj)验证段码与刷新。修改后使用对应的 HEX。
3. 普中精灵板可打开[独立工程](PRECHIN_C8/Exp08_Prechin_C8.uvprojx)，选择 PRECHIN_C8_Countdown_Beep。该目标用板载无源蜂鸣器，约 2 秒长鸣后静音。

## 实验结果

[仿真对照图](Evidence/simulation_compare.png)记录显示变化、倒计时到 0 和保持。基础仿真、A6 接线、普中精灵板扩展入口见[操作说明](先读我.txt)，板载蜂鸣器的接口见[扩展说明](PRECHIN_C8/倒计时蜂鸣器说明.txt)。
