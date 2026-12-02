实验八：普中精灵 STM32F103C8T6 实物版

1. 打开 Exp08_Prechin_C8.uvprojx，使用 ARM 版 Keil5。
   工程自带 main.c、CMSIS、ST 标准库、启动文件和相应许可文件。
   本机已用 ARM Compiler 6.24、Keil.STM32F1xx_DFP 2.4.1 编译。
   若提示未安装设备包，请安装 STM32F1xx_DFP。
   不需要 Proteus，也不需要另一个 A6 板。

2. 工具栏选择目标后按 F7 编译：
   PRECHIN_C8_Zero       一位数码管持续显示 0，推荐第一次下载。
   PRECHIN_C8_Hex        一位数码管每约 1 秒显示 0~9、A、b、C、d、E、F，循环。
   PRECHIN_C8_Countdown  上电显示 9，每约 1 秒减一，到 0 保持，按 RST 重来。
   PRECHIN_C8_Countdown_Beep  新增声光倒计时：短鸣逐渐加快，到 0 长鸣 2 秒后静音。
   自己重新编译后，最新 HEX 位于 Objects/目标名/目标名.hex。
   HEX 文件夹放的是本次已编译并校验的四份下载文件。

3. PZ-ISP 操作：
   USB 数据线连接板上左下 USB 转 TTL 接口，打开电源。
   使用实际检测到的 CH340 串口（用户截图为 COM9，换 USB 插口可能变化）。
   芯片类型选 STM32Fxxx Series；波特率可按厂家示例设 460800，连接失败再降低。
   下载前关闭串口助手，避免占用 COM 口。
   点击“打开文件”，第一次选 HEX/PRECHIN_C8_Zero.hex，再点“程序下载”。
   P4 保持 A9-UR、A10-UT 短接；厂家自动下载方式下 B0、B1 都接 GND。
   等待软件下载成功，再检查数码管现象。需要时按 RST 复位。

4. 精灵板硬件配置：
   PA0~PA7 对应 a、b、c、d、e、f、g、dp，共阴，高电平点亮。
   PB5、PB4、PB3 接 74HC138 位选；本程序固定选中一位，不作多位扫描。
   初始化释放 PB3、PB4 的 JTAG 功能，保留 PA13、PA14 的 SWD 调试。
   本程序使用内部 HSI 8 MHz；1 秒为软件设定，未作实物精密计时。
   LED 模块和数码管共用 PA0~PA7；显示时其他 LED 跟随变化属于共用信号。
   希望只观察数码管时，可先断电，拔掉 LED 模块旁 J11 黄色跳线，再上电。
   本实验不需要温度探头或红外接收头。

   新增蜂鸣模式使用 PB0 / TIM3_CH3 驱动板载无源蜂鸣器，约 2 kHz。
   下载 HEX/PRECHIN_C8_Countdown_Beep.hex，按 RST 开始。
   完整节奏、驱动连接和操作说明见“倒计时蜂鸣器说明.txt”。

5. 与原有工程的区别：
   Proteus/count.hex 使用 R6 仿真模型；原 BOARD_C8 使用 PB8~PB15 接 A6 共阳静态管。
   此目录的 PRECHIN_C8 固件专用于照片中的普中精灵共阴数码管。
   原有工程和原有 HEX 保留原样，修改精灵版请编辑本目录 main.c。

6. 验证范围：
   四个目标已重新编译：0 错误、0 警告。
   已检查 HEX 校验和、C8 Flash/RAM 范围、启动向量及工程内全部源码引用。
   尚未在实物上烧录；显示位置和实际运行结果请下载后确认。
   Logs/build_verification.json 与四个 .log 文件保留本次构建记录。

厂家资料：
https://blog.csdn.net/2501_92850798/article/details/149668892
https://blog.csdn.net/2501_92850798/article/details/150053218
