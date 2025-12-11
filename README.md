# MeteoEsp32 - Weather Client-Server System on ESP32 (M5Stack CoreS3)

This project implements a distributed weather station system using ESP32 modules (specifically M5Stack CoreS3). It consists of a central server and two types of clients (sender and receiver).

## System Architecture

The system operates on a local network via a WiFi Access Point (SoftAP) created by the server.

### 1. Server (`server.ino`)
- **Role**: WiFi Access Point, authentication manager, and centralized data storage.
- **Hardware**: M5Stack CoreS3.
- **Features**:
  - Creates a WiFi network `ESP32-Access-Point`.
  - Manages a whitelist of devices (up to 10).
  - Manually validates pairing requests via the touchscreen/buttons.
  - Stores the last received temperature.
  - Displays logs and status on the screen.

### 2. Sender Client (`postClient.ino`)
- **Role**: Weather sensor.
- **Hardware**: M5Stack CoreS3 + DHT22 Sensor (Pin 16).
- **Features**:
  - Connects to the server's WiFi.
  - Reads temperature and humidity via the DHT22 sensor.
  - Sends data to the server.
  - Default ID: "SenderClient".

### 3. Receiver Client (`getClient.ino`)
- **Role**: Remote display.
- **Hardware**: M5Stack CoreS3.
- **Features**:
  - Connects to the server's WiFi.
  - Retrieves the last stored temperature from the server for display.
  - Default ID: "ReceiverClient".

## Installation and Configuration

### Hardware Requirements
- 3x M5Stack CoreS3 (or ESP32 compatibles with screen).
- 1x DHT22 Sensor (for the `postClient`).
- Connection cables.

### Software Configuration
The `.ino` files contain the following configurations (modifiable at the top of the file):
- **SSID**: `ESP32-Access-Point`
- **Password**: `123456789`
- **Server IP**: `192.168.4.1`

### Required Libraries
- `M5CoreS3`
- `WiFi`
- `ArduinoJson`
- `HTTPClient`
- `ESPAsyncWebServer` (for the server)
- `DHT sensor library` (for the postClient)

## Usage

### 1. Startup
1.  Upload `server.ino` to the first ESP32. It will display its IP (`192.168.4.1`).
2.  Upload `postClient.ino` to the second ESP32 (connected to the DHT22).
3.  Upload `getClient.ino` to the third ESP32.

### 2. Authentication (Pairing)
Security relies on a token system. Each client must authenticate before exchanging data.
1.  On a client, press **Button A** ("Auth").
2.  The server receives the request and displays the client ID.
3.  On the server, press **Button A** to accept (or B to reject).
4.  The client receives a unique session token.

### 3. Data Exchange
- **Send Weather (PostClient)**: Press **Button B**. Reads the DHT22 and sends the temperature to the server (`POST /temp`).
- **Receive Weather (GetClient)**: Press **Button B**. Requests the last temperature from the server (`GET /temp`).
- **Connection Test**: Press **Button C** sends a "Pressed" signal to the server.

## REST API (Server)

| Method | Endpoint | Description | Auth Required |
|--------|----------|-------------|---------------|
| `POST` | `/auth` | Pairing request. Body: `{"id": "Name"}` | No |
| `POST` | `/pressed` | Button event send. Body: `{"id": "...", "token": "...", "pressed": true}` | No (Token in body) |
| `POST` | `/temp` | Temperature send. Body: `{"temp": "25.5"}` | Yes (Header `Authorization: ID:Token`) |
| `GET` | `/temp` | Temperature retrieval. | Yes (Header `Authorization: ID:Token`) |
| `GET` | `/status` | Server status check. | No |

## Authors
Project created by HTW.
