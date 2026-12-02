# 实验九 外部中断与定时器

[PDF 报告](report.pdf) · [Word 报告](report.docx)

## 实验过程

1. 打开 [Exp09_Interrupt.uvprojx](Keil5/Exp09_Interrupt.uvprojx)，按目标选择外部中断、蜂鸣器 PWM 或定时器模式。按键输入逻辑在 [key_filter.c](Keil5/User/key_filter.c)。
2. [Proteus](Proteus/) 中编号 01 为按键选灯，02 为频率、占空比和静音，03～05 分别检查 500 ms、1 s、250 ms 翻转。R6 用 TIM2 演示 C8 的 TIM4 任务。
3. 普中精灵板用[课堂演示工程](PRECHIN_C8/Exp09_Prechin_C8.uvprojx)。按键稳定约 20 ms 后确认动作，PB0 输出短鸣，长按一次触发。

## 实验结果

原记录验证了四键选灯、PWM 档位与定时器翻转，保留[仿真和固件核验](Evidence/)。精灵板四键、灯排与蜂鸣器的映射见[课堂演示说明](PRECHIN_C8/课堂演示说明.txt)。
