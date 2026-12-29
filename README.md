# CIPHER-32 — Pocket Cyber Console

![CIPHER-32](assets/cover.jpg)

A defensive Wi-Fi security scanner running on a single **ESP32-WROOM-32**. No extra modules, no wiring. The ESP32 creates its own hotspot and serves a dark cinematic dashboard straight to a phone or laptop browser.

## Features

- **Wi-Fi scan** — SSID, signal strength (RSSI), channel, security type, BSSID/MAC
- **Risk classification**
  - `SAFE` — WPA2 / WPA3
  - `CAUTION` — WPA
  - `RISKY` — Open / WEP
- **Same-name warning** — flags an SSID broadcast by multiple routers (possible rogue / fake AP)
- **Channel congestion chart** — see which 2.4 GHz channels are crowded
- **Live status** — connected devices, uptime, free memory, chip, CPU, MAC
- **LED control** — onboard LED ON / OFF / BLINK from the dashboard
- **Live event logs**
- **CSV report export** — download the scan as a security report

## How It Works

1. Power the ESP32 (USB).
2. Join the hotspot **`CIPHER-32`** (password: `cipher32`).
3. Open **`http://192.168.4.1`** in a browser.
4. Tap **Scan Wi-Fi**, review the SAFE / CAUTION / RISKY cards, download the report.

The radio runs in **AP + STA mode**, so the hotspot and the scanner operate at the same time.

## Tech Stack

| Layer | Technology |
|---|---|
| Hardware | ESP32-WROOM-32 DevKit |
| Firmware | Arduino C/C++ (`WiFi.h`, `WebServer.h`) |
| Dashboard | HTML / CSS / JavaScript served from the ESP32 |
| Report | CSV export |

## Setup

1. Arduino IDE → Board: **ESP32 Dev Module**
2. Open `cipher32-lite.ino`
3. Select the ESP32 COM port → **Upload**
4. Serial Monitor baud: `115200`

No extra libraries required. The lite build fits the default flash partition.

## Live Test

- Dashboard and LED control confirmed working on phone.
- Scan detected **5–6 nearby networks**.
- A WPA network was correctly flagged **CAUTION**.

## Engineering Note

A combined Wi-Fi + Bluetooth build reached **129% of the default flash partition**. The shipped version is a lean Wi-Fi-only build that fits the default partition without configuration changes.

## Roadmap

- Bluetooth scanner on a larger partition scheme
- Deauth-attack **detection** alerts
- Scheduled scans with history

## Scope

Defensive awareness tool for your own lab/home network. It does **not** attack, jam, deauth, or capture passwords.

## Docs

- [Project file (PDF)](docs/CIPHER-32-Project-File.pdf)
