# Xiao Sense Camera Stream

ESP32-S3 camera streaming server for the **Seeed Studio XIAO ESP32S3 Sense**, built with PlatformIO and the Arduino framework.

## Features

- 📷 MJPEG video stream on port 81 (multipart/x-mixed-replace)
- 🌐 Web control panel on port 80 with glassmorphism UI
- 🎮 Live-adjust brightness, contrast, resolution, mirror, and flip
- 🌡️ Internal ESP32 temperature sensor readout
- 🔄 Anti-flicker (AEC) toggle
- 📡 mDNS advertising as `http://sense.local`

## Hardware

- **Board:** Seeed Studio XIAO ESP32S3 Sense
- **Camera:** OV2640 (via the on-board camera connector)
- **PSRAM:** Required for higher resolutions

## Pin Mapping

The camera pin assignments match the XIAO ESP32S3 Sense's built-in camera interface:

| Signal | GPIO |
|--------|------|
| XCLK   | 10   |
| SIOD   | 40   |
| SIOC   | 39   |
| Y9     | 48   |
| Y8     | 11   |
| Y7     | 12   |
| Y6     | 14   |
| Y5     | 16   |
| Y4     | 18   |
| Y3     | 17   |
| Y2     | 15   |
| VSYNC  | 38   |
| HREF   | 47   |
| PCLK   | 13   |

## Building & Flashing

1. Copy `src/wifi_config.h.example` to `src/wifi_config.h` and fill in your Wi-Fi credentials.
2. Build and flash:

```bash
pio run -t upload
pio device monitor
```

> ⚠️ **`src/wifi_config.h` is gitignored** and will never be committed. The tracked `wifi_config.h.example` serves as a template.

## Usage

1. Flash the firmware to the board.
2. The board connects to Wi-Fi (credentials set in `src/main.cpp`).
3. Open `http://sense.local` (or the IP printed to Serial).
4. Use the web UI to stream video and tweak camera settings.

## API Endpoints

| Route          | Method | Description                              |
|----------------|--------|------------------------------------------|
| `/`            | GET    | Web control panel                        |
| `/control`     | GET    | Set camera params (`?var=&val=`)         |
| `/temperature` | GET    | Internal temperature as JSON (`{c, f}`)  |
| `:81/`         | GET    | Raw MJPEG stream                         |

## License

This project is dedicated to the public domain. See `LICENSE` for details.
