# 开发板运行指导文件

## 1. 工程入口

工程目录：

```text
G:\STM32\LED_flow
```

主要代码文件：

| 文件 | 作用 |
| --- | --- |
| `Core/Src/main.c` | CubeMX 主程序框架，启动 TIM2 中断并调用应用任务 |
| `Core/Inc/app_config.h` | LED/按键有效电平、定时参数 |
| `Core/Src/app_led.c` | 8 个 LED 的 GPIO 映射和掩码显示 |
| `Core/Src/app_key.c` | 2 个按键的 10 ms 扫描与消抖 |
| `Core/Src/app_flow.c` | 4 种流水灯模式状态机 |
| `Core/Src/stm32f1xx_hal_msp.c` | TIM2 MSP 初始化，并在用户区保留 SWD 调试 |

## 2. 硬件连接

断电后连接扩展板：

| 扩展板 | 开发板 |
| --- | --- |
| `LED1` | `PE0` |
| `LED2` | `PE1` |
| `LED3` | `PE2` |
| `LED4` | `PE3` |
| `LED5` | `PE4` |
| `LED6` | `PE5` |
| `LED7` | `PE6` |
| `LED8` | `PE7` |
| `KEY_MODE` | `PB0` |
| `KEY_STEP` | `PB1` |
| `VCC` | `3V3` |
| `GND` | `GND` |

8 个 LED 必须按环状摆放。推荐 `D1` 放在 12 点方向，`D1 -> D8` 按顺时针编号。程序会按编号顺序流水，双灯模式会把 `D8` 和 `D1` 作为相邻灯处理。

## 3. 使用 STM32CubeIDE 编译下载

1. 打开 STM32CubeIDE。
2. 选择或导入工程 `G:\STM32\LED_flow`。
3. 打开 `LED_flow.ioc` 时，确认以下配置存在：
   - `PE0-PE7`：GPIO Output
   - `PB0/PB1`：GPIO Input，Pull-up
   - `TIM2`：Internal Clock，Prescaler=`7999`，Counter Period=`9`
   - `TIM2 global interrupt`：Enabled
   - `SYS`：建议为 `Serial Wire`
4. 保存并生成代码。
5. Build `Debug`。
6. 连接 ST-Link，执行 Run 或 Debug。

如果在 CubeIDE 中看不到 VSCode/Codex 新增或修改的文件：

1. 在 Project Explorer 中选中 `LED_flow` 工程根节点。
2. 按 `F5`，或右键工程选择 `Refresh`。
3. 确认工程位置：右键 `LED_flow` -> `Properties` -> `Resource` -> `Location`，应为 `G:\STM32\LED_flow`。
4. 如果 `Location` 不是 `G:\STM32\LED_flow`，说明 CubeIDE 打开的是另一个副本。请从 Project Explorer 中删除该工程，删除时不要勾选删除磁盘文件，然后通过 `File -> Import -> Existing Projects into Workspace` 重新导入 `G:\STM32\LED_flow`。
5. 刷新后应能看到：
   - `Core/Inc/app_config.h`
   - `Core/Inc/app_flow.h`
   - `Core/Inc/app_key.h`
   - `Core/Inc/app_led.h`
   - `Core/Src/app_flow.c`
   - `Core/Src/app_key.c`
   - `Core/Src/app_led.c`
   - 根目录下的 `HARDWARE_SOFTWARE_INTEGRATION_TEST_MANUAL.md` 和 `BOARD_OPERATION_GUIDE.md`

如果重新生成代码后发现下载调试异常，检查 `Core/Src/stm32f1xx_hal_msp.c` 的 `USER CODE BEGIN MspInit 1` 中是否仍有：

```c
__HAL_AFIO_REMAP_SWJ_NOJTAG();
```

这行代码用于关闭 JTAG 但保留 SWD，避免程序运行后 ST-Link 断开。

## 4. 使用 VSCode 编译

当前 `.vscode/tasks.json` 的默认任务是：

```text
Build Debug -> 在 Debug 目录执行 make -j8
```

因此第一次必须先由 STM32CubeIDE 生成 `Debug/Makefile`。生成后，可在 VSCode 中按 `Ctrl+Shift+B` 执行默认构建任务。

本次我也做了独立 GCC 验证，产物在：

```text
G:\STM32\LED_flow\.codex_build\LED_flow.elf
G:\STM32\LED_flow\.codex_build\LED_flow.hex
G:\STM32\LED_flow\.codex_build\LED_flow.bin
```

这些文件可用于临时烧录验证，但正式提交和课堂演示建议以 CubeIDE `Debug` 构建产物为准。

## 5. 板上操作方法

上电或复位后：

- 默认进入模式 1。
- 初始显示从 `D1` 开始。
- `KEY_MODE`：切换模式。
- `KEY_STEP`：仅在模式 3、模式 4 中手动前进一步。

模式顺序：

| 模式 | 显示 | 操作 |
| --- | --- | --- |
| 模式 1 | 单灯自动循环 | 每 1 秒移动一步 |
| 模式 2 | 双灯自动循环 | 每 0.5 秒移动一步 |
| 模式 3 | 单灯手动循环 | 每按一次 `KEY_STEP` 移动一步 |
| 模式 4 | 双灯手动循环 | 每按一次 `KEY_STEP` 移动一步 |

按 `KEY_MODE` 会按 `模式 1 -> 模式 2 -> 模式 3 -> 模式 4 -> 模式 1` 循环。每次切换模式都会从 `D1` 重新开始，便于观察和验收。

## 6. 修改参数的方法

### 6.1 修改 LED 有效电平

如果实物 LED 是低电平点亮，修改 `Core/Inc/app_config.h`：

```c
#define APP_LED_ACTIVE_STATE           GPIO_PIN_RESET
#define APP_LED_INACTIVE_STATE         GPIO_PIN_SET
```

### 6.2 修改按键有效电平

如果按键电路改为高电平按下，修改 `Core/Inc/app_config.h`：

```c
#define APP_KEY_PRESSED_STATE          GPIO_PIN_SET
```

同时需要在 CubeMX 中把按键 GPIO 改成下拉或外部下拉。

### 6.3 修改 LED 顺序

如果环状板实际编号方向和软件方向相反，修改 `Core/Src/app_led.c` 中的数组顺序：

```c
static const AppLedGpio_t app_led_gpios[APP_LED_COUNT] =
{
  {GPIOE, GPIO_PIN_0},
  {GPIOE, GPIO_PIN_1},
  ...
};
```

数组第 1 项就是 `D1`，第 8 项就是 `D8`。

### 6.4 修改自动模式时间

当前 `TIM2` 每 10 ms 中断一次：

```c
#define APP_FLOW_TICK_MS               10U
#define APP_FLOW_AUTO_SINGLE_TICKS     (1000U / APP_FLOW_TICK_MS)
#define APP_FLOW_AUTO_DOUBLE_TICKS     (500U / APP_FLOW_TICK_MS)
```

如果系统时钟从 HSI 8 MHz 改为 72 MHz，需要重新计算 `TIM2` 的 Prescaler 和 Period，保证中断周期仍为 10 ms。

## 7. 注意事项

- 业务代码没有使用 `HAL_Delay()` 做模式间隔。
- 自动间隔来自 `TIM2` 10 ms 中断。
- 不要把扩展板接到 `PA13/PA14`，这两个引脚用于 ST-Link SWD。
- 接线和下载都应先断电操作，确认无短路后再上电。
- 如果按键长按，程序只响应一次按下事件，不会自动连发。
