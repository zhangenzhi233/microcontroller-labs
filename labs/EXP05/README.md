# 实验五 直流电机与步进电机

[PDF 报告](report.pdf) · [Word 报告](report.docx)

## 实验过程

1. 直流方案用 P1.0 通过 ULN2003A 驱动，P3.2 接按钮。通过约 50 ms 的按下与松开消抖，让一次有效按键只切换一次。打开 [Keil 工程](dc-motor/exp05.uvproj)或 [Proteus 电路](dc-motor/exp05.pdsprj)。
2. 最终步进方案用 P1.0～P1.3 输出 03H、06H、0CH、09H 四组励磁码，P3.2～P3.4 分别接正转、反转、停止键。按键使用积分消抖，停止优先，保留最后一组励磁。
3. 打开 [单极性步进电机仿真](stepper-motor/REBUILD_UNIPOLAR/exp05_stepper_v2.pdsprj)，配套 Keil 工程为 [stepper_unipolar.uvproj](stepper-motor/REBUILD_UNIPOLAR/stepper_unipolar.uvproj)。stepper-motor 内还保留了双极性基础方案、按键控制与诊断试验。

## 实验结果

- 直流电机[运行截图](Evidence/dc-running.png)和[演示视频](Evidence/dc-motor-simulation.mp4)记录启停过程。停止仿真画面的转速显示是占位值。
- 步进电机的[正转](Evidence/stepper-forward.png)、[反转](Evidence/stepper-reverse.png)、[停止](Evidence/stepper-stop.png)都有截图，也可查看[连续演示](Evidence/stepper-motor-simulation.mp4)。本次实验在 Proteus 中完成。
