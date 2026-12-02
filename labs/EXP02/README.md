# 实验二 Proteus 仿真平台构建与调试

[PDF 报告](report.pdf) · [Word 报告](report.docx)

## 实验过程

1. 用 Proteus 8 打开 [exp02.pdsprj](exp02.pdsprj)。保留本目录和相邻的 EXP01 目录，工程通过相对路径加载 [exp01.hex](../EXP01/Objects/exp01.hex)。
2. 检查 12 MHz 晶振、两只 22 pF 电容、10 kΩ 和 10 μF 组成的复位电路。EA 接 VCC，LED 经 330 Ω 电阻接到 P1.0。
3. 在单片机属性中核对 Program File 和 Clock Frequency，启动仿真。若换过目录，在单片机属性里重选固件。

## 实验结果

[仿真画面](Evidence/simulation.png)和[单片机设置](Evidence/mcu-settings.png)记录了运行结果和固件、时钟配置。程序来自实验一，Keil 工程与源代码见 [EXP01](../EXP01/)。
