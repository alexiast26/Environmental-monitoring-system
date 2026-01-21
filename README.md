# Zynq-7000 IoT Sensor Monitoring System

This project implements an IoT monitoring system integrated on the **Xilinx Zynq-7000 SoC** platform. The system collects telemetry data and serves it via an interactive web page using an **ESP8266 (ESP-01)** WiFi module, configured as an independent Access Point.

## Technical Features

* **SoC Architecture**: Leverages the integrated ARM Cortex-A9 processor for control logic and HTTP content serving.
* **Ambient Light Sensing**: Real-time light intensity monitoring using the **Pmod ALS** via the SPI protocol.
* **WiFi Communication**: ESP8266 integration via the AT instruction set, managing TCP/IP connections on port 80.
* **Advanced UART Protocol**: Custom C driver featuring *Inter-character Timeout* logic for precise synchronization of asynchronous data streams.
* **Hardware Flow Control**: Active management of the 64-byte hardware FIFO buffer to prevent data loss at a 115200 baud rate.

## Sensor Integration (Pmod ALS)

The system utilizes the **Digilent Pmod ALS**, which features a Texas Instruments **ADC081S021** 8-bit Analog-to-Digital Converter.

* **Protocol**: SPI (Serial Peripheral Interface).
* **Data Extraction**: The sensor provides a 16-bit word where the middle 8 bits represent the light level. The driver performs a bit-shift operation (`>> 4`) and applies a mask (`0x00FF`) to retrieve the 8-bit luminosity value.
* **Dynamic Thresholding**: The software categorizes light intensity into states: `DARK`, `DIM`, `BRIGHT`, and `VERY BRIGHT`, which are displayed on the web dashboard.

## Technology Stack

* **Hardware**: Xilinx Zynq-7000 SoC (Zybo Z7 / ZedBoard), ESP8266 (ESP-01), Pmod ALS.
* **Software**: Xilinx Vitis (C Language), Vivado (Hardware Design).
* **Protocols**: SPI (Sensor), UART (AT Commands), TCP/IP, HTTP.

## Main Modules

| Function | Description |
| :--- | :--- |
| `read_als()` | Communicates with the Pmod ALS via SPI and extracts the 8-bit light intensity value. |
| `send_command_esp()` | Manages buffer clearing and transmission of AT commands. |
| `read_esp_response()` | Implements active listening with adaptive timeout to capture `OK` or `+IPD` responses. |
| `check_http_request()` | Scans traffic for the data identifier and extracts the connection ID using `sscanf`. |
| `send_html_page()` | Dynamically builds the HTML response with live sensor data and transmits it to the client. |

##  Setup and Installation

1.  **Hardware**: 
    * Connect the **ESP-01** to the PMOD port defined in your `.xdc` file (e.g., JE1).
    * Connect the **Pmod ALS** to the SPI-configured PMOD port (e.g., JA1).
2.  **Vitis/SDK**: Import the sources and ensure `SPI_DEVICE_ID` and `UART_DEVICE_ID` match your Vivado hardware wrapper.
3.  **Connection**:
    * Search for the WiFi network `ALS_Sensor_IoT`.
    * Enter the password `sensor1234`.
    * Access `http://192.168.4.1` in your browser.
