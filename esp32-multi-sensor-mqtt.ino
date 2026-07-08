/*
 * ESP32 Multi-Sensor MQTT Publisher
 * ----------------------------------
 * Reads a BME280 (temp/humidity/pressure) and a BH1750 (ambient light)
 * over I2C, then publishes both to MQTT as a single JSON payload every
 * 30 seconds.
 *
 * The pattern shows how to compose multiple sensors into a single
 * telemetry message, keeping MQTT topics + broker load lean.
 *
 * Required libraries (install via Library Manager):
 *   - "PubSubClient" by Nick O'Leary
 *   - "Adafruit BME280 Library" by Adafruit
 *   - "Adafruit Unified Sensor" by Adafruit (dependency)
 *   - "BH1750" by Christopher Laws
 *   - "ArduinoJson" by Benoit Blanchon
 *
 * Wiring (both sensors share the I2C bus):
 *   BME280 VIN -> ESP32 3V3            BH1750 VCC -> ESP32 3V3
 *   BME280 GND -> ESP32 GND            BH1750 GND -> ESP32 GND
 *   BME280 SCK -> ESP32 GPIO22 (SCL)   BH1750 SCL -> ESP32 GPIO22
 *   BME280 SDI -> ESP32 GPIO21 (SDA)   BH1750 SDA -> ESP32 GPIO21
 *
 *   The two sensors share the bus using different I2C addresses
 *   (BME280 = 0x76 or 0x77; BH1750 = 0x23 or 0x5C).
 *
 * Setup:
 *   1. Copy config.h.example to config.h
 *   2. Fill in WiFi + MQTT broker details.
 *   3. Flash. Open Serial Monitor at 115200.
 *
 * Sample MQTT payload:
 *   {"temp_c":24.5,"hum_pct":58.2,"pres_hpa":1013.4,"lux":320.5,"uptime_s":120}
 *
 * (c) 2026 Fluidwire. Released under the MIT License.
 * https://github.com/fluidwire
 */

#include <WiFi.h>
#include <Wire.h>
#include <PubSubClient.h>
#include <Adafruit_BME280.h>
#include <BH1750.h>
#include <ArduinoJson.h>
#include "config.h"

const uint32_t PUBLISH_INTERVAL_MS = 30 * 1000UL;

WiFiClient wifiClient;
PubSubClient mqtt(wifiClient);
Adafruit_BME280 bme;
BH1750 lux;

bool haveBME = false;
bool haveBH  = false;

void connectWiFi() {
  Serial.print(F("[wifi] connecting to "));
  Serial.println(WIFI_SSID);
  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print('.');
  }
  Serial.println();
  Serial.print(F("[wifi] IP: "));
  Serial.println(WiFi.localIP());
}

void connectMQTT() {
  mqtt.setServer(MQTT_HOST, MQTT_PORT);
  while (!mqtt.connected()) {
    Serial.print(F("[mqtt] connecting... "));
    bool ok = strlen(MQTT_USER) > 0
      ? mqtt.connect(MQTT_CLIENT_ID, MQTT_USER, MQTT_PASSWORD)
      : mqtt.connect(MQTT_CLIENT_ID);
    if (ok) {
      Serial.println(F("ok"));
    } else {
      Serial.print(F("failed state="));
      Serial.println(mqtt.state());
      delay(2000);
    }
  }
}

void setup() {
  Serial.begin(115200);
  delay(200);

  Wire.begin();

  // BME280 tries 0x77 (Adafruit) then 0x76 (generic).
  haveBME = bme.begin(0x77) || bme.begin(0x76);
  if (haveBME) {
    Serial.println(F("[bme] found"));
  } else {
    Serial.println(F("[bme] NOT FOUND (continuing)"));
  }

  haveBH = lux.begin(BH1750::CONTINUOUS_HIGH_RES_MODE);
  if (haveBH) {
    Serial.println(F("[bh1750] found"));
  } else {
    Serial.println(F("[bh1750] NOT FOUND (continuing)"));
  }

  connectWiFi();
}

void loop() {
  static uint32_t lastPublish = 0;

  if (!mqtt.connected()) connectMQTT();
  mqtt.loop();

  uint32_t now = millis();
  if (now - lastPublish >= PUBLISH_INTERVAL_MS || lastPublish == 0) {
    StaticJsonDocument<256> doc;

    if (haveBME) {
      doc["temp_c"]  = bme.readTemperature();
      doc["hum_pct"] = bme.readHumidity();
      doc["pres_hpa"] = bme.readPressure() / 100.0f;
    }
    if (haveBH) {
      doc["lux"] = lux.readLightLevel();
    }
    doc["uptime_s"] = now / 1000UL;

    char buf[256];
    size_t n = serializeJson(doc, buf, sizeof(buf));
    Serial.print(F("[mqtt] "));
    Serial.println(buf);
    mqtt.publish(MQTT_TOPIC, buf, n);

    lastPublish = now;
  }

  delay(50);
}
