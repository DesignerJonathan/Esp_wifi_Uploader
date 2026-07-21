# ESP WiFi Uploader

A simple ESP32 WiFi OTA Uploader with a reactive Web UI.

## Description
This library provides a captive portal and a modern web interface to upload firmware binaries to the ESP32. It sets up a SoftAP and a Web Server to handle OTA updates.

## Installation
1. Download this library.
2. Extract it to your Arduino `libraries` folder.
3. Restart the Arduino IDE.

## Usage
Include the library in your sketch:
```cpp
#include <EspWifiUploader.h>
```

Initialize the uploader with your desired SSID and Password:
```cpp
EspWifiUploader uploader("MyESP32", "password123");
```

In `setup()`, start the uploader:
```cpp
void setup() {
  Serial.begin(115200);
  uploader.begin();
}
```

In `loop()`, handle the client requests:
```cpp
void loop() {
  uploader.handle();
}
```

## Features
- Modern, responsive Web UI.
- Progress bar for upload status.
- Automatic reboot after successful update.

## AsyncWebServer variant

For projects that already use `ESPAsyncWebServer`, use the side-by-side
`EspWifiUploaderAsync` class. It registers the uploader on the existing
server, so it does not create a second server or replace the application's
root route:

```cpp
#include <EspWifiUploaderAsync.h>

AsyncWebServer server(80);
EspWifiUploaderAsync uploader(server);

void setup() {
  uploader.begin();
  server.begin();
}
```

The update page is available at `/firmware` and the firmware upload endpoint
is `/update`.
