# 实验七 STM32 标准库 GPIO

[PDF 报告](report.pdf) · [Word 报告](report.docx)

## 实验过程

1. 用 MDK-ARM 打开 [Exp07_GPIO.uvprojx](Keil5/Exp07_GPIO.uvprojx)，选择 SIM_R6_Blink 或 SIM_R6_Key，源码位于 [Keil5/User](Keil5/User/)。
2. 在 Proteus 打开[闪烁工程](Proteus/01_LED_Blink.pdsprj)或[按键切换工程](Proteus/02_Key_Toggle.pdsprj)。短按并松开常开按钮会更新灯态。
3. [C8 外接板方案](board-c8/)保留旧版按键控制和闪烁两个目标，接线依据[对应实物接线图](board-c8/实物接线图.png)。

## 实验结果

[四帧记录](Evidence/按键切换验收.png)展示同次仿真中上电及三次松开后的灯态，顺序为灭、亮、灭、亮。闪烁目标亮、灭各约 500 ms。复现细节见[原操作说明](先读我.txt)。
