# 实验一 开发环境搭建与程序烧写流程

[PDF 报告](report.pdf) · [Word 报告](report.docx)

## 实验过程

1. 用 Keil µVision 5 的 C51 工具链打开 [exp01.uvproj](exp01.uvproj)。目标器件为 AT89C51，实验使用 12 MHz。
2. [main.c](main.c) 中用软件延时交替置位和复位 P1.0。在 Options for Target 的 Output 页启用 Create HEX File 后重编译。
3. 在 Objects 下检查 [exp01.hex](Objects/exp01.hex)。[实验二](../EXP02/) 用这个固件验证最小系统。

## 实验结果

[编译截图](Evidence/keil-build.png)记录 0 错误、0 警告以及 HEX 输出。公开工程的时钟参数按报告和实验二仿真统一为 12 MHz，源程序与初次生成的 HEX 保留。
