# 🛡️ ESP32 Ad Blocker

[🇧🇷 Português](README.md) · 🇺🇸 English

Network-wide **DNS** ad blocker on an **ESP32-S3**, similar to Pi-hole, with a **web page** served by the board, a **24-hour chart**, **rankings**, board information and **OTA**.

![Platform](https://img.shields.io/badge/platform-ESP32--S3-blue)
![IDE](https://img.shields.io/badge/IDE-Arduino-00979D)
![Core](https://img.shields.io/badge/arduino--esp32-3.3.12-success)
![License](https://img.shields.io/badge/license-AGPL--3.0-lightgrey)

> Based on the original **ESP32_AdBlocker** project, translated to Portuguese and extended.

<!--
![PC](docs/img/inicio.png)
![ESP Info](docs/img/esp-info.png)
-->

---

## 📑 Contents

1. [Features](#-features)
2. [How it works](#-how-it-works)
3. [Local web page](#-local-web-page)
4. [Hardware](#-hardware)
5. [Software installation](#-software-installation)
6. [First setup](#-first-setup)
7. [Local endpoints](#-local-endpoints)
8. [Security](#-security)
9. [Troubleshooting](#-troubleshooting)
10. [Repository layout](#-repository-layout)
11. [Future ideas](#-future-ideas)
12. [Credits and license](#-credits-and-license)

---

## ✨ Features

**Blocking and DNS**
- Network-wide DNS blocking, including subdomains.
- Up to three merged lists, manual block and unblock, timed pause.
- Response cache and backup upstream DNS.

**Interface and maintenance**
- Web interface translated to Brazilian Portuguese (the UI is in Portuguese).
- **New home screen:** blocked percentage ring (green, amber or red), pause and on/off controls, summary cards, Wi-Fi bars and chip temperature.
- **24-hour chart** of allowed and blocked queries in 10-minute blocks.
- **Top blocked domains** (approximate count) and **top clients**.
- **ESP Info tab:** chip, temperature, RAM, PSRAM, flash, LittleFS, Wi-Fi, uptime and last reset reason.
- Firmware updates from the browser (OTA).
- **Chart history saved to flash** every hour and before controlled restarts.
- **Restart counter** by reason and settings **backup/restore** (ESP Info tab).
- Access by name: `http://NAME.local` (the *hostName* setting).

The chart is saved to flash; rankings **reset when the board restarts**.

---

## 🧭 How it works

```mermaid
flowchart LR
  APP["Network devices"] -->|"DNS :53"| ESP["ESP32-S3<br/>AdBlocker"]
  ESP -->|"0.0.0.0 if blocked"| APP
  ESP -->|"if allowed"| DNS["Upstream DNS"]
  NAV["Web"] -->|"HTTP :80"| ESP
  ESP -->|HTTPS| LISTA["Blocklist"]
```

| Task | Interval |
|---|---|
| Blocklist download | once a day |
| Signal and temperature on screen | every 5 s |
| Chart and rankings on screen | every 10 s |
| Chart block | 10 min (144 blocks = 24 h) |

---

## 🌐 Local web page

| Tab | Contents |
|---|---|
| **AdBlocker** | blocked percentage, pause, summary, chart, rankings, blocklist |
| **Registro** (log) | live log and system information |
| **Config.** | network, lists, password and other settings |
| **ESP Info** | chip, memory, storage, Wi-Fi and health |
| **OTA** | upload new firmware |

- **Check / Block / Unblock** a domain: the collapsed blocklist section on the home screen.
- **Lists:** the default is [StevenBlack](https://github.com/StevenBlack/hosts). Up to two extra lists can be added in **Config. > Settings**; hosts, adblock, plain domain and `*.domain` formats are accepted.
- **Pause:** 5 min, 30 min or 2 h. It takes about a minute to apply.
- Ads served by the same server as the content (such as YouTube ads) cannot be blocked by DNS.

---

## 🔩 Hardware

- An ESP32 board **with PSRAM**. Tested on an ESP32-S3 N16R8 (16 MB flash, 8 MB PSRAM).
- Arduino IDE with Espressif's **esp32** package (used: 3.3.12).
- No extra libraries: everything comes with the esp32 package.
- A good USB data cable and a stable 5 V supply (1 A or more).

No wiring is needed: just the board and USB power.

---

## 💻 Software installation

### Set up the Arduino IDE

1. In **File > Preferences > Additional boards manager URLs**, add:
   `https://espressif.github.io/arduino-esp32/package_esp32_index.json`
2. In **Tools > Board > Boards Manager**, search `esp32` and install the package by **Espressif Systems**.
3. Open `ESP32_AdBlocker.ino`. The folder must be named `ESP32_AdBlocker` (without `-main`).

### Board settings (ESP32-S3 N16R8)

In the **Tools** menu:

| Option | Value |
|---|---|
| Board | ESP32S3 Dev Module |
| Port | your board's port (e.g. COM8) |
| USB CDC On Boot | Disabled |
| CPU Frequency | 240MHz (WiFi) |
| Core Debug Level | None |
| USB DFU On Boot | Disabled |
| Erase All Flash Before Sketch Upload | Disabled |
| Events Run On | Core 1 |
| Flash Mode | QIO 80MHz |
| Flash Size | **16MB (128Mb)** |
| JTAG Adapter | Disabled |
| Arduino Runs On | Core 1 |
| USB Firmware MSC On Boot | Disabled |
| Partition Scheme | **8M with spiffs (3MB APP/1.5MB SPIFFS)** |
| PSRAM | **OPI PSRAM** |
| Upload Mode | UART0 / Hardware CDC |
| Upload Speed | 115200 |
| USB Mode | Hardware CDC and JTAG |
| Zigbee Mode | Disabled |

### 16 MB partition table

The `partitions.csv` file in the sketch folder grows LittleFS from 1.5 MB to 9.5 MB. Arduino uses it automatically, even with "8M with spiffs" selected. If it is missing, copy `extras/partitions_16MB.csv` and rename it to `partitions.csv`.

- Only for boards with **16 MB** of flash. Delete it on smaller boards.
- The table only changes with a **USB** upload, not OTA.
- The maximum program size shown by the compiler does not change.

### Flash

**First time (USB):** click **Upload**. Open the Serial Monitor at **115200**.

**Updates (OTA):** use **Sketch > Export Compiled Binary** and upload `ESP32_AdBlocker.ino.bin` in the **OTA** tab. Do not use `merged.bin`, `bootloader.bin` or `partitions.bin`. Then reload the page with **Ctrl+F5**.

---

## 🚀 First setup

1. Join the **ESP32_AdBlocker_...** hotspot and open `http://192.168.4.1`.
2. Choose your Wi-Fi network (2.4 GHz), enter the password and save.
3. Find the assigned IP in the Serial Monitor and open it in a browser.
4. In **Config. > Network**, set a static IP, the router IP, a web page password and a hotspot password (8+ characters).
5. Wait for the blocklist download.
6. In your router (or each device), use the ESP32 IP as the **DNS server**.
7. Turn off **secure DNS** in the browser and, if needed, IPv6 DNS. Otherwise blocking is bypassed.

To test on a single Windows PC (administrator prompt):

```
netsh interface ip set dns "Wi-Fi" static ESP32_IP
netsh interface ip set dns "Wi-Fi" dhcp
```

The second command undoes the change.

---

## 🔗 Local endpoints

| Route | Purpose |
|---|---|
| `/` | main page |
| `/espinfo` | board data (JSON) |
| `/stats` | history and rankings (JSON) |
| `/control?pauseMin=5` | pause blocking |

From a script: `curl -H "X-AdBlocker: 1" http://ESP32_IP/espinfo` (with a password, add `-u user:password`).

---

## 🔒 Security

- Set a **web page password** in Config. > Network. Without it any device on the LAN can change settings or upload firmware.
- Requests that read data or change something need the `X-AdBlocker` header, so other websites cannot reach the board through your browser.
- Do not expose the board to the internet (no port forwarding).

---

## 🔧 Troubleshooting

| Symptom | What to do |
|---|---|
| Restarts by itself, `brownout` | Power problem: change the cable, USB port or supply |
| `Crash loop detected` | Fix the cause (see serial); safe mode retries after 10 minutes |
| LittleFS still 1.5 MB | Check the name `partitions.csv` and upload over USB |
| Old page after OTA | Press **Ctrl+F5** |
| `403 Request blocked` on `/espinfo` or `/stats` | Expected when opened directly: the `X-AdBlocker` header is missing |
| Only the router IP listed as a client | The router relays the queries; hand out the DNS via DHCP if it can |

---

## 📁 Repository layout

```
ESP32_AdBlocker/
├── ESP32_AdBlocker.ino   startup
├── appSpecific.cpp       blocking and lists
├── externalDNS.cpp       DNS server
├── stats.cpp             chart and rankings
├── webServer.cpp         web server
├── webPages.h            embedded page (generated)
├── partitions.csv        16 MB partition table
├── data/                 page sources
└── extras/               scripts and originals
```

Change `data/AdBlocker.htm` or `data/common.js`, run `python extras/embed_web.py` (or `extras\embed_web.ps1`) to regenerate `webPages.h`, then compile.

---

## 💡 Future ideas

- Store the blocklist as hashes to fit more domains.

---

## 🙏 Credits and license

Based on the original ESP32_AdBlocker project and contributions by @PoloB12, @mrcodetastic, @dateno1, @blueheart001 and @chihafuyu. Full technical documentation (performance, DNS, security, Ethernet and LED) is in the [original README](extras/original_en/README_original.md).

Distributed under the **GNU AGPL v3** license ([LICENSE](LICENSE)). When redistributing or offering a modified version over a network, keep the credits and publish the source code.

Modifications: Luismar Pavani (2026).
