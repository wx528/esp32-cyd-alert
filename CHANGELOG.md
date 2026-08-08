# Changelog

All notable changes to this project will be documented in this file.

The format is based on [Keep a Changelog](https://keepachangelog.com/en/1.0.0/),
and this project adheres to [Semantic Versioning](https://semver.org/spec/v2.0.0.html).

## [0.1.0] - 2026-08-08

Initial release.

### Added

- Notification alert display on ESP32-2432S028 (CYD): fullscreen alert on arrival, auto-switch to reverse-chronological list after 5s
- Dual notification sources: USB serial (`NOTIFY:title:body:level`) and WiFi MQTT (JSON on `cyd/alert/notify`)
- Three alert levels (normal/warning/critical) with distinct colors and buzzer melodies
- Non-blocking buzzer driver on GPIO 27 (LEDC PWM, millis-scheduled)
- Phone captive portal for WiFi + MQTT configuration (`CYD-Alert-Setup` hotspot, verifies connectivity before saving to NVS)
- Touch + BOOT button to dismiss fullscreen alert early; BOOT hold 5s to wipe config
- WiFi failure resilience: re-enters captive portal after 30 consecutive connection failures
- Serial console remains responsive during captive portal (poll callback injected into portal loop)
- Pure logic in `lib/core/` with 35 host-side unit tests (notification, level config, list model, notify parser, display state, config validate)
- PC-side serial sender script (`scripts/send_notify.py`)

### Fixed

- `to_lower()` in `level_config.cpp` now null-terminates at end of copied string (was reading past source, causing `parse_level` to fail intermittently)
- Portal loop now services serial console so setup mode is debuggable over USB

[0.1.0]: https://github.com/wx528/esp32-cyd-alert/releases/tag/v0.1.0
