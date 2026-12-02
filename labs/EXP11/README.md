# 实验十一 DS18B20 温度采集与显示

[PDF 报告](report.pdf) · [Word 报告](report.docx)

## 实验过程

1. 用 [Proteus 工程](Proteus/EXP11.pdsprj)验证 DS18B20、LCD1602、阈值按键和告警。每 500 ms 启动一次转换，使用 11 位模式并验证暂存器的 CRC-8。
2. 打开 [Exp11.uvprojx](Keil5/Exp11.uvprojx) 查看采样、换算和报警逻辑。普中精灵板的基础版使用 [PRECHIN_C8](PRECHIN_C8/)，温控电机用 [PRECHIN_C8_MOTOR](PRECHIN_C8_MOTOR/)。
3. 在温控扩展中将 DS18B20 接 J9、电机接 J10 的 5V 和 O1。加热探头并保存串口数据，回落时在设定阈值观察电机停转。

## 实验结果

基础仿真记录了 27 ℃ 正常、29 ℃ 高温、17 ℃ 低温和阈值调整。普中精灵实物设 28 ℃ 为上限，升至 28.25 ℃ 时转轴启动，降至 28.00 ℃ 时停转。[实物启停、串口及编译日志](PRECHIN_C8_MOTOR/Logs/)与[仿真记录](Evidence/)均可查阅。
