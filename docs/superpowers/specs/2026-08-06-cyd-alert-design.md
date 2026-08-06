# ESP32-CYD 通知提醒器设计文档

**日期**: 2026-08-06
**硬件**: ESP32-2432S028 (Cheap Yellow Display / CYD)
**参考项目**: `esp32-2432s028-list-display-scroll`、`esp32-cyd-llm-usage`

## 概述

在 ESP32-2432S028 (CYD) 板子上构建一个通知提醒器：接收来自 USB 串口和 WiFi (MQTT) 的通知，在屏幕上全屏展示新通知并按级别发出不同提示音，数秒后自动切换到按时间倒序排列的通知列表视图。支持手机配网页面配置 WiFi 和 MQTT 参数。

## 硬件

- 开发板：ESP32-2432S028 (CYD)
- 显示屏：ILI9341，240x320，SPI
- 触摸屏：XPT2046
- USB 转串口：CH340
- 声音硬件：**无源蜂鸣器**，接 GPIO 27 和 GND（用户自行外接）

### 引脚定义

| 功能 | GPIO | 来源 |
|------|------|------|
| TFT_MISO | 12 | 显示 |
| TFT_MOSI | 13 | 显示 |
| TFT_SCLK | 14 | 显示 |
| TFT_CS | 15 | 显示 |
| TFT_DC | 2 | 显示 |
| TFT_RST | 4 | 显示 |
| TFT_BL | 21 | 背光 |
| T_IRQ | 36 | 触摸 |
| T_CS | 33 | 触摸 |
| T_CLK | 25 | 触摸 |
| T_MOSI | 32 | 触摸 |
| T_MISO | 39 | 触摸 |
| BUZZER | 27 | 蜂鸣器 (LEDC PWM) |
| BOOT | 0 | 按钮 |

> 触摸屏引脚 (T_CS/T_CLK/T_MOSI/T_MISO/T_IRQ) 在代码中通过 XPT2046_Touchscreen 库构造函数配置，不在 `platformio.ini` build_flags 中定义。

## 架构

采用分层架构，与 `esp32-cyd-llm-usage` 一致：纯逻辑放 `lib/core/`（可在 PC 上 native 测试），硬件层放 `src/`。

### 文件结构

```
esp32-cyd-alert/
├── platformio.ini              # 两个 env: esp32-2432s028 + native
├── lib/core/src/
│   ├── notification.h          # Notification 结构体 + Level 枚举
│   ├── level_config.h/.cpp     # Level -> 颜色 + 蜂鸣器旋律映射
│   ├── notify_parser.h/.cpp    # 解析 JSON (MQTT) 和文本 (串口) -> Notification
│   ├── config_validate.h/.cpp  # 校验 WiFi/MQTT 配置字段
│   ├── display_state.h/.cpp    # 状态机: SETUP/LIST/FULLSCREEN_ALERT
│   └── list_model.h/.cpp       # 环形缓冲区, 时间倒序, 最多 20 条
├── src/
│   ├── main.cpp                # setup + loop 编排
│   ├── display.h/.cpp          # TFT_eSPI 渲染 (全屏 + 列表)
│   ├── buzzer.h/.cpp           # GPIO 27 LEDC PWM, 非阻塞旋律
│   ├── mqtt_client.h/.cpp      # PubSubClient: 连接/订阅/回调
│   ├── portal.h/.cpp           # 配网页面 (WiFi+MQTT 配置)
│   ├── config_store.h/.cpp     # NVS 读写
│   └── serial_console.h/.cpp   # USB 串口命令处理
├── test/
│   ├── test_notify_parser/
│   ├── test_config_validate/
│   ├── test_display_state/
│   └── test_list_model/
├── scripts/
│   ├── fix_spawn_cwd.py        # Windows 编译修复 (来自参考项目)
│   └── send_notify.py          # PC 端串口通知发送脚本
└── docs/superpowers/specs/
    └── 2026-08-06-cyd-alert-design.md
```

### 依赖库

- `bodmer/TFT_eSPI @ ^2.5.43` - 显示驱动
- `bblanchon/ArduinoJson @ ^7.3.0` - JSON 解析 (MQTT 消息)
- `https://github.com/PaulStoffregen/XPT2046_Touchscreen.git#v1.4` - 触摸驱动
- `pubsubclient/PubSubClient @ ^2.8` - MQTT 客户端
- ESP32 Arduino 核心内置: WebServer / DNSServer / Preferences / WiFi

## 通知模型

### 数据结构 (`notification.h`)

```cpp
enum class Level { Normal, Warning, Critical };

struct Notification {
    String title;
    String body;
    Level level;
    uint32_t timestamp;  // millis() 接收时刻
};
```

### 级别映射 (`level_config`)

| Level | 颜色 | 含义 |
|-------|------|------|
| Normal | 绿色 (0x07E0) | 普通通知 |
| Warning | 黄色 (0xFFE0) | 警告 |
| Critical | 红色 (0xF800) | 紧急 |

### 数据流

```
MQTT (JSON) ─┐
              ├─> notify_parser ─> Notification ─> list_model.addFront()
USB 串口    ─┘                                          │
                                                         ▼
                                              display_state: LIST -> FULLSCREEN_ALERT
                                                         │
                                            ┌────────────┼────────────┐
                                            ▼            ▼            ▼
                                         display     buzzer      (5 秒超时
                                         (全屏)      (级别旋律)   或 触摸/BOOT 消除)
                                                         │
                                                         ▼
                                              display_state: -> LIST
                                                         ▼
                                              display (列表视图)
```

1. 通知通过 MQTT (JSON) 或 USB 串口 (文本协议) 到达
2. `notify_parser` 解析为 `Notification` 结构体
3. `list_model` 插入环形缓冲区头部（最多 20 条，超出丢弃最旧）
4. `display_state` 从 `LIST` 转为 `FULLSCREEN_ALERT`
5. `display` 渲染全屏通知；`buzzer` 播放级别旋律
6. 5 秒后（或触摸/BOOT 消除）回到 `LIST`，`display` 渲染列表

两条输入路径（MQTT + 串口）都汇入同一管线 `notify_parser -> list_model -> display_state`，核心逻辑无需硬件即可测试。

## 显示状态机

### 状态

| 状态 | 说明 |
|------|------|
| `SETUP` | 配网模式，屏幕显示热点信息 |
| `LIST` | 通知列表（默认运行态） |
| `FULLSCREEN_ALERT` | 单条通知全屏展示 |

### 状态转换

```
SETUP ──(配置保存 + WiFi + MQTT 连接成功)──> LIST
LIST  ──(收到新通知)──────────────────────> FULLSCREEN_ALERT
FULLSCREEN_ALERT ──(5 秒超时)─────────────> LIST
FULLSCREEN_ALERT ──(触摸 / BOOT 按下)─────> LIST
FULLSCREEN_ALERT ──(收到更新的通知)───────> FULLSCREEN_ALERT (替换当前, 重置 5 秒计时)
```

> **全屏期间收到新通知**: 替换当前显示的通知，重置 5 秒计时器，重新播放对应级别的旋律。新通知同时插入列表头部。

### 全屏通知布局 (240x320 竖屏)

```
┌────────────────────────┐
│ ████ 级别条 ██████████  │  ← 彩色条 (绿/黄/红), 20px 高
├────────────────────────┤
│                        │
│   BUILD FAILED         │  ← 标题, font 4 (大号), 自动换行
│                        │
│   main branch build    │  ← 正文, font 2 (中号), 自动换行
│   #42 failed in CI     │
│                        │
├────────────────────────┤
│   Tap to dismiss       │  ← 提示, font 1, 灰色
└────────────────────────┘
```

### 列表视图布局 (240x320 竖屏)

```
┌────────────────────────┐
│ Notifications  ● WiFi  │  ← 标题栏 + 状态点 (绿=已连接, 红=断开)
├────────────────────────┤
│ ● Build Failed    2m   │  ← 级别色点 + 标题 + 时间差
│ ● Deploy OK       15m  │
│ ● Disk Space Low  1h   │
│ ● New Comment     3h   │
│ ...                    │  ← 最新在最上面, 约 8-9 行
└────────────────────────┘
```

时间差显示规则：`<60 秒` 显示 "Ns"，`<60 分` 显示 "Nm"，否则显示 "Nh"。

> **空列表**: 没有通知时列表区域居中显示 "等待通知..." 灰色提示文字。

## 蜂鸣器设计

通过 LEDC PWM 驱动 GPIO 27 上的无源蜂鸣器，**非阻塞**（基于 millis() 调度，不使用 delay()，保证 display/loop 持续运行）。

### 级别旋律

| 级别 | 模式 | 频率 | 时序 |
|------|------|------|------|
| Normal | 单声短鸣 | 1000 Hz | 响 150ms |
| Warning | 两声 | 1500 Hz | 响 150ms, 停 100ms, 响 150ms |
| Critical | 三声急促, 重复 3 组 | 2000 Hz | 响 100ms, 停 50ms x3, 组间停 300ms, 共 3 组 |

所有旋律播完自动停止。若提前消除（触摸/BOOT），蜂鸣器立即停止。

### 接口 (`buzzer.h`)

```cpp
void begin();                    // 初始化 GPIO 27 的 LEDC
void play(Level level);          // 开始播放级别旋律 (非阻塞)
void stop();                     // 立即静音
bool isPlaying();                // 旋律是否正在播放
void update();                   // 在 loop() 中调用, 推进旋律
```

### 旋律数据结构

```cpp
struct MelodyStep { uint16_t freqHz; uint16_t durationMs; };
const MelodyStep* getMelody(Level level, int& stepCount);
```

`level_config` 模块为每个级别定义旋律步骤数组。频率为 0 表示静音（间隔）。

## 通信协议

### MQTT (PubSubClient)

- 订阅可配置 topic（默认: `cyd/alert/notify`）
- QoS 1
- 消息格式: JSON

```json
{"title":"Build Failed","body":"main #42 failed","level":"critical"}
```

- `level` 可选，默认 `"normal"`。无效值 -> `normal`
- 无效 JSON -> 忽略（输出到串口日志）
- MQTT 消息和串口通知共用 `notify_parser`，JSON 解析逻辑在 `lib/core` 中可测试

### USB 串口 (115200, `\n` 结尾)

| 命令 | 作用 | 响应 |
|------|------|------|
| `NOTIFY:<title>:<body>:<level>` | 显示通知 (无效级别降级为 normal) | `OK:NOTIFY` |
| `NOTIFY:<title>:<body>` | 显示通知 (级别=normal) | `OK:NOTIFY` |
| `CLEAR` | 清空所有通知 | `OK:CLEAR` |
| `GET:CONFIG` | 查看配置 (敏感信息遮蔽) | 配置文本 |
| `SET:WIFI:<ssid>:<pass>` | 修改 WiFi | `OK:WIFI` |
| `SET:MQTT:<broker>:<port>` | 修改 MQTT broker | `OK:MQTT` |
| `SET:MQTTAUTH:<user>:<pass>` | 修改 MQTT 认证 | `OK:MQTTAUTH` |
| `SET:TOPIC:<topic>` | 修改订阅 topic | `OK:TOPIC` |
| `REBOOT` | 重启 | (重启) |
| `RESET:CONFIG` | 擦除配置并重启进入配网 | (重启) |

`<level>` 取值: `normal` / `warning` / `critical` (不区分大小写)。

### PC 端发送脚本 (`scripts/send_notify.py`)

```powershell
# 发送紧急通知
python scripts/send_notify.py "Build Failed" "main #42 failed" --level critical

# 发送普通通知
python scripts/send_notify.py "Deploy OK" "v1.2.3 shipped"

# 清空所有通知
python scripts/send_notify.py --clear

# 指定串口
python scripts/send_notify.py "Test" "hello" --port COM5
```

## 配网与配置

### NVS 存储 (`config_store`)

| 键 | 说明 | 默认值 |
|----|------|--------|
| `wifi_ssid` | WiFi SSID | (空) |
| `wifi_pass` | WiFi 密码 | (空) |
| `mqtt_broker` | MQTT broker 地址 | (空) |
| `mqtt_port` | MQTT 端口 | 1883 |
| `mqtt_user` | MQTT 用户名 (可选) | (空) |
| `mqtt_pass` | MQTT 密码 (可选) | (空) |
| `mqtt_topic` | 订阅 topic | `cyd/alert/notify` |

### 配网流程 (与 llm-usage 一致的模式)

1. 首次上电或配置被擦除 -> AP 模式，热点名 `CYD-Alert-Setup`（密码 `alertsetup`）
2. 手机连热点，自动弹出配置页（或手动开 `192.168.4.1`）
3. 配置表单（中文）：WiFi SSID/密码、MQTT broker/端口/用户名/密码/topic
4. 设备**先验证** WiFi 连接 + MQTT broker 连接，全部通过才写入 NVS
5. 保存后重启进入正常模式
6. 任何验证失败 -> 页面回显错误，不保存

### BOOT 按钮行为

- 短按 (<0.5 秒): 消除全屏通知（在 FULLSCREEN_ALERT 状态）/ LIST 状态无操作
- 长按 5 秒: 擦除配置，重启进入配网（松手取消，屏幕显示倒数）

### 触摸屏行为

- 点击: 消除全屏通知（在 FULLSCREEN_ALERT 状态）/ LIST 状态无操作

## 错误处理

| 场景 | 处理 |
|------|------|
| WiFi 断开 | 状态点变红 "WiFi LOST"，自动重连 |
| MQTT 断开 | 状态点变红 "MQTT LOST"，指数退避重连 (2s, 4s, 8s... 最大 60s) |
| WiFi/MQTT 断开时 | USB 串口仍可正常接收通知 |
| 无效 MQTT JSON | 忽略，输出到串口日志 |
| 无效串口命令 | 返回 `ERR:` 响应 |
| 无效级别值 | 降级为 `normal` |
| 通知超过 20 条 | 丢弃最旧的 |

## platformio.ini

```ini
[env:esp32-2432s028]
platform = espressif32@6.10.0
board = esp32dev
framework = arduino
monitor_speed = 115200
upload_speed = 921600
upload_port = COM5
monitor_port = COM5

lib_deps =
    bodmer/TFT_eSPI @ ^2.5.43
    bblanchon/ArduinoJson @ ^7.3.0
    https://github.com/PaulStoffregen/XPT2046_Touchscreen.git#v1.4
    pubsubclient/PubSubClient @ ^2.8

extra_scripts = pre:scripts/fix_spawn_cwd.py

build_flags =
    -DUSER_SETUP_LOADED=1
    -DILI9341_DRIVER=1
    -DTFT_WIDTH=240
    -DTFT_HEIGHT=320
    -DTFT_MISO=12
    -DTFT_MOSI=13
    -DTFT_SCLK=14
    -DTFT_CS=15
    -DTFT_DC=2
    -DTFT_RST=4
    -DTFT_BL=21
    -DLOAD_GLCD=1
    -DLOAD_FONT2=1
    -DLOAD_FONT4=1
    -DLOAD_FONT6=1
    -DLOAD_FONT7=1
    -DLOAD_FONT8=1
    -DLOAD_GFXFF=1
    -DSMOOTH_FONT=1
    -DSPI_FREQUENCY=40000000
    -DSPI_READ_FREQUENCY=20000000

[env:native]
platform = native
test_build_src = no
build_flags =
    -std=gnu++17
    -DUNIT_TEST
lib_deps =
    bblanchon/ArduinoJson @ ^7.3.0
```

## 烧录流程

这块板子自动下载电路不起作用（与参考项目一致）：

1. 按住 BOOT 按钮不松开
2. `.venv\Scripts\pio.exe run --target upload`
3. 看到 `Serial port COM5` 并打印 `Connecting.....` 时松开 BOOT
4. 等待 `[SUCCESS]`
5. 按一下 RST 让芯片进入正常运行模式

## MQTT Broker 搭建指引

用户尚无 MQTT broker，以下是快速搭建方法（写入 README）：

### Docker 方式 (推荐)

```bash
# 拉取并运行 Eclipse Mosquitto
docker run -d --name mosquitto -p 1883:1883 \
  -v mosquitto.conf:/mosquitto/config/mosquitto.conf \
  eclipse-mosquitto:2
```

`mosquitto.conf` 内容：
```
listener 1883
allow_anonymous true
```

### 测试发送

```bash
# 安装 mosquitto-clients
# 发送测试通知
mosquitto_pub -h <broker_ip> -t cyd/alert/notify \
  -m '{"title":"Test","body":"Hello from MQTT","level":"warning"}'
```

## 单元测试

纯逻辑（JSON 解析 / 串口命令解析 / 配置校验 / 状态机 / 列表模型）在主机上运行，无需硬件：

```powershell
.venv\Scripts\pio.exe test -e native   # 需要 g++ (scoop install mingw-winlibs)
```

### 测试范围

| 测试套件 | 覆盖 |
|----------|------|
| `test_notify_parser` | JSON 解析、串口命令解析、级别默认值、无效输入处理 |
| `test_config_validate` | WiFi/MQTT 字段校验、端口范围、空值检查 |
| `test_display_state` | 状态转换、超时、消除、SETUP -> LIST 流程 |
| `test_list_model` | 环形缓冲区、插入/溢出、时间倒序、清空 |

## 开发环境

- Python 环境用 uv 管理：`uv sync` 后 pio 在 `.venv\Scripts\pio.exe`
- 编译：`.venv\Scripts\pio.exe run -e esp32-2432s028`
- 单元测试：`.venv\Scripts\pio.exe test -e native`
- 串口工具：`.venv\Scripts\python.exe scripts\send_notify.py "Title" "Body"`
