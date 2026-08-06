# Agent Notes

ESP32-2432S028（CYD）通知提醒器。通过 USB 串口和 WiFi (MQTT) 接收通知，全屏展示+蜂鸣，数秒后切回列表。

## 环境与命令

- Python 环境用 uv 管理：`uv sync` 后 pio 在 `.venv\Scripts\pio.exe`
- 编译：`.venv\Scripts\pio.exe run -e esp32-2432s028`
- 主机端单元测试（纯逻辑，不烧硬件）：`.venv\Scripts\pio.exe test -e native`
  - 需要 g++（MinGW）。没有就 `scoop install mingw-winlibs`
- 串口发通知：`.venv\Scripts\python.exe scripts\send_notify.py "标题" "正文" --level critical`
- 清空通知：`.venv\Scripts\python.exe scripts\send_notify.py --clear`

## 烧录特别注意

这块板子自动下载电路不起作用，标准流程：

1. 先按住 BOOT 按钮不松开
2. 运行 `.venv\Scripts\pio.exe run --target upload`
3. 看到 `Serial port COM5` 并打印 `Connecting.....` 时松开 BOOT
4. 等待 `[SUCCESS]`
5. 上传成功后按一下 RST（EN）让芯片进入正常运行模式

## 配网流程

1. 首次上电（或配置被擦除）进入 Setup 模式，屏幕显示热点信息
2. 手机连热点 `CYD-Alert-Setup`（密码 `alertsetup`），打开 192.168.4.1
3. 填 WiFi、MQTT broker/端口/账号/topic，保存
4. 设备先验证 WiFi + MQTT 连接，通过才写入并重启

## 串口命令（115200，`\n` 结尾）

| 命令 | 作用 |
|---|---|
| `NOTIFY:<title>:<body>:<level>` | 显示通知 |
| `NOTIFY:<title>:<body>` | 显示通知 (normal) |
| `CLEAR` | 清空所有通知 |
| `GET:CONFIG` | 查看配置（敏感信息遮蔽） |
| `SET:WIFI:<ssid>:<pass>` | 改 WiFi |
| `SET:MQTT:<broker>:<port>` | 改 MQTT broker |
| `SET:MQTTAUTH:<user>:<pass>` | 改 MQTT 认证 |
| `SET:TOPIC:<topic>` | 改订阅 topic |
| `REBOOT` | 重启 |
| `RESET:CONFIG` | 擦除配置重启进 Setup |

## 屏幕交互

- 全屏通知期间点击屏幕或短按 BOOT：消除通知，停止蜂鸣，切回列表
- 长按 BOOT 5 秒：擦除配置重启进 Setup（松手取消）

## 目录说明

- `lib/core/`：纯逻辑，native 可测（notification/level_config/notify_parser/list_model/display_state/config_validate）
- `src/`：硬件层（display/buzzer/mqtt/portal/config_store/serial_console/main）
- `scripts/`：Windows 编译修复 + 串口发送脚本
