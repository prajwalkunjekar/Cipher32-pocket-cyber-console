<div align="center">

# 🔐 CIPHER-32

### Pocket Cyber Console

![CIPHER-32](assets/cover.jpg)

```text
$ ./cipher32 --scan wifi
[+] hotspot up        : CIPHER-32
[+] console           : http://192.168.4.1
[+] radio mode        : AP + STA
[+] status            : listening...
```

**Defensive Wi-Fi reconnaissance on a single ESP32.**
No extra modules. No wiring. No laptop tools.
The chip broadcasts its own hotspot and serves the console straight to your phone.

</div>

---

## `> threat_surface`

Most networks fail before the first packet is even inspected:

- **Rogue / evil-twin APs** — same SSID, different BSSID, waiting for a careless join
- **Legacy encryption** — WPA, WEP and open networks still broadcasting in the wild
- **Channel interference** — crowded 2.4 GHz spectrum killing throughput
- **Zero telemetry** — no visibility into what is actually around you

CIPHER-32 maps that surface in seconds.

## `> capabilities`

| Module | Function |
|---|---|
| **Wi-Fi recon** | SSID · RSSI · channel · security · BSSID/MAC |
| **Risk engine** | `SAFE` / `CAUTION` / `RISKY` verdict per network |
| **Rogue-AP warning** | Same SSID on multiple BSSIDs = flagged |
| **Channel chart** | 2.4 GHz congestion at a glance |
| **Live telemetry** | Clients · uptime · free heap · chip · CPU · MAC |
| **LED control** | Onboard LED `ON` / `OFF` / `BLINK` from the console |
| **Event log** | Live session log inside the dashboard |
| **Report export** | One-tap CSV security report |

## `> risk_engine`

```text
WPA2 / WPA3   ->  [ SAFE    ]  modern encryption
WPA           ->  [ CAUTION ]  legacy, upgrade advised
OPEN / WEP    ->  [ RISKY   ]  exposed, do not trust
same SSID xN  ->  [ WARNING ]  possible rogue / fake AP
```

## `> deploy`

```text
[1] power the ESP32 over USB
[2] join hotspot      : CIPHER-32   /   cipher32
[3] open console      : http://192.168.4.1
[4] run scan          : [ Scan Wi-Fi ]
[5] export evidence   : [ Download Report ]
```

Radio runs in **AP + STA mode** — hotspot and scanner operate simultaneously on one chip.

## `> stack`

```text
hardware   : ESP32-WROOM-32 DevKit
firmware   : Arduino C/C++  (WiFi.h + WebServer.h)
console    : HTML / CSS / JavaScript, served from flash
export     : CSV
libraries  : none external — built-in ESP32 core only
```

## `> build`

1. Arduino IDE → Board: **ESP32 Dev Module**
2. Open `cipher32-lite.ino`
3. Select the ESP32 COM port → **Upload**
4. Serial Monitor: `115200` baud

Fits the **default flash partition**. No configuration changes.

## `> live_validation`

```text
[+] console reachable on phone        : OK
[+] LED control                       : OK
[+] networks detected                 : 5-6
[+] WPA network verdict               : CAUTION  (correct)
```

## `> engineering_notes`

A combined Wi-Fi + Bluetooth build hit **129% of the default flash partition**.
Shipped build is a lean Wi-Fi-only firmware that fits the default partition
with zero configuration changes. Constraint accepted, scope defended.

## `> roadmap`

- [ ] Bluetooth scanner on a larger partition scheme
- [ ] Deauth-attack **detection** alerts
- [ ] Scheduled scans with history

## `> scope`

```text
mode : DEFENSIVE ONLY
```

Built for awareness on your own lab/home network.
No deauth. No jamming. No password capture. Just visibility.

## `> docs`

- [Project file (PDF)](docs/CIPHER-32-Project-File.pdf)

---

<div align="center">

```text
CIPHER-32 :: see the spectrum before you trust it
```

</div>


> Repo: github.com/prajwalkunjekar/Cipher32-pocket-cyber-console
