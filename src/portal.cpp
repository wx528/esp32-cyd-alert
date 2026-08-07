#include "portal.h"
#include <WiFi.h>
#include <WebServer.h>
#include <DNSServer.h>
#include <PubSubClient.h>
#include <WiFiClient.h>
#include "config_store.h"

static WebServer* s_server = nullptr;
static DNSServer* s_dns = nullptr;
static volatile bool s_done = false;
static DeviceConfig s_cfg;

static String html_escape(const String& s) {
  String out;
  out.reserve(s.length());
  for (size_t i = 0; i < s.length(); i++) {
    switch (s[i]) {
      case '&': out += "&amp;"; break;
      case '<': out += "&lt;"; break;
      case '>': out += "&gt;"; break;
      case '"': out += "&quot;"; break;
      default: out += s[i];
    }
  }
  return out;
}

static String scan_ssid_options() {
  int n = WiFi.scanNetworks();
  String opts;
  for (int i = 0; i < n; i++) {
    opts += "<option value=\"" + html_escape(WiFi.SSID(i)) + "\">";
  }
  WiFi.scanDelete();
  return opts;
}

static const char* PAGE_HEAD = R"HTML(<!DOCTYPE html><html lang="zh-CN"><head>
<meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1">
<title>通知提醒器配置</title>
<style>
body{font-family:system-ui,sans-serif;max-width:420px;margin:24px auto;padding:0 16px;background:#f5f5f5;color:#222}
h1{font-size:20px}
label{display:block;margin:14px 0 4px;font-weight:600}
input{width:100%;padding:10px;border:1px solid #ccc;border-radius:6px;box-sizing:border-box;font-size:15px}
button{width:100%;margin-top:20px;padding:12px;background:#0078d4;color:#fff;border:0;border-radius:6px;font-size:16px}
.err{background:#fde7e9;color:#a80000;padding:10px;border-radius:6px;margin-top:14px}
.note{color:#666;font-size:13px;margin-top:6px}
</style></head><body><h1>通知提醒器配置</h1>)HTML";

static void send_form(const String& err) {
  String html = PAGE_HEAD;
  if (err.length()) html += "<div class='err'>" + err + "</div>";
  html += "<form method=\"POST\" action=\"/save\">\n";
  html += "<label>WiFi 名称</label>\n";
  html += "<input name=\"ssid\" list=\"ssids\" required autocomplete=\"off\">\n";
  html += "<datalist id=\"ssids\">" + scan_ssid_options() + "</datalist>\n";
  html += R"HTML(<label>WiFi 密码（开放网络可留空）</label><input name="pass" type="password">
<label>MQTT Broker 地址</label><input name="broker" placeholder="192.168.1.100" required>
<label>MQTT 端口（默认 1883）</label><input name="port" type="number" value="1883" min="1" max="65535">
<label>MQTT 用户名（可留空）</label><input name="muser">
<label>MQTT 密码（可留空）</label><input name="mpass" type="password">
<label>订阅 Topic</label><input name="topic" value="cyd/alert/notify">
<button type="submit">保存并连接</button>
<div class="note">保存时会先验证 WiFi 和 MQTT 连接，全部通过才会写入设备。</div>
</form></body></html>)HTML";
  s_server->send(200, "text/html", html);
}

static void handle_root() { send_form(""); }

// Verify WiFi + MQTT connection. Returns error string (empty = success).
static String verify_config(const DeviceConfig& cfg) {
  WiFi.begin(cfg.ssid, cfg.password);
  uint32_t start = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - start < 15000) delay(250);
  if (WiFi.status() != WL_CONNECTED) {
    return "无法连接 WiFi，请检查名称和密码";
  }
  // Verify MQTT
  WiFiClient client;
  PubSubClient mqtt(client);
  mqtt.setServer(cfg.mqtt_broker, (int)cfg.mqtt_port);
  if (cfg.mqtt_user[0] != '\0') {
    if (!mqtt.connect("cyd-alert-verify", cfg.mqtt_user, cfg.mqtt_pass)) {
      return "无法连接 MQTT 服务器，请检查地址/端口/账号密码";
    }
  } else {
    if (!mqtt.connect("cyd-alert-verify")) {
      return "无法连接 MQTT 服务器，请检查地址和端口";
    }
  }
  mqtt.disconnect();
  return "";
}

static void handle_save() {
  DeviceConfig c = {};
  config_store_load(&c);  // preserve any existing fields not in form
  strncpy(c.ssid, s_server->arg("ssid").c_str(), sizeof(c.ssid) - 1);
  c.ssid[sizeof(c.ssid) - 1] = '\0';
  strncpy(c.password, s_server->arg("pass").c_str(), sizeof(c.password) - 1);
  c.password[sizeof(c.password) - 1] = '\0';
  strncpy(c.mqtt_broker, s_server->arg("broker").c_str(), sizeof(c.mqtt_broker) - 1);
  c.mqtt_broker[sizeof(c.mqtt_broker) - 1] = '\0';
  c.mqtt_port = s_server->arg("port").toInt();
  if (c.mqtt_port <= 0) c.mqtt_port = 1883;
  strncpy(c.mqtt_user, s_server->arg("muser").c_str(), sizeof(c.mqtt_user) - 1);
  c.mqtt_user[sizeof(c.mqtt_user) - 1] = '\0';
  strncpy(c.mqtt_pass, s_server->arg("mpass").c_str(), sizeof(c.mqtt_pass) - 1);
  c.mqtt_pass[sizeof(c.mqtt_pass) - 1] = '\0';
  strncpy(c.mqtt_topic, s_server->arg("topic").c_str(), sizeof(c.mqtt_topic) - 1);
  c.mqtt_topic[sizeof(c.mqtt_topic) - 1] = '\0';

  ConfigError verr = validate_config(&c);
  if (verr != CFG_OK) {
    const char* msg = verr == CFG_ERR_NO_SSID ? "请填写 WiFi 名称"
                    : verr == CFG_ERR_NO_BROKER ? "请填写 MQTT Broker 地址"
                    : "MQTT 端口需在 1-65535 之间";
    send_form(msg);
    return;
  }

  String err = verify_config(c);
  if (err.length()) { send_form(err); return; }

  s_cfg = c;
  s_done = true;
  s_server->send(200, "text/html",
    "<!DOCTYPE html><html lang='zh-CN'><head><meta charset='utf-8'>"
    "<meta name='viewport' content='width=device-width,initial-scale=1'></head>"
    "<body style='font-family:system-ui;max-width:420px;margin:40px auto;padding:0 16px'>"
    "<h2>配置成功</h2><p>设备即将重启，本热点会自动关闭。</p></body></html>");
}

static void handle_captive() {
  s_server->sendHeader("Location", "http://192.168.4.1/", true);
  s_server->send(302, "text/plain", "");
}

PortalResult portal_run(const char* ap_name, const char* ap_pass, uint32_t timeout_ms, PortalPollFn poll) {
  PortalResult result;
  result.submitted = false;
  s_done = false;

  WiFi.mode(WIFI_AP_STA);
  WiFi.softAP(ap_name, ap_pass);
  IPAddress apIP(192, 168, 4, 1);
  WiFi.softAPConfig(apIP, apIP, IPAddress(255, 255, 255, 0));

  s_dns = new DNSServer();
  s_dns->start(53, "*", apIP);

  s_server = new WebServer(80);
  s_server->on("/", HTTP_GET, handle_root);
  s_server->on("/save", HTTP_POST, handle_save);
  s_server->on("/generate_204", HTTP_GET, handle_captive);
  s_server->on("/hotspot-detect.html", HTTP_GET, handle_captive);
  s_server->on("/ncsi.txt", HTTP_GET, handle_captive);
  s_server->onNotFound(handle_captive);
  s_server->begin();

  uint32_t start = millis();
  while (!s_done && millis() - start < timeout_ms) {
    s_dns->processNextRequest();
    s_server->handleClient();
    if (poll) poll();
    delay(2);
  }

  if (s_done) {
    result.submitted = true;
    result.cfg = s_cfg;
    delay(1500);
  }
  s_server->stop();
  s_dns->stop();
  delete s_server; s_server = nullptr;
  delete s_dns; s_dns = nullptr;
  WiFi.softAPdisconnect(true);
  return result;
}
