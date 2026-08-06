#pragma once
#include <Arduino.h>
#include <PubSubClient.h>
#include <WiFiClient.h>
#include "config_validate.h"
#include "notification.h"

struct MqttHooks {
  void (*on_notify)(const Notification* n);
};

void mqtt_begin(const DeviceConfig* cfg, const MqttHooks& hooks);
void mqtt_update();   // call in loop() - handles reconnect + mqtt.loop()
bool mqtt_connected();
void mqtt_reconnect();  // force immediate reconnect attempt
