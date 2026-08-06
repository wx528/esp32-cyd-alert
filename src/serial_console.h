#pragma once
#include <Arduino.h>
#include "notification.h"

// Callbacks injected by main.cpp to avoid direct state coupling.
struct SerialHooks {
  void (*on_notify)(const Notification* n);  // new notification from serial
  void (*on_clear)();                         // clear all notifications
  void (*on_config_changed)();               // after SET: commands
  void (*on_reset_config)();                 // wipe NVS and reboot
};

void serial_console_begin(const SerialHooks& hooks);
void serial_console_poll();  // call in loop()
