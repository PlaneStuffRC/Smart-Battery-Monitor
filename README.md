# 🔋 Smart Battery Reader with M5 Dial

A compact and powerful battery monitoring solution built using the
**M5Dial (ESP32-S3)** platform. This project provides real-time battery
data visualization, making it ideal for diagnostics, testing, and
embedded system integration.

------------------------------------------------------------------------

## 🚀 Features

-   📊 Real-time battery parameter monitoring
-   🔌 Supports smart battery communication (SMBus / I2C / UART --
    configurable)
-   🖥️ Interactive UI on M5 Dial display
-   🎛️ Rotary encoder control for navigation
-   ⚡ Voltage, current, temperature, and capacity tracking
-   🧠 Designed for integration with advanced BMS systems
-   🔄 Expandable architecture (logging, WiFi, MQTT, etc.)

------------------------------------------------------------------------

## 🧰 Hardware Requirements

-   ✅ **M5Stack M5Dial (ESP32-S3)**
-   🔋 Smart Battery (SMBus / I2C compatible)
-   🔌 Connection wires / adapter for battery interface
-   (Optional) Level shifter depending on battery logic levels

------------------------------------------------------------------------

## 🔧 Software Requirements

-   Arduino IDE / PlatformIO
-   ESP32 Board Package
-   Required libraries:
    -   M5Dial
    -   Wire
    -   (Optional) SMBus / BMS-specific libraries

------------------------------------------------------------------------

## ⚙️ Installation

``` bash
git clone https://github.com/your-username/smart-battery-reader-m5dial.git
```

1.  Open the project in **Arduino IDE** or **PlatformIO**
2.  Select board: `ESP32-S3`
3.  Install required libraries
4.  Upload the code to the M5Dial

------------------------------------------------------------------------

## 🔌 Wiring Example

  M5Dial Pin   Battery Interface
  ------------ -------------------
  GPIO XX      SDA
  GPIO XX      SCL
  GND          GND

> ⚠️ Make sure voltage levels are compatible!

------------------------------------------------------------------------

## 🖥️ User Interface

-   🔄 Rotate dial → navigate between parameters
-   👆 Press button → select / change screen
-   📊 Live data displayed on circular screen

------------------------------------------------------------------------

## 📡 Supported Data (Example)

-   Battery Voltage (V)
-   Current (A)
-   Temperature (°C)
-   State of Charge (%)
-   Cycle Count
-   Remaining Capacity (mAh)

------------------------------------------------------------------------

## 🧪 Use Cases

-   🔧 Battery diagnostics & testing
-   🔋 DIY battery pack monitoring (e.g., Li-ion, LiPo)
-   🚁 RC / FPV battery analysis
-   ⚡ Integration with solar / energy systems
-   🧠 BMS development & debugging

------------------------------------------------------------------------

## 🛠️ Future Improvements

-   📶 WiFi dashboard (Home Assistant / MQTT)
-   💾 Data logging (SD card)
-   📱 Web interface
-   🔔 Alerts for critical battery conditions

------------------------------------------------------------------------

## 🤝 Contributing

Contributions are welcome!\
Feel free to open issues or submit pull requests.

------------------------------------------------------------------------

## 📜 License

MIT License

------------------------------------------------------------------------

## ⚠️ Disclaimer

This project interacts with batteries, which can be dangerous if handled
improperly.\
Use at your own risk. Always follow proper safety procedures when
working with batteries.
