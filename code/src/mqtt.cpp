#include "mqtt.h"
#include <ArduinoJson.h>

namespace
{
  WiFiClient wifiClient;
  PubSubClient mqttClient(wifiClient);

  static constexpr char DEVICE_ID[] = "hdws";
  static constexpr char DEVICE_NAME[] = "Home Draught Warning System";
  static constexpr unsigned long MQTT_RECONNECT_INTERVAL_MS = 5000;
  static constexpr unsigned long WIFI_RESTART_INTERVAL_MS = 30000;
  static constexpr uint16_t MQTT_KEEP_ALIVE_SECONDS = 10;
  static constexpr uint16_t MQTT_SOCKET_TIMEOUT_SECONDS = 5;
  static constexpr uint8_t MQTT_FAILURES_BEFORE_WIFI_RESTART = 3;
  static constexpr uint32_t MQTT_TASK_STACK_SIZE = 4096;
  static constexpr UBaseType_t MQTT_TASK_PRIORITY = 1;

  TaskHandle_t mqttTaskHandle = nullptr;

  String baseTopic()
  {
    return String(MQTT_TPIC);
  }

  String stateTopic()
  {
    return baseTopic() + "/state";
  }

  String availabilityTopic()
  {
    return baseTopic() + "/availability";
  }

  String discoveryTopic()
  {
    return String("homeassistant/sensor/") + DEVICE_ID + "/wind_speed/config";
  }

  String clientId()
  {
    String id = DEVICE_ID;
    id += "-";
    id += WiFi.macAddress();
    id.replace(":", "");
    return id;
  }

  const char *mqttStateName(int state)
  {
    switch (state)
    {
    case MQTT_CONNECTION_TIMEOUT:
      return "connection timeout";
    case MQTT_CONNECTION_LOST:
      return "connection lost";
    case MQTT_CONNECT_FAILED:
      return "network connect failed";
    case MQTT_DISCONNECTED:
      return "disconnected";
    case MQTT_CONNECTED:
      return "connected";
    case MQTT_CONNECT_BAD_PROTOCOL:
      return "bad protocol";
    case MQTT_CONNECT_BAD_CLIENT_ID:
      return "bad client id";
    case MQTT_CONNECT_UNAVAILABLE:
      return "broker unavailable";
    case MQTT_CONNECT_BAD_CREDENTIALS:
      return "bad username or password";
    case MQTT_CONNECT_UNAUTHORIZED:
      return "unauthorized";
    default:
      return "unknown";
    }
  }

  void publishDiscovery()
  {
    JsonDocument doc;
    doc["name"] = "Wind speed";
    doc["uniq_id"] = String(DEVICE_ID) + "_wind_speed";
    doc["stat_t"] = stateTopic();
    doc["val_tpl"] = "{{ value_json.wind_speed }}";
    doc["unit_of_meas"] = "m/s";
    doc["dev_cla"] = "wind_speed";
    doc["stat_cla"] = "measurement";
    doc["avty_t"] = availabilityTopic();

    JsonObject device = doc["dev"].to<JsonObject>();
    JsonArray identifiers = device["ids"].to<JsonArray>();
    identifiers.add(DEVICE_ID);
    device["name"] = DEVICE_NAME;
    device["mf"] = "HomeDraughtWarningSystem";
    device["mdl"] = "ESP32 wind speed monitor";

    String payload;
    serializeJson(doc, payload);

    mqttClient.publish(discoveryTopic().c_str(), payload.c_str(), true);
  }

  bool mqttReconnect(bool *attempted = nullptr)
  {
    static unsigned long lastReconnectAttemptMs = 0;

    if (attempted != nullptr)
    {
      *attempted = false;
    }

    if (mqttClient.connected())
    {
      return true;
    }

    if (WiFi.status() != WL_CONNECTED)
    {
      return false;
    }

    const unsigned long now = millis();
    if (lastReconnectAttemptMs != 0 &&
        now - lastReconnectAttemptMs < MQTT_RECONNECT_INTERVAL_MS)
    {
      return false;
    }
    lastReconnectAttemptMs = now;
    if (attempted != nullptr)
    {
      *attempted = true;
    }

    logger.info("MQTT", ("[MQTT] Connecting to MQTT broker: " + String(MQTT_HOST) + ":" + String(MQTT_PORT)).c_str());
    const String id = clientId();
    const String availability = availabilityTopic();

    wifiClient.stop();
    bool connected = mqttClient.connect(
        id.c_str(),
        MQTT_USER,
        MQTT_PASS,
        availability.c_str(),
        0,
        true,
        "offline");

    if (!connected)
    {
      const int state = mqttClient.state();
      logger.error("MQTT", ("MQTT connect failed, state: " + String(state) + " (" + String(mqttStateName(state)) + ")").c_str());
      return false;
    }

    logger.info("MQTT", "MQTT connected");
    mqttClient.publish(availability.c_str(), "online", true);
    publishDiscovery();
    return true;
  }
  bool publishWindAvailability(bool available)
  {
#ifdef DO_NOT_PUBLISH
    return true;
#endif

    const char *payload = available ? "online" : "offline";

    if (mqttClient.publish(
            availabilityTopic().c_str(),
            payload,
            true))
    {
      return true;
    }

    logger.error("MQTT", "Failed to publish wind availability");
    return false;
  }
  bool publishWindSpeed(float speedMs)
  {
#ifdef DO_NOT_PUBLISH
    return true;
#endif
    JsonDocument doc;
    doc["wind_speed"] = speedMs;

    String payload;
    serializeJson(doc, payload);

    if (mqttClient.publish(stateTopic().c_str(), payload.c_str(), true))
    {
      logger.info("MQTT", ("Published wind speed to MQTT: " + String(speedMs) + " m/s").c_str());
      return true;
    }

    logger.error("MQTT", "Failed to publish wind speed to MQTT");
    return false;
  }

  void restartWiFi()
  {
    static unsigned long lastWiFiRestartMs = 0;

    const unsigned long now = millis();
    if (lastWiFiRestartMs != 0 &&
        now - lastWiFiRestartMs < WIFI_RESTART_INTERVAL_MS)
    {
      return;
    }
    lastWiFiRestartMs = now;

    logger.warn("MQTT", "MQTT disconnected, restarting WiFi");
    mqttClient.disconnect();
    WiFi.disconnect();
    WiFi.mode(WIFI_STA);
    WiFi.begin(WIFI_SSID, WIFI_PASS);
  }

  void mqttTask(void *parameter)
  {
    (void)parameter;

    unsigned long lastSpeedPublishMs = 0;
    unsigned long lastStatusPublishMs = 0;
    uint8_t consecutiveMqttFailures = 0;

    for (;;)
    {
      bool mqttConnectAttempted = false;
      const bool mqttConnected = mqttReconnect(&mqttConnectAttempted);

      if (!mqttConnected)
      {
        if (WiFi.status() != WL_CONNECTED)
        {
          restartWiFi();
        }
        else if (mqttConnectAttempted &&
                 ++consecutiveMqttFailures >= MQTT_FAILURES_BEFORE_WIFI_RESTART)
        {
          consecutiveMqttFailures = 0;
          restartWiFi();
        }
      }
      else
      {
        consecutiveMqttFailures = 0;
        mqttClient.loop();

        const unsigned long now = millis();
        if (lastWindSpeedValid &&
            (lastSpeedPublishMs == 0 || now - lastSpeedPublishMs >= REPUBLISH_FREQ_MS || lastWindSpeedMs != lastPublishedWindSpeedMs))
        {
          const float speedMs = lastWindSpeedMs;
          if (publishWindSpeed(speedMs))
          {
            lastSpeedPublishMs = now;
            lastPublishedWindSpeedMs = speedMs;
          }
        }
        if ((lastStatusPublishMs == 0 || now - lastStatusPublishMs >= REPUBLISH_FREQ_MS || lastWindSpeedValid != lastPublishedStatus))
        {
          if (publishWindAvailability(lastWindSpeedValid))
          {
            lastStatusPublishMs = now;
            lastPublishedStatus = lastWindSpeedValid;
          }
        }
      }

      vTaskDelay(pdMS_TO_TICKS(PUBLISH_LOOP_DELAY_MS));
    }
  }
}

void wifiInit()
{
  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASS);

  logger.info("WIFI", ("Connecting to WiFi SSID: " + String(WIFI_SSID)).c_str());
  while (WiFi.status() != WL_CONNECTED)
  {
    delay(500);
    logger.info("WIFI", "Waiting for connection...");
  }
  logger.info("WIFI", "WiFi connected");
  logger.info("WIFI", ("IP address: " + WiFi.localIP().toString()).c_str());
}

void mqttInit()
{
  mqttClient.setServer(MQTT_HOST, MQTT_PORT);
  mqttClient.setBufferSize(512);
  mqttClient.setKeepAlive(MQTT_KEEP_ALIVE_SECONDS);
  mqttClient.setSocketTimeout(MQTT_SOCKET_TIMEOUT_SECONDS);

  if (mqttTaskHandle != nullptr)
  {
    return;
  }

  BaseType_t created = xTaskCreate(
      mqttTask,
      "mqtt",
      MQTT_TASK_STACK_SIZE,
      nullptr,
      MQTT_TASK_PRIORITY,
      &mqttTaskHandle);

  if (created == pdPASS)
  {
    logger.info("MQTT", "MQTT task started");
  }
  else
  {
    mqttTaskHandle = nullptr;
    logger.error("MQTT", "Failed to start MQTT task");
  }
}
