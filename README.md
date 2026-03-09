# HF Propagation Display for SenseCAP Indicator D1L

A ham radio HF propagation conditions display for the Seeedstudio SenseCAP Indicator D1L.
Fetches real-time solar and band condition data from [hamqsl.com](https://www.hamqsl.com/solar.html) (N0NBH).

## Features

- **WiFi Setup via Touchscreen**: On-screen keyboard for SSID/password entry, credentials saved in NVS
- **Solar Indices**: SFI, Sunspot Number, A-Index, K-Index (color-coded)
- **Band Conditions**: 80-40m, 30-20m, 17-15m, 12-10m — Day/Night grid with color coding
- **Additional Data**: X-Ray level, Geomagnetic field, Solar wind, Signal noise
- **UTC Clock**: Real-time UTC via SNTP
- **Auto-refresh**: Data updates every 30 minutes
- **Settings Button**: Change WiFi credentials anytime from the propagation screen

## Prerequisites

- **ESP-IDF v5.1.x** (do not use other versions)
- **VSCode** with ESP-IDF extension (recommended)
- **SenseCAP Indicator D1L** hardware
- **SenseCAP Indicator SDK** cloned locally

## Setup

### 1. Clone the SenseCAP Indicator SDK

```
git clone https://github.com/Seeed-Solution/SenseCAP_Indicator_ESP32.git
```

Note the path where you cloned it (e.g., `C:\Projects\SenseCAP_Indicator_ESP32`).

### 2. Clone this repository

```
git clone <repo-url> ham_radio_assistant
cd ham_radio_assistant
```

### 3. Set the SDK path environment variable

The project references the BSP components from the SenseCAP Indicator SDK.
Set the `SEEED_SDK_PATH` environment variable to point to your cloned SDK:

**Windows (CMD):**
```
set SEEED_SDK_PATH=C:\Projects\SenseCAP_Indicator_ESP32
```

**Windows (PowerShell):**
```
$env:SEEED_SDK_PATH = "C:\Projects\SenseCAP_Indicator_ESP32"
```

**Linux/macOS:**
```
export SEEED_SDK_PATH=/path/to/SenseCAP_Indicator_ESP32
```

### 4. Build and Flash

```
idf.py build
idf.py -p COMx flash monitor
```

Replace `COMx` with your actual serial port (e.g., `COM3`).

### 5. First Boot

On first boot, the device will show a **WiFi Setup** screen:
1. Tap the SSID field and type your network name using the on-screen keyboard
2. Tap the Password field and enter your password
3. Press **CONNECT**

Credentials are saved to flash. On subsequent boots, the device connects automatically.

To change WiFi later, tap the **WiFi** button in the top-right corner of the propagation screen.

## Data Source

Solar and propagation data provided by [hamqsl.com](https://www.hamqsl.com/solar.html) (N0NBH).
Data refreshes every 30 minutes (feed updates hourly).

## Project Structure

```
├── CMakeLists.txt          # ESP-IDF project config (references SDK via SEEED_SDK_PATH)
├── partitions.csv          # Flash partition table
├── sdkconfig.defaults      # Hardware config for SenseCAP D1L
├── main/
│   ├── main.c              # App entry point, WiFi flow logic, task management
│   ├── lv_port.c / .h      # LVGL display + touch initialization
│   ├── ui.c / ui.h         # Propagation display screen
│   ├── ui_wifi.c / .h      # WiFi setup screen (SSID/password/keyboard)
│   ├── wifi.c / wifi.h     # WiFi connection + NVS credential storage
│   ├── http_fetch.c / .h   # HTTP GET + XML parsing from hamqsl.com
│   └── propagation.h       # Shared data types
└── components/             # Empty (BSP referenced via SEEED_SDK_PATH)
```

## License

This project is provided as-is for amateur radio use.
