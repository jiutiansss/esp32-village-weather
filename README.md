# 村口天气牌 · ESP32 Village Weather Board

A tiny, original embedded project: an ESP32 weather board for a village entrance.

It shows the time, temperature and humidity on a small OLED, and blinks an LED when it is market day. No cloud, no account, no phone app — it just runs.

Built from scratch for this repo. No code copied from other projects.

## What it does

- Connects to Wi-Fi, syncs time from NTP (Asia/Shanghai).
- Reads temperature and humidity from a DHT22 every 10 seconds.
- Shows on a 128×64 SSD1306 OLED, in rotation:
  1. Time + date
  2. Temperature + humidity
  3. Market day countdown (village market is every 3 days, starting from a set date)
- A button switches pages manually. Hold it 2 seconds to toggle °C / °F.
- An LED blinks slowly on market day, steady off otherwise.
- If Wi-Fi or the sensor fails, it shows the error on screen instead of freezing.

## Hardware

| Part | Pin (ESP32) | Notes |
|------|-------------|-------|
| ESP32 dev board (ESP32 / ESP32-C3) | — | Any 3.3 V dev board |
| SSD1306 OLED 128×64, I2C | SDA 21, SCL 22 | 0.96" module |
| DHT22 (AM2302) | GPIO 4 | 10k pull-up on data |
| Push button | GPIO 0 (BOOT) | To GND, internal pull-up |
| LED + 220Ω resistor | GPIO 2 | Built-in LED on most boards works too |

Power: USB 5 V. Total parts cost is about ¥40–60.

## Build

Arduino IDE 2.x, board package `esp32` by Espressif, board "ESP32 Dev Module" (or your exact board).

Libraries (install from Library Manager):
- `Adafruit SSD1306` (and `Adafruit GFX Library`)
- `DHT sensor library` (and `Adafruit Unified Sensor`)

Open `src/village-weather.ino`, set:

```cpp
const char* WIFI_SSID = "your-wifi";
const char* WIFI_PASS = "your-password";
```

Upload at 115200 baud. Open Serial Monitor at 115200 to see boot logs.

## Files

- `src/village-weather.ino` — the whole firmware, one file, commented in Chinese.
- `docs/wiring.md` — wiring diagram in text, pin table, and troubleshooting.
- `docs/market-days.md` — how the 3-day market cycle is calculated.

## Why this is original

The market-day logic (a 3-day cycle from a fixed start date), the page rotation, the °C/°F hold-to-toggle, and the fail-soft error screens were written for this board. Standard libraries are used only for the sensor, the display, and Wi-Fi/NTP — as every Arduino project does — and are listed above with their authors.

## License

MIT.
