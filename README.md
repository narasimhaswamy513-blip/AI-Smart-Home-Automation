# AI-Enabled Smart Home Automation

A multi-interface smart-home prototype combining laptop hand-gesture recognition, ESP32 control, ESP-NOW communication, Bluetooth, sensor-based safety automation, and an Android companion application.

## Architecture

```text
Laptop webcam -> Python / MediaPipe -> Bluetooth Classic -> Main ESP32
                                                   |-- Wi-Fi HTTP API / app integration
                                                   |-- ESP-NOW -> Secondary ESP32 -> relays
Android app -> Bluetooth local mode OR configured cloud endpoint
```

## Repository structure

- `laptop/ble_gesture_control.py` – webcam hand tracking and Bluetooth command sender.
- `esp32-main/Home_Automation.ino` – main ESP32 firmware with Wi-Fi HTTP server, Bluetooth, ESP-NOW broadcast forwarding, sensors and safety logic.
- `esp32-secondary/ESP32_Secondary_Receiver.ino` – ESP-NOW receiver with a user-editable first-board Wi-Fi MAC filter.
- `android-app/README.md` – Android source archive and configuration notes. The full Android Studio project is supplied separately as a download alongside this repository package.

## Gesture commands

| Fingers | Command | Action |
|---:|---|---|
| 0 | `0` | All three outputs OFF |
| 1 | `1` | Light 1 ON |
| 2 | `2` | Light 2 ON |
| 3 | `3` | Fan ON |

## Laptop setup

Install dependencies with `pip install opencv-python mediapipe pyserial`. Edit the Bluetooth COM port in `laptop/ble_gesture_control.py` to match your OS. Pair the laptop with the main ESP32 Bluetooth device and run `python laptop/ble_gesture_control.py`. Press Esc to exit.

## ESP32 setup

1. Install the ESP32 Arduino board package and required DHT and ESP32Servo libraries.
2. In `esp32-main/Home_Automation.ino`, set `YOUR_WIFI_SSID` and `YOUR_WIFI_PASSWORD` locally. Never commit real credentials.
3. Upload the main sketch and read its Wi-Fi STA MAC and channel from Serial Monitor.
4. In the secondary sketch, replace the `FIRST_ESP_MAC` six-byte placeholder with the main ESP32's **Wi-Fi STA MAC** (not Bluetooth MAC).
5. Set `ESPNOW_CHANNEL` to the channel used by the main board, then upload the secondary sketch.
6. The main board broadcasts command strings to the ESP-NOW broadcast address; the secondary board filters incoming senders against the configured Wi-Fi STA MAC.
7. Verify relay polarity, isolation and wiring before connecting mains loads.

Compatibility: the secondary sketch uses the ESP32 Arduino core 3.x ESP-NOW receive callback signature. Adapt it for core 2.x if needed. The main firmware has not been compiled or hardware-tested as part of this repository preparation.

## Android app

Extract the separate Android source ZIP and open its project root in Android Studio. Configure API keys through local environment/Secrets settings; `.env` and service-account files are excluded. The supplied `.env.example` contains placeholders only. For Internet access, the ESP32 endpoint must be reachable through a properly secured server, VPN or tunnel. A private LAN IP alone is not globally reachable. Validate cloud connectivity against a real endpoint before relying on it.

## Main ESP32 pin mapping

| Function | GPIO |
|---|---:|
| MQ2 gas sensor | 35 |
| Flame sensor | 34 |
| Touch reset | 23 |
| DHT11 | 4 |
| Light 1 relay | 16 |
| Light 2 relay | 17 |
| Room fan relay | 18 |
| Exhaust relay | 19 |
| Servo | 21 |
| Buzzer | 22 |

Secondary relay outputs: GPIO 22, 23 and 21. Confirm against your actual wiring.

## Safety and security

- Use properly rated, isolated relay modules. Do not work on mains wiring while powered.
- Test safety sensors and fail-safe behaviour independently before unattended use.
- Keep Wi-Fi credentials, API keys, service-account files and signing keys out of Git.
- The sample HTTP command endpoint is not a secure Internet boundary. Add authentication, TLS and network restrictions before exposing it publicly.

## Status

This repository organises supplied Android and firmware source. Hardware behaviour, ESP-NOW interoperability, Bluetooth coexistence and cloud access must be validated on the exact boards, core versions and network environment used.
