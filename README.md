# ESP32-CYD 通知提醒器

在 ESP32-2432S028（CYD）上构建的通知提醒器：接收 USB 串口和 WiFi (MQTT) 的通知，全屏展示新通知并按级别发出不同提示音，数秒后自动切换到时间倒序通知列表。

## 硬件

- 开发板：ESP32-2432S028 (CYD)
- 显示屏：ILI9341，240x320，SPI
- 触摸屏：XPT2046
- 蜂鸣器：无源蜂鸣器，接 GPIO 27 和 GND

## 功能

- 通知来源：USB 串口 + WiFi (MQTT)
- 通知结构：标题 + 正文 + 级别（普通/警告/紧急）
- 显示：新通知全屏展示 5 秒 -> 自动切回时间倒序列表
- 声音：三种级别不同旋律，非阻塞播放，自动停止
- 配网：手机连热点填表，验证 WiFi+MQTT 后存 NVS
- 交互：触摸/BOOT 按钮消除全屏通知

## 编译烧录

```powershell
uv sync
.venv\Scripts\pio.exe run -e esp32-2432s028
```

烧录（需手动进入下载模式）：

1. 按住 BOOT
2. `.venv\Scripts\pio.exe run --target upload`
3. 看到 `Connecting.....` 松开 BOOT
4. `[SUCCESS]` 后按一下 RST

## 发送通知

### USB 串口

```powershell
.venv\Scripts\python.exe scripts\send_notify.py "Build Failed" "main #42 failed" --level critical
.venv\Scripts\python.exe scripts\send_notify.py "Deploy OK" "v1.2.3 shipped"
.venv\Scripts\python.exe scripts\send_notify.py --clear
```

### MQTT

```bash
mosquitto_pub -h <broker_ip> -t cyd/alert/notify \
  -m '{"title":"Build Failed","body":"main #42 failed","level":"critical"}'
```

## MQTT Broker 搭建（Docker）

```bash
docker run -d --name mosquitto -p 1883:1883 \
  -v mosquitto.conf:/mosquitto/config/mosquitto.conf \
  eclipse-mosquitto:2
```

`mosquitto.conf`:
```
listener 1883
allow_anonymous true
```

## 单元测试

```powershell
.venv\Scripts\pio.exe test -e native
```

## 配网

1. 首次上电进入 Setup 模式，屏幕显示热点信息
2. 手机连 `CYD-Alert-Setup`（密码 `alertsetup`），打开 192.168.4.1
3. 填写 WiFi、MQTT broker/端口/账号/topic，保存
4. 设备验证通过后重启进入正常模式
