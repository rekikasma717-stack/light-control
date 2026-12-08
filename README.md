# Light Control: ESP32 + LDR + 3 LEDs, controlled from a phone

An ESP32 reads a light sensor (LDR) and drives 3 LEDs (red, green, orange).
A web page (hosted on GitHub Pages) lets you control and watch it from anywhere over MQTT.

**Live page:** https://rekikasma717-stack.github.io/light-control/

## How it works

```
[LDR] -> ESP32 -> [3 LEDs]
           |
           |  MQTT over TLS (broker.emqx.io, free public broker)
           |
      phone web page (index.html, MQTT over WebSocket)
```

| Mode | Behaviour |
|------|-----------|
| AUTO | Light -> LEDs off, dark -> LEDs on (LDR decides) |
| ON   | LEDs forced on |
| OFF  | LEDs forced off |

The last mode is remembered by the broker, so the ESP32 gets it back after a reboot.
If the internet is down, the LEDs keep working locally.

## Wiring (ESP32)

| Part | GPIO |
|------|------|
| Red LED (+220 Ω) | 25 |
| Green LED (+220 Ω) | 26 |
| Orange LED (+220 Ω) | 33 |
| LDR module, digital output (DO) | 34 |

## Files

| Path | What it is |
|------|------------|
| `index.html` | Phone control page (served by GitHub Pages) |
| `esp32/lampe_mqtt/lampe_mqtt.ino` | ESP32 sketch |
| `esp32/lampe_mqtt/src/PubSubClient/` | PubSubClient MQTT library (MIT, Nick O'Leary), bundled so nothing needs installing |

## Setup

1. Open `esp32/lampe_mqtt/lampe_mqtt.ino` in the Arduino IDE (ESP32 board package installed).
2. Fill in `WIFI_SSID`, `WIFI_PASSWORD` and `DEVICE_KEY` (any hard-to-guess text, e.g. `lc-` + 12 random characters).
   These values are **not** stored in this repository on purpose.
3. Board: **ESP32 Dev Module**, then Upload.
4. On the phone, open the live page, tap *Connection settings* and enter the same device key.

> Security note: the broker is public. Anyone who knows the device key can control the LEDs, so keep it private.
