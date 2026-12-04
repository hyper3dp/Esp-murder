# ESP MURDER — ESP32 Wireless Diagnostics

A mobile-first, local-only dashboard for an ESP32 DevKit V1 (ESP32-WROOM-32). It provides passive Wi-Fi discovery, passive BLE advertisement discovery, device diagnostics, and RSSI history. It does **not** deauthenticate, inject packets, jam, capture credentials, pair with BLE devices, or connect to discovered networks.

## Hardware

- ESP32 DevKit V1 with ESP32-WROOM-32 and 4 MB flash
- USB data cable for the initial flash
- No display, joystick, sensors, or other modules

No external wiring is needed. Power and initial programming are provided by USB. After the firmware and filesystem have been installed, day-to-day operation is wireless.

## Build environment

- PlatformIO Core (VS Code PlatformIO extension or `pip install platformio`)
- ESP32 platform for PlatformIO

The project targets `esp32dev`, Arduino framework, LittleFS, ESPAsyncWebServer, ArduinoJson 7, and NimBLE-Arduino 2.

## Build and flash

Open this directory in VS Code with PlatformIO installed, or use a terminal in this directory:

```sh
pio pkg update
pio run
pio run -t upload --upload-port COM5
pio run -t uploadfs --upload-port COM5
```

Replace `COM5` with the ESP32's serial port (for example `/dev/ttyUSB0` on Linux or `/dev/cu.usbserial-*` on macOS). `pio run` compiles the application. `upload` writes firmware, and `uploadfs` writes `data/index.html` into LittleFS. Both upload steps require USB for the initial installation. The firmware does not implement an OTA update endpoint; wireless control after installation is not the same as wireless firmware updating. OTA can only be used if a compatible OTA mechanism has separately been installed and configured.

After upload, open the serial monitor at 115200 baud if you want boot diagnostics:

```sh
pio device monitor -b 115200
```

## Connect from iPhone

1. Power the ESP32 from USB or a suitable regulated 5 V USB supply.
2. On iPhone, open **Settings → Wi-Fi**.
3. Join **ESP-MURDER**. Default password: **crowhunter**.
4. If iOS reports that the network has no internet, choose to remain connected.
5. Open Safari and visit **http://192.168.4.1**.
6. Open Settings in the dashboard and change the default password. A changed SSID/password causes the access point to restart; rejoin with the new credentials.

The AP uses WPA2-PSK with a password of at least 8 characters. The AP name can contain 1–32 characters. The dashboard is intended for use on the device's private access point; it has no cloud service or internet dependency.

## Dashboard features

- **Home:** AP status, connected client count, uptime, firmware version, tool navigation.
- **Wi-Fi scanner:** nearby SSID, BSSID, RSSI, channel and authentication mode; sorted strongest first. Hidden SSIDs are labeled as hidden. Encryption mode is the mode reported by the ESP32 Wi-Fi driver.
- **BLE scanner:** passive BLE advertisements, broadcast name when present, advertiser address when exposed by the BLE stack, RSSI and payload length. Random/private addresses may rotate; devices may omit names.
- **Device information:** chip model, CPU clock, free/total heap, flash capacity, firmware version, station-interface MAC and uptime.
- **Signal monitor:** records RSSI samples for a selected BSSID as subsequent Wi-Fi scans complete. It is not packet capture and does not measure signal continuously between scans.
- **Settings:** AP SSID/password, refresh interval, restart and reset-to-defaults.

## JSON API

All endpoints are served locally over HTTP:

| Method | Endpoint | Purpose |
|---|---|---|
| GET | `/api/status` | AP status, AP SSID/IP, connected clients, scan states, firmware and uptime |
| GET | `/api/wifi` | Cached Wi-Fi scan results; add `?scan=1` to request a scan |
| GET | `/api/ble` | Cached BLE advertisements; add `?scan=1` to request a scan |
| GET | `/api/device` | Hardware and runtime diagnostics |
| GET | `/api/signal` | RSSI history; optional `?bssid=aa:bb:cc:dd:ee:ff` selects a target |
| POST | `/api/settings` | JSON object: `{"ssid":"ESP-MURDER","password":"newpassword","refresh_ms":5000}`. Empty password retains the existing password. |
| POST | `/api/restart` | Restart the ESP32 |
| POST | `/api/reset` | Reset settings to defaults and restart |

The API never returns the AP password. Settings accept SSID length 1–32, WPA2 password length 8–63, and refresh intervals from 2000–60000 ms. Malformed JSON and invalid values are rejected with HTTP 400.

## Flash layout and binary size

`partitions.csv` assigns a 1,966,080-byte application slot (0x1E0000) and a 2,031,616-byte LittleFS partition (0x1F0000), plus NVS and OTA metadata. The application partition itself is below 4 MB. The required final compiled `firmware.bin` size must be read from the actual PlatformIO build output; do not treat the partition size as the binary's measured size. This source package has not been compiled in the supplied environment because PlatformIO and its ESP32 toolchain are not installed and package downloads are unavailable. Therefore no verified compiled binary size or firmware binary is included here.

After a successful local build, PlatformIO reports the application size. The exact file is `.pio/build/esp32dev/firmware.bin`; on Linux/macOS measure it with:

```sh
wc -c .pio/build/esp32dev/firmware.bin
python -c "import os; p='.pio/build/esp32dev/firmware.bin'; n=os.path.getsize(p); print(f'{n} bytes ({n/1000000:.3f} MB decimal; {n/1048576:.3f} MiB)')"
```

Confirm the result is below 4,000,000 bytes before flashing. Also confirm PlatformIO's application-size report fits the 0x1E0000 app partition.

## Mascot and asset licensing

The dashboard uses a small inline SVG pixel crow drawn directly in the HTML/CSS source as a fallback mascot. It is original project artwork, not a downloaded third-party sprite, so there is no external asset licence or attribution requirement. It is intentionally a crow, not a penguin.

## Troubleshooting

- **No `ESP-MURDER` network:** confirm the board is powered, then inspect serial output at 115200 baud. Try a known-good USB cable and power supply.
- **Safari says no internet:** expected; this AP is a local control network. Stay connected and open `http://192.168.4.1` explicitly.
- **Dashboard says filesystem missing:** run `pio run -t uploadfs` after the firmware upload. The dashboard HTML is in `data/index.html`.
- **Wi-Fi scan is empty:** move closer to access points, retry, and allow a scan to finish. The ESP32 2.4 GHz radio does not scan 5 GHz networks.
- **BLE scan is empty:** BLE devices may not be advertising at that moment. Retry near an advertising device. BLE addresses and names may be unavailable or randomized.
- **iPhone disconnects after saving AP credentials:** reconnect to the new SSID/password. If settings are lost, use the reset-to-defaults action or clear NVS by erasing flash and reflash.
- **Build fails:** run `pio pkg update`, check that PlatformIO has downloaded the declared library versions, and retain the compiler's first error for diagnosis. PlatformIO must have internet access on the first dependency install.

## Known limitations

- This package has not been compiled or hardware-tested in this execution environment. The exact binary size and runtime behavior are therefore unverified.
- Wi-Fi scanning is 2.4 GHz only on ESP32-WROOM-32.
- RSSI history is sampled at Wi-Fi scan intervals, not continuously.
- BLE scan metadata is limited to public advertising data exposed by NimBLE; no GATT connection or private-data access is attempted.
- The dashboard is HTTP on a local WPA2-protected AP, not HTTPS. Anyone who knows the AP password can use its local control endpoints.
- BLE and Wi-Fi share the ESP32 radio resources; simultaneous radio activity can affect scan timing and discovery counts.
- OTA firmware updating is not implemented in this release.

## Project layout

```text
ESP-MURDER/
├── data/index.html
├── include/
│   ├── ble_scanner.h
│   ├── config.h
│   ├── device_info.h
│   ├── web_server.h
│   └── wifi_scanner.h
├── src/
│   ├── ble_scanner.cpp
│   ├── device_info.cpp
│   ├── main.cpp
│   ├── web_server.cpp
│   └── wifi_scanner.cpp
├── partitions.csv
├── platformio.ini
└── README.md
```
