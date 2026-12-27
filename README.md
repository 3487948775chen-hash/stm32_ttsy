# STM32F103C8T6 外设实验集

基于铁头山羊 STM32 课程的 24 个实验与 1 个模板。各实验保留独立的 Keil 工程，便于对照外设初始化和主循环。建议从 [实验 21 的 PWM 回环](21_PWMMeasurement/user/main.c) 开始，沿着输出比较、输入捕获和串口报告追踪一次测量。

![Windows 验证窗口，显示主机回归、ARM 语法检查与链接结果](docs/verification.png)

上图是实际构建与测试窗口。图中的 1000 µs 和 20.00% 来自测试输入。当前验证未连接开发板。

## 最快复现

主机需要 Python 3.9+ 和支持 C11 的 GCC。请在仓库根目录运行。Linux 使用 `python3`，Windows 可将命令中的 `python3` 换成 `python`。

```sh
python3 tools/verify.py
```

脚本解析全部 `.uvprojx` 并逐个检查引用，然后编译运行 [C 测试](tests/pwm.c)。测试覆盖零周期、异常高电平时间、舍入、1 至 65535 的周期端点和 32 位毫秒计数回绕。运行测试无需 IDE 和设备。

### 交叉构建

需另备 `arm-none-eabi-gcc`、Newlib 和相应 Binutils。Ubuntu 可安装 `gcc-arm-none-eabi libnewlib-arm-none-eabi`。原项目内的 CMSIS 包面向 ArmCC，GNU 构建从外部提供 **CMSIS 5.9.0** 的 `cmsis_gcc.h`，脚本在编译前检查文件 SHA-256。已保存该头文件时直接传入其所在目录即可。

```sh
mkdir -p build/cmsis
curl -fsSL https://raw.githubusercontent.com/ARM-software/CMSIS_5/5.9.0/CMSIS/Core/Include/cmsis_gcc.h -o build/cmsis/cmsis_gcc.h
python3 tools/verify.py --cmsis build/cmsis
```

| 范围 | 检查内容 |
| --- | --- |
| 模板及 24 个实验 | 工程清单、文件引用、Cortex-M3 目标下的 `user/main.c` 语法 |
| [实验 21](21_PWMMeasurement) | 实际编译主程序、依赖的驱动与启动代码，链接 64 KiB Flash、20 KiB RAM 的镜像，核对初始栈、复位与 SysTick 向量 |
| [构建产物](gcc/pwm.ld) | 本地生成 `build/pwm.elf`、`build/pwm.bin`、`build/pwm.hex`，脚本不会烧录 |

原版工程使用 Keil MDK、Arm Compiler 5 和 STM32F1xx_DFP。打开各目录中的 `.uvprojx`，确认目标器件为 STM32F103C8，再使用 Rebuild。GNU 的启动文件仅用于实验 21，其他实验仍使用各自的原始启动文件。Keil 完整编译与实物测量待复验。

## PWM 回环及演示

```mermaid
flowchart LR
    A[TIM3 CH1 · PA6] -->|外部回环| B[PA8 · TIM1]
    B --> C[上升沿捕获周期]
    B --> D[下降沿捕获高电平]
    C --> E[有效性检查与定点换算]
    D --> E
    T[SysTick 超时] --> E
    E --> F[USART1 TX · PA9]
    U[主机测试向量] --> E
```

1. 先运行主机测试。检查 [换算代码](21_PWMMeasurement/user/pwm_sample.h)，把 1000 个计数、200 个高电平计数对应到 20.00%。
2. 如有匹配开发板，先核对引脚和时钟。该实验按外部 8 MHz 晶振、定时器时钟 72 MHz、预分频 71 配置。回环路径是 PA6 到 PA8。串口监视使用 PA9 发出的 115200、8N1 数据。
3. 理论周期为 1000 µs，占空比为 20%。观察实际串口结果并记录偏差。无有效脉冲时，程序会在单次 60 ms 捕获窗口结束后报告错误并重试。稳定高、稳定低都缺少完整边沿，无法单靠该回环测得占空比。
4. 若捕获失败，先检查是否收到上升沿和下降沿，再检查时钟。主循环每轮会额外等待约一秒。

## 实验导航

| 编号 | 阅读路径 |
| --- | --- |
| 00–02 | [模板](0_template)、[LED](1_blinky_LED)、[按键输入](2_key_LED) |
| 03–07 | [USART 初始化](3_USART_Init)、[发送](4_USART_Send)、[printf](5_USART_printf_test)、[轮询接收](6_USART_RX_test)、[串口库](7_USARTLibTest) |
| 08–11 | [硬件 I²C](8_I2CTest)、[软件 I²C](9_SoftwareI2CTest)、[驱动调用](10_MyLibTest)、[OLED](11_OLEDTest) |
| 12–16 | [按键轮询](12_ButtonTest)、[按键库](13_ButtonLibTest)、[SPI 存储](14_SPITest)、[串口中断](15_USART_IT_Test)、[双按键](16_DualButtonTest) |
| 17–21 | [时钟树](17_ClockTreeTest)、[定时器延时](18_UserDelay)、[呼吸灯](19_BreathingLight)、[测距](20_HCSR04Test)、[PWM 捕获](21_PWMMeasurement) |
| 22–24 | [规则组单通道](22_RegularSingleConv)、[定时器触发注入组](23_ADCTimerTriger)、[双通道注入组](24_MultiConv) |

## 翻新版本说明

- **本轮变更**　显式指定中容量 MCU，修正 TIM3 比较预装载配置，初始化时基结构体。捕获逻辑先同步上升沿，再检查成对边沿、过捕获和超时。移除浮点格式化依赖。新增 [GNU 构建](tools/verify.py) 和 [持续集成](.github/workflows/verify.yml)。
- **原始基线 `9fcdc22`**　课程工程及说明。当前工作树移除了原始字体安装文件、未使用的派生字库、IDE 个人配置及日志。原提交历史保留。

课程驱动包含铁头山羊署名。CMSIS、ST 标准外设库及其他第三方文件以各自许可和来源为准。本仓库未统一授权，课程代码、字体数据及部分上游许可仍需核实，请先确认再分发。建议 Topics 为 `stm32`、`stm32f103`、`embedded-c`、`pwm`、`keil` 和 `arm-none-eabi`。
