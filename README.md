# HF Propagation Display for SenseCAP Indicator D1L

A ham radio HF propagation conditions display for the Seeedstudio SenseCAP Indicator D1L.
Fetches real-time solar and band condition data from [hamqsl.com](https://www.hamqsl.com/solar.html) (N0NBH).

## Features

- **Solar Indices**: SFI, Sunspot Number, A-Index, K-Index (color-coded)
- **Band Conditions**: 80-40m, 30-20m, 17-15m, 12-10m — Day/Night grid with color coding
- **Additional Data**: X-Ray level, Geomagnetic field, Solar wind, Signal noise
- **UTC Clock**: Real-time UTC via SNTP
- **Auto-refresh**: Data updates every 30 minutes

## Prerequisites

- **ESP-IDF v5.1.x** (do not use other versions)
- **VSCode** with ESP-IDF extension (recommended)
- **SenseCAP Indicator D1L** hardware

## Setup

### 1. Clone this repository

```
git clone <repo-url> ham_radio_assistant
cd ham_radio_assistant
```

### 2. Add BSP Component

Copy the BSP components from the official SenseCAP Indicator SDK into this project:

1. Clone or download [SenseCAP_Indicator_ESP32](https://github.com/Seeed-Solution/SenseCAP_Indicator_ESP32)
2. Copy the entire `components/` folder from `examples/indicator_basis/components/` into this project's `components/` directory

Your `components/` folder should contain the BSP component(s) that provide display initialization (ST7701), touch input, and LVGL integration.

### 3. Configure WiFi

```
idf.py menuconfig
```

Navigate to **"HF Propagation Display Configuration"** and set:
- **WiFi SSID**: Your network name
- **WiFi Password**: Your network password

### 4. Build and Flash

```
idf.py build
idf.py -p COMx flash monitor
```

Replace `COMx` with your actual serial port (e.g., `COM3`).

## Data Source

Solar and propagation data provided by [hamqsl.com](https://www.hamqsl.com/solar.html) (N0NBH).
Data refreshes every 30 minutes (feed updates hourly).

## Project Structure

```
├── CMakeLists.txt          # ESP-IDF project config
├── partitions.csv          # Flash partition table
├── sdkconfig.defaults      # Hardware config for SenseCAP D1L
├── main/
│   ├── main.c              # App entry point, task management
│   ├── ui.c / ui.h         # LVGL display layout
│   ├── wifi.c / wifi.h     # WiFi STA connection
│   ├── http_fetch.c / .h   # HTTP GET + XML parsing
│   ├── propagation.h       # Shared data types
│   └── Kconfig.projbuild   # WiFi menuconfig options
└── components/             # BSP from SenseCAP SDK (see setup)
```

## License

This project is provided as-is for amateur radio use.
