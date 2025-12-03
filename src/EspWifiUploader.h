#ifndef ESP_WIFI_UPLOADER_H
#define ESP_WIFI_UPLOADER_H

#include <Arduino.h>
#include <WiFi.h>
#include <WebServer.h>
#include <Update.h>

class EspWifiUploader {
public:
    EspWifiUploader(const char* ssid, const char* password);
    void begin();
    void handle();

private:
    const char* _ssid;
    const char* _password;
    WebServer _httpServer;

    void handleRoot();
    void handleUpdate();
};

#endif
