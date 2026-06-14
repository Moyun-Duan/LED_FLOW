# STM32 调试启用与工程检查说明

## 1. 当前工程检查结论

工程目录：`G:\STM32\LED_flow`

工程类型：STM32CubeIDE 工程，目标芯片为 `STM32F103VET6 / STM32F103VETx`，当前使用 `Debug` 构建配置。

本次检查结果：

| 项目 | 结论 |
| --- | --- |
| MCU 与宏定义 | `.ioc`、`.cproject`、编译参数均使用 `STM32F103VETx` / `STM32F103xE`，匹配 512 KB Flash 型号 |
| GPIO 配置 | `PE0-PE7` 配置为输出，`PB0/PB1` 配置为上拉输入，和应用层 LED/按键映射一致 |
| 定时器 | `TIM2` 内部时钟，PSC=`7999`，ARR=`9`，在 HSI 8 MHz 下产生 10 ms 更新中断 |
| 中断链路 | `TIM2_IRQHandler()` 调用 `HAL_TIM_IRQHandler()`，`HAL_TIM_PeriodElapsedCallback()` 转发到 `FlowApp_On10msTick()` |
| 调试接口 | `.ioc` 已启用 `SYS Serial Wire`，`stm32f1xx_hal_msp.c` 中调用 `__HAL_AFIO_REMAP_SWJ_NOJTAG()`，关闭 JTAG 但保留 SWD |
| 调试配置 | 根目录已有 `LED_flow.launch` 和 `LED_flow.cfg`，配置为 ST-LINK + SWD，下载目标为 `Debug/LED_flow.elf` |
| 编译验证 | 已用 `mingw32-make -B -C Debug SHELL=cmd.exe all -j8` 强制重编译通过 |
| 固件大小 | `text=8704, data=12, bss=1660, total=10376 bytes` |

需要注意的疏漏和风险：

1. 原 `.vscode/tasks.json` 使用 `make -j8`，当前 Windows 环境没有 `make` 命令；同时不显式指定 `all` 时，生成 makefile 可能误入清理目标。本次已改为 `mingw32-make SHELL=cmd.exe all -j8`。
2. `.vscode/c_cpp_properties.json` 中 `compilerPath` 是本机绝对路径。若换电脑开发，需要改为新电脑上的 `arm-none-eabi-gcc.exe` 路径，或确保 `arm-none-eabi-gcc` 已加入 PATH。
3. `LED_flow.launch` 里绑定了一个 ST-LINK 序列号：`1646040232124353354B4E00`。更换调试器后，需要在 CubeIDE 的 Debug Configurations 中取消序列号检查或重新选择当前 ST-LINK。
4. `Debug/` 和 `.codex_build/` 是构建产物目录，不是源码。交付或备份时建议只保留源码、`.ioc`、`.cproject`、`.project`、`.launch`、`.cfg` 和文档。
5. 当前系统时钟为 HSI 8 MHz。若后续在 CubeMX 中改为 72 MHz，必须同步重算 TIM2 的 Prescaler/Period，否则流水灯间隔会变化。
6. CubeIDE 生成的命令行 `clean` 使用 `rm -rf`。当前 Windows 终端没有 `rm` 时，`clean` 不会真正删除产物；正常 `all` 构建不受影响，清理建议在 CubeIDE 中执行 `Project -> Clean`，或使用带 Unix 工具的终端。

## 2. 硬件连接

### 2.1 ST-LINK 调试连接

使用 ST-LINK 下载和调试时，至少连接：

| ST-LINK | STM32F103VET6 |
| --- | --- |
| `SWDIO` | `PA13` |
| `SWCLK` | `PA14` |
| `GND` | `GND` |
| `3V3` 或 `VTref` | 目标板 `3.3V` 参考电压 |
| `NRST` | 可选，接 MCU 复位脚 |

注意：

- 不要把扩展板信号接到 `PA13/PA14`。
- 推荐接上 `NRST`，这样芯片进入异常状态时可使用硬件复位或 Connect under reset。
- 目标板必须独立供电或由 ST-LINK 供电，且 ST-LINK 与目标板必须共地。

### 2.2 当前扩展板信号

| 功能 | STM32 引脚 | 当前软件假设 |
| --- | --- | --- |
| `LED1` | `PE0` | 高电平点亮 |
| `LED2` | `PE1` | 高电平点亮 |
| `LED3` | `PE2` | 高电平点亮 |
| `LED4` | `PE3` | 高电平点亮 |
| `LED5` | `PE4` | 高电平点亮 |
| `LED6` | `PE5` | 高电平点亮 |
| `LED7` | `PE6` | 高电平点亮 |
| `LED8` | `PE7` | 高电平点亮 |
| `KEY_MODE` | `PB0` | 内部上拉，低电平按下 |
| `KEY_STEP` | `PB1` | 内部上拉，低电平按下 |

## 3. 在 CubeMX 中启用调试

如果需要重新生成工程，按下面步骤确认调试没有被关闭：

1. 打开 `LED_flow.ioc`。
2. 进入 `System Core -> SYS`。
3. 将 `Debug` 设置为 `Serial Wire`。
4. 确认引脚图中 `PA13` 为 `SYS_JTMS-SWDIO`，`PA14` 为 `SYS_JTCK-SWCLK`。
5. 不要把 `PA13/PA14` 分配给 GPIO、LED、按键或其他外设。
6. 生成代码后，检查 `Core/Src/stm32f1xx_hal_msp.c` 中存在：

```c
__HAL_AFIO_REMAP_SWJ_NOJTAG();
```

这行代码表示关闭 JTAG、保留 SWD。对 STM32F1 来说，这是常见配置：释放部分 JTAG 引脚，同时保留 ST-LINK 调试能力。

## 4. 使用 STM32CubeIDE 调试

### 4.1 导入工程

1. 打开 STM32CubeIDE。
2. 选择工作区。
3. 点击 `File -> Import -> Existing Projects into Workspace`。
4. 选择工程根目录：`G:\STM32\LED_flow`。
5. 勾选 `LED_flow`，点击 `Finish`。
6. 在 Project Explorer 中右键工程，选择 `Refresh`。

### 4.2 编译工程

1. 确认构建配置为 `Debug`。
2. 点击工具栏锤子图标，或右键工程选择 `Build Project`。
3. 成功后应生成：

```text
G:\STM32\LED_flow\Debug\LED_flow.elf
G:\STM32\LED_flow\Debug\LED_flow.hex
G:\STM32\LED_flow\Debug\LED_flow.bin
```

### 4.3 创建或检查调试配置

工程根目录已有 `LED_flow.launch`，通常可以直接使用。若需要重新创建：

1. 点击 `Run -> Debug Configurations...`。
2. 双击 `STM32 C/C++ Application`。
3. `Main` 页：
   - Project：`LED_flow`
   - C/C++ Application：`Debug/LED_flow.elf`
4. `Debugger` 页：
   - Debug probe：`ST-LINK`
   - Interface：`SWD`
   - Frequency：先用 `1000 kHz`，稳定后可提高
   - Reset mode：优先 `Software system reset`
   - 若连接失败，改用 `Connect under reset`
5. `Startup` 页：
   - 勾选 `Load image`
   - 勾选 `Set breakpoint at main`
   - 符号填 `main`
6. 点击 `Apply`，再点击 `Debug`。

### 4.4 调试操作

进入 Debug 透视图后：

- `Resume`：继续运行。
- `Suspend`：暂停 MCU。
- `Step Over`：单步跳过函数。
- `Step Into`：进入函数。
- `Variables`：查看局部变量。
- `Live Expressions`：观察全局变量或表达式。
- `Registers`：查看寄存器。
- `SFRs`：查看外设寄存器。

建议断点位置：

| 文件 | 位置 | 用途 |
| --- | --- | --- |
| `Core/Src/main.c` | `FlowApp_Init()` 后 | 验证初始化完成 |
| `Core/Src/main.c` | `HAL_TIM_PeriodElapsedCallback()` | 验证 TIM2 中断是否进入 |
| `Core/Src/app_flow.c` | `FlowApp_NextMode()` | 验证模式键 |
| `Core/Src/app_flow.c` | `FlowApp_StepForward()` | 验证自动或手动步进 |
| `Core/Src/app_key.c` | `AppKey_Scan10ms()` | 验证按键采样 |

## 5. 使用 VS Code 编译

当前已修正 `.vscode/tasks.json`，默认任务为：

```text
mingw32-make SHELL=cmd.exe all -j8
```

使用方法：

1. 确认系统 PATH 中能找到 `mingw32-make.exe` 和 `arm-none-eabi-gcc.exe`。
2. 在 VS Code 打开 `G:\STM32\LED_flow`。
3. 按 `Ctrl+Shift+B`。
4. 选择或直接运行默认任务 `Build Debug`。

也可以在终端手动执行：

```powershell
mingw32-make -C Debug SHELL=cmd.exe all -j8
```

强制全量重编译：

```powershell
mingw32-make -B -C Debug SHELL=cmd.exe all -j8
```

说明：

- `SHELL=cmd.exe` 用于让 makefile 中的 `echo` 等命令按 Windows shell 内建命令执行。
- 必须显式指定 `all`，不要只执行 `mingw32-make -C Debug -j8`。
- 不建议在普通 Windows 终端中直接执行 `mingw32-make -C Debug clean`，因为生成的 clean 命令依赖 `rm -rf`。

## 6. 使用 OpenOCD/GDB 调试

CubeIDE 已生成 OpenOCD 配置：`LED_flow.cfg`。

### 6.1 启动 OpenOCD

在安装了 STM32CubeIDE OpenOCD 的终端中执行：

```powershell
openocd -f LED_flow.cfg
```

成功后一般会监听：

```text
GDB port: 3333
```

### 6.2 连接 GDB

另开一个终端：

```powershell
arm-none-eabi-gdb Debug/LED_flow.elf
```

进入 GDB 后执行：

```gdb
target remote localhost:3333
monitor reset halt
load
break main
continue
```

### 6.3 常用 GDB 命令

```gdb
break FlowApp_NextMode
break FlowApp_StepForward
break HAL_TIM_PeriodElapsedCallback
continue
step
next
print app_flow_mode
print app_flow_index
monitor reset halt
quit
```

## 7. 常见问题

| 现象 | 处理 |
| --- | --- |
| CubeIDE 提示连接 ST-LINK 失败 | 检查 USB、驱动、电源、GND、SWDIO、SWCLK；降低 SWD Frequency 到 `1000 kHz` 或 `400 kHz` |
| 程序运行后无法再次连接 | 在 Debug Configurations 中启用 `Connect under reset`，并接好 `NRST` |
| 提示找不到 ST-LINK 序列号 | 在 Debugger 页重新选择当前 ST-LINK，或取消 serial number check |
| 断点不命中 | 确认正在下载 `Debug/LED_flow.elf`，并使用 Debug 配置而不是 Release |
| 变量显示 optimized out | 使用 Debug 构建，优化等级保持 `-O0` |
| 无法进入 TIM2 中断 | 检查 `HAL_TIM_Base_Start_IT(&htim2)` 是否执行成功，`TIM2_IRQn` 是否使能，`TIM2_IRQHandler()` 是否调用 `HAL_TIM_IRQHandler(&htim2)` |
| LED 不亮或反相 | 检查 LED 极性和 `APP_LED_ACTIVE_STATE` |
| 按键无响应 | 检查 PB0/PB1 是否上拉、按下是否接地、`APP_KEY_PRESSED_STATE` 是否为 `GPIO_PIN_RESET` |
| VS Code 构建失败：找不到编译器 | 把 GNU Arm Embedded 工具链或 STM32CubeIDE 自带 GNU Tools 的 `bin` 目录加入 PATH |
| VS Code IntelliSense 报错 | 修改 `.vscode/c_cpp_properties.json` 中的 `compilerPath` 为本机实际 `arm-none-eabi-gcc.exe` 路径 |

## 8. 推荐调试流程

1. 断电检查扩展板接线。
2. 连接 ST-LINK：`SWDIO`、`SWCLK`、`GND`、`VTref/3V3`，推荐加 `NRST`。
3. 在 CubeIDE 中 Build `Debug`。
4. 打开 Debug Configurations，确认目标文件为 `Debug/LED_flow.elf`。
5. 设置 SWD 频率为 `1000 kHz`。
6. 第一次调试先勾选 `Set breakpoint at main`。
7. 点击 `Debug` 下载并停在 `main()`。
8. 单步到 `FlowApp_Init()` 和 `HAL_TIM_Base_Start_IT(&htim2)`。
9. 继续运行，观察 LED 默认从 `D1` 开始。
10. 若要验证按键，在 `FlowApp_NextMode()` 和 `FlowApp_StepForward()` 下断点。
11. 若要验证定时器，在 `HAL_TIM_PeriodElapsedCallback()` 下断点，但不要长期停在中断里，避免影响实时行为。

## 9. 交付检查清单

提交或演示前建议确认：

- `LED_flow.ioc` 中 `SYS Debug = Serial Wire`。
- `PE0-PE7`、`PB0/PB1` 配置和实物接线一致。
- `TIM2` 为 10 ms 周期更新中断。
- `Debug/LED_flow.elf` 可重新生成。
- CubeIDE Debug 能停在 `main()`。
- 更换电脑或 ST-LINK 后已更新 `compilerPath` 和 ST-LINK 序列号。
- 板上 4 种模式全部通过手工测试。
