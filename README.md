# esp32-multi-sensor-mqtt — publish multiple sensors as a single JSON payload

Sample sketch for an [ESP32 dev board](https://fluidwire.com/) that reads a **BME280** (temperature / humidity / pressure) and a **BH1750** (ambient light) over I2C, then publishes both to MQTT in one JSON message every 30 seconds.

Pattern shown: composing multiple sensors into a single telemetry topic — keeps broker load lean and downstream parsers simple.

## What you need

- 1x ESP32 dev board
- 1x BME280 module
- 1x BH1750 (GY-302) module
- MQTT broker
- WiFi network

## Wiring (shared I2C bus)

| Sensor pin       | ESP32 pin        |
|------------------|------------------|
| BME280 VIN       | 3V3              |
| BME280 GND       | GND              |
| BME280 SCK/SCL   | GPIO22           |
| BME280 SDI/SDA   | GPIO21           |
| BH1750 VCC       | 3V3              |
| BH1750 GND       | GND              |
| BH1750 SCL       | GPIO22           |
| BH1750 SDA       | GPIO21           |

Both sensors share the same two I2C wires. They live at different addresses (BME280 = 0x76 or 0x77; BH1750 = 0x23 or 0x5C), so no bus conflict.

## Required libraries

Install via Library Manager:

- **PubSubClient** by Nick O'Leary
- **Adafruit BME280 Library** by Adafruit
- **Adafruit Unified Sensor** by Adafruit (dependency)
- **BH1750** by Christopher Laws
- **ArduinoJson** by Benoit Blanchon

## Setup

1. Copy `config.h.example` → `config.h`. Fill in WiFi + MQTT.
2. Wire both sensors.
3. Flash. Serial Monitor at **115200 baud**.

## Sample payload

```json
{"temp_c":24.5,"hum_pct":58.2,"pres_hpa":1013.4,"lux":320.5,"uptime_s":120}
```

Missing sensors are silently omitted — if the BH1750 isn't wired, the JSON just doesn't include `lux`. This is the point of the sanity-check `haveBME`/`haveBH` flags.

## Notes

- **Add more sensors**: the JSON pattern scales. Add a DS18B20 for extra temp probes, an ADS1115 for analog channels, whatever. Each contributes a field to the same doc.
- **JSON buffer size**: `StaticJsonDocument<256>` is enough for ~5 short fields. Bump it if you add many sensors.
- **QoS**: PubSubClient publishes at QoS 0 (fire-and-forget). Use QoS 1 for guaranteed delivery in unreliable networks.

## License

MIT — see [LICENSE](LICENSE).

## Got stuck?

Drop by [fluidwire.com](https://fluidwire.com/) — happy to help.
