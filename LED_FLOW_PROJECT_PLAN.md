# STM32 流水灯项目实施方案

## 1. 项目目标

在现有 STM32CubeIDE 工程 `LED_flow` 基础上，实现一个面向“指南者”STM32F103VET6 开发板的流水灯扩展板项目。扩展板包含 8 个 LED 和 2 个按键，软件实现 4 种流水灯模式，且自动轮动间隔必须由硬件定时器中断产生，禁止使用空循环延时、`HAL_Delay()` 或 SysTick 滴答定时作为业务节拍。

当前工程识别结果：

- MCU：`STM32F103VETx`
- 封装：`LQFP100`
- 工程类型：STM32CubeIDE，已包含 `.ioc`、`Core`、`Drivers`、`.vscode`
- 当前 `.ioc`：尚未配置 GPIO 用户引脚，当前系统时钟为 HSI 8 MHz
- VSCode：已有 `c_cpp_properties.json` 和 `tasks.json`，构建任务指向 `${workspaceFolder}/Debug` 下的 `make`

## 2. 需求拆解

### 2.1 硬件需求

- 基于指南者 STM32F103VET6 开发板制作一个流水灯扩展板。
- 扩展板包含：
  - 8 个 LED 发光管，编号 `D1` 至 `D8`
  - 2 个按键，编号 `KEY_MODE` 和 `KEY_STEP`
- 扩展板布局应便于观察和操作：
  - 8 个 LED 环状摆放，丝印编号清晰
  - 建议以 `D1` 为起点，按顺时针方向依次标注 `D1` 至 `D8`
  - 2 个按键集中放置并标注功能
  - 接口顺序清晰，建议使用 2.54 mm 排针或排母连接开发板

### 2.2 软件需求

实现 4 种模式：

| 模式 | 点亮数量 | 轮动方式 | 时间/触发 |
| --- | --- | --- | --- |
| 模式 1 | 1 个 LED | 循环轮动 | 自动，间隔 1 秒 |
| 模式 2 | 2 个 LED | 循环轮动 | 自动，间隔 0.5 秒 |
| 模式 3 | 1 个 LED | 循环轮动 | 手动，按一次 `KEY_STEP` 前进一步 |
| 模式 4 | 2 个 LED | 循环轮动 | 手动，按一次 `KEY_STEP` 前进一步 |

按键功能：

- `KEY_MODE`：模式设定，按一次切换到下一模式，顺序为 `1 -> 2 -> 3 -> 4 -> 1`
- `KEY_STEP`：手动控制，仅在模式 3 和模式 4 中有效

模式行为约定：

- 上电默认进入模式 1，从 `D1` 开始显示。
- 切换模式后立即从 `D1` 重新开始显示，便于验收和观察。
- 模式 2 和模式 4 点亮两个相邻 LED，例如 `D1+D2`、`D2+D3`，到末尾时 `D8+D1` 环绕。
- 按键采用消抖处理，只响应稳定按下事件，不重复触发抖动边沿。

## 3. 硬件方案

### 3.1 推荐引脚分配

当前 `.ioc` 没有占用用户 GPIO。为保证布线和软件映射清晰，建议使用同一 GPIO 端口的连续 8 个引脚驱动 LED，两个独立 GPIO 引脚读取按键。

| 信号 | 推荐 MCU 引脚 | 方向 | 有效电平 | 说明 |
| --- | --- | --- | --- | --- |
| `LED1` | `PE0` | 输出 | 高电平点亮 | 对应扩展板 `D1` |
| `LED2` | `PE1` | 输出 | 高电平点亮 | 对应扩展板 `D2` |
| `LED3` | `PE2` | 输出 | 高电平点亮 | 对应扩展板 `D3` |
| `LED4` | `PE3` | 输出 | 高电平点亮 | 对应扩展板 `D4` |
| `LED5` | `PE4` | 输出 | 高电平点亮 | 对应扩展板 `D5` |
| `LED6` | `PE5` | 输出 | 高电平点亮 | 对应扩展板 `D6` |
| `LED7` | `PE6` | 输出 | 高电平点亮 | 对应扩展板 `D7` |
| `LED8` | `PE7` | 输出 | 高电平点亮 | 对应扩展板 `D8` |
| `KEY_MODE` | `PB0` | 输入上拉 | 低电平按下 | 模式切换键 |
| `KEY_STEP` | `PB1` | 输入上拉 | 低电平按下 | 手动步进键 |

审批时需要确认：

- 指南者开发板扩展排针是否方便引出 `PE0` 至 `PE7`、`PB0`、`PB1`、`3V3` 和 `GND`。
- 如果实物排针不方便使用上述引脚，后续执行时只需调整 `app_config.h` 和 `.ioc` 引脚映射，业务逻辑不变。
- 调试下载建议在 `.ioc` 中开启 `SYS -> Serial Wire`，并避免占用 `PA13`、`PA14`。

### 3.2 LED 电路

推荐每路 LED 采用 GPIO 源电流驱动：

```text
MCU GPIO ---- 限流电阻 ---- LED 正极
LED 负极 ---- GND
```

建议参数：

- 限流电阻：`330R` 至 `1k`
- 推荐初值：`470R`
- LED 工作电流按 3.3 V 供电估算，优先保证 MCU GPIO 总电流安全。
- 本项目最多同时点亮 2 个 LED，GPIO 驱动压力较小。

### 3.3 按键电路

推荐按键低电平有效：

```text
MCU GPIO ---- 按键 ---- GND
MCU GPIO 使用内部上拉
```

可选增强：

- 每个按键并联 `100 nF` 小电容做硬件辅助消抖。
- 如现场干扰较大，可增加外部 `10k` 上拉电阻。
- 软件仍保留定时消抖，硬件电容不是必须项。

### 3.4 扩展板接口建议

建议使用 2x6 排针，满足 8 路 LED、2 路按键、电源和地：

| 排针脚位 | 信号 | 排针脚位 | 信号 |
| --- | --- | --- | --- |
| 1 | `3V3` | 2 | `GND` |
| 3 | `LED1` | 4 | `LED2` |
| 5 | `LED3` | 6 | `LED4` |
| 7 | `LED5` | 8 | `LED6` |
| 9 | `LED7` | 10 | `LED8` |
| 11 | `KEY_MODE` | 12 | `KEY_STEP` |

布局建议：

- LED 环状摆放，建议 `D1` 放在 12 点方向或靠近定位丝印的位置。
- `D1` 至 `D8` 建议按顺时针方向依次排列，软件流水顺序为 `D1 -> D2 -> ... -> D8 -> D1`。
- `KEY_MODE` 和 `KEY_STEP` 放在 LED 下方或右侧，避免误触。
- 排针旁标注 `3V3`、`GND` 和方向定位点。
- 限流电阻靠近 LED 放置，信号走线尽量整齐。

## 4. 软件架构方案

### 4.1 模块划分

计划新增独立应用层模块，减少对 CubeMX 生成代码的直接侵入。

| 文件 | 职责 |
| --- | --- |
| `Core/Inc/app_config.h` | LED 数量、引脚、有效电平、按键参数、模式时间参数 |
| `Core/Inc/app_led.h` / `Core/Src/app_led.c` | LED 初始化后的显示抽象，支持单灯和双灯显示 |
| `Core/Inc/app_key.h` / `Core/Src/app_key.c` | 按键扫描、消抖、按下事件输出 |
| `Core/Inc/app_flow.h` / `Core/Src/app_flow.c` | 4 种模式状态机、自动/手动轮动逻辑 |
| `Core/Src/main.c` | 保留 CubeMX 框架，只调用应用初始化和任务函数 |

CubeMX 生成区只在 `USER CODE BEGIN/END` 内添加调用，降低后续重新生成代码时的损坏风险。

### 4.2 定时器方案

使用硬件通用定时器 `TIM2` 产生 10 ms 周期中断，作为整个应用的唯一业务时间基准。

在当前 HSI 8 MHz 时钟下，推荐配置：

```text
TIM2 输入时钟 = 8 MHz
Prescaler = 7999
Counter Period = 9
更新中断周期 = 8 MHz / (7999 + 1) / (9 + 1) = 100 Hz = 10 ms
```

应用换算：

- 模式 1：`100` 个 10 ms tick = 1 秒
- 模式 2：`50` 个 10 ms tick = 0.5 秒
- 按键消抖：建议 `2` 至 `3` 个 10 ms tick，即 20 至 30 ms

中断处理原则：

- `TIM2_IRQHandler()` 调用 HAL 定时器中断处理。
- 在 `HAL_TIM_PeriodElapsedCallback()` 中判断 `TIM2`，调用应用层 `FlowApp_On10msTick()`。
- 中断内只做轻量计数、按键采样和事件置位，不做阻塞等待。
- 主循环调用 `FlowApp_Task()`，处理模式切换、LED 刷新等逻辑。

### 4.3 状态机设计

核心状态：

```c
typedef enum
{
    FLOW_MODE_AUTO_SINGLE = 0,
    FLOW_MODE_AUTO_DOUBLE,
    FLOW_MODE_MANUAL_SINGLE,
    FLOW_MODE_MANUAL_DOUBLE,
} FlowMode_t;
```

运行变量：

- `current_mode`：当前模式
- `current_index`：当前流水位置，范围 `0..7`
- `auto_tick_count`：自动模式计数器
- `key_mode_event`：模式键按下事件
- `key_step_event`：手动键按下事件

处理规则：

- `KEY_MODE` 事件：
  - 模式加一并环绕
  - `current_index` 清零
  - 清空自动计数器
  - 立即刷新 LED
- 自动模式：
  - 每 10 ms 累计 tick
  - 达到当前模式间隔后 `current_index++`
  - 刷新 LED
- 手动模式：
  - 不使用自动步进
  - 收到 `KEY_STEP` 事件后 `current_index++`
  - 刷新 LED

### 4.4 LED 显示算法

单灯模式：

```text
index = 0 -> D1
index = 1 -> D2
...
index = 7 -> D8
index = 8 -> D1
```

双灯模式：

```text
index = 0 -> D1 + D2
index = 1 -> D2 + D3
...
index = 6 -> D7 + D8
index = 7 -> D8 + D1
```

LED 驱动层只接收一个 8 bit 掩码：

- `0x01`：点亮 D1
- `0x03`：点亮 D1 和 D2
- `0x80 | 0x01`：点亮 D8 和 D1

这样可以把业务状态机和具体 GPIO 引脚隔离。

## 5. CubeMX / `.ioc` 修改计划

待审批后执行以下配置：

1. 开启调试接口：
   - `SYS -> Debug -> Serial Wire`
2. 配置 LED GPIO：
   - `PE0` 至 `PE7`
   - 模式：`GPIO_Output`
   - 输出类型：`Push-Pull`
   - 上下拉：`No pull-up and no pull-down`
   - 初始电平：低电平，确保上电 LED 默认熄灭
3. 配置按键 GPIO：
   - `PB0`、`PB1`
   - 模式：`GPIO_Input`
   - 上下拉：`Pull-up`
4. 配置 `TIM2`：
   - Clock Source：`Internal Clock`
   - Prescaler：`7999`
   - Counter Period：`9`
   - 使能 `TIM2 global interrupt`
5. 保持时钟方案：
   - 当前方案使用 HSI 8 MHz 即可满足本项目
   - 如后续需要 72 MHz 系统时钟，需同步重算定时器分频参数

## 6. 代码修改计划

### 6.1 新增文件

```text
Core/Inc/app_config.h
Core/Inc/app_led.h
Core/Src/app_led.c
Core/Inc/app_key.h
Core/Src/app_key.c
Core/Inc/app_flow.h
Core/Src/app_flow.c
```

### 6.2 修改 `main.c`

计划只在 CubeMX 用户代码区添加：

- include 应用头文件
- `FlowApp_Init()`
- `HAL_TIM_Base_Start_IT(&htim2)`
- 主循环中调用 `FlowApp_Task()`
- 实现 `HAL_TIM_PeriodElapsedCallback()` 并转发 `TIM2` 10 ms tick

不在主循环中使用延时函数。

### 6.3 修改 `main.h`

如果 CubeMX 未自动生成清晰的引脚宏，则在用户区保留项目级引脚宏或统一放入 `app_config.h`。优先使用 CubeMX 生成的 `LEDx_Pin`、`LEDx_GPIO_Port` 宏。

### 6.4 修改 `.vscode`

当前 `.vscode/tasks.json` 假设存在 `Debug/Makefile`。如果审批后需要完善 VSCode 体验，建议增加说明或补充任务：

- `Build Debug`：调用 `Debug` 目录下 `make`
- `Clean Debug`：调用 `make clean`

如果工程尚未由 STM32CubeIDE 生成 `Debug` 构建目录，需要先在 CubeIDE 中执行一次 Build。

## 7. 实现流程

### 阶段 1：审批确认

需要你确认以下内容：

- 是否采用推荐引脚 `PE0-PE7`、`PB0`、`PB1`
- LED 是否采用高电平点亮
- 按键是否采用低电平按下
- 是否允许我修改 `.ioc`、`main.c`、`main.h` 并新增应用层 `.c/.h` 文件

### 阶段 2：CubeMX 配置

审批后执行：

1. 修改 `.ioc` 中 GPIO、TIM2、NVIC、SYS Debug 配置。
2. 如需要，使用 STM32CubeIDE/CubeMX 重新生成初始化代码。
3. 确认生成代码仍保留用户区内容。

### 阶段 3：应用代码实现

1. 新增 LED 驱动抽象。
2. 新增按键消抖模块。
3. 新增流水灯状态机。
4. 在 `main.c` 中接入初始化、主循环任务和 TIM2 回调。
5. 检查无 `HAL_Delay()`、空循环延时、SysTick 业务定时。

### 阶段 4：编译验证

1. 使用 STM32CubeIDE 或 VSCode Build 任务编译。
2. 解决编译告警和链接问题。
3. 确认新增模块被工程正确编译。

### 阶段 5：硬件联调

1. 断电连接扩展板。
2. 检查 `3V3` 和 `GND` 极性。
3. 下载程序。
4. 观察上电默认模式 1，确认 D1 开始每 1 秒移动。
5. 按 `KEY_MODE` 依次检查 4 种模式。
6. 在模式 3、模式 4 中按 `KEY_STEP`，确认每次只前进一步。
7. 长按或快速按键时检查消抖效果。

## 8. 验收标准

软件验收：

- 上电默认模式 1，单 LED 以 1 秒间隔循环。
- 按 `KEY_MODE` 后进入模式 2，两个相邻 LED 以 0.5 秒间隔循环。
- 再按 `KEY_MODE` 后进入模式 3，单 LED 不自动移动，按 `KEY_STEP` 前进一步。
- 再按 `KEY_MODE` 后进入模式 4，两个相邻 LED 不自动移动，按 `KEY_STEP` 前进一步。
- 再按 `KEY_MODE` 回到模式 1。
- 自动间隔由 `TIM2` 中断 tick 实现。
- 业务代码中不出现用于时间间隔的 `HAL_Delay()`、空循环延时或 SysTick 轮询。

硬件验收：

- 8 个 LED 编号和显示方向与软件一致。
- 两个按键功能清晰，消抖后无明显误触发。
- 扩展板连接稳定，供电和地线可靠。
- LED 亮度均匀，无异常发热。

## 9. 风险与应对

| 风险 | 影响 | 应对 |
| --- | --- | --- |
| 推荐 GPIO 与开发板排针不匹配 | 无法直接接线 | 审批阶段确认引脚；软件集中配置，便于调整 |
| LED 实物为低电平点亮 | 显示逻辑反相 | 在 `app_config.h` 设置 LED 有效电平宏 |
| 按键接法与方案相反 | 按键事件异常 | 在 `app_config.h` 设置按键有效电平宏 |
| CubeMX 重新生成覆盖代码 | 用户代码丢失 | 只在 `USER CODE` 区添加接入代码，业务放独立文件 |
| VSCode 构建目录不存在 | VSCode Build 失败 | 先用 STM32CubeIDE 生成 `Debug/Makefile` |
| 使用 HSE/72MHz 后定时不准 | 模式间隔错误 | 根据实际 TIM2 输入时钟重新计算 PSC/ARR |

## 10. 交付物

审批通过后预计交付：

- 已配置 GPIO、TIM2、NVIC、Serial Wire 的 `.ioc`
- 可编译的 STM32CubeIDE 工程代码
- 独立应用层源码：
  - LED 驱动
  - 按键消抖
  - 流水灯状态机
- 必要的 VSCode 构建配置补充
- 联调说明和验收记录

## 11. 待审批事项

请确认以下方案项：

1. 是否采用推荐硬件引脚：`PE0-PE7` 驱动 8 个 LED，`PB0/PB1` 读取 2 个按键。
2. 是否采用 LED 高电平点亮、按键低电平按下。
3. 是否允许启用 `TIM2` 作为 10 ms 硬件定时中断。
4. 是否允许启用 `SYS Serial Wire` 以保留 ST-Link 调试下载能力。
5. 是否同意我按本方案修改 `.ioc`、新增应用模块并接入 `main.c`。
