#ifndef ESP_WIFI_UPLOADER_ASYNC_H
#define ESP_WIFI_UPLOADER_ASYNC_H

#include <Arduino.h>
#include <ESPAsyncWebServer.h>
#include <Update.h>

// Async-server variant for applications that already own an ESPAsyncWebServer
// and Wi-Fi AP. It preserves the uploader's /update protocol without creating
// a second server or replacing the application's root route.
class EspWifiUploaderAsync {
public:
    explicit EspWifiUploaderAsync(AsyncWebServer& server);

    void begin();
    void setAuthentication(const char* username, const char* password);

private:
    AsyncWebServer& _server;
    const char* _username = nullptr;
    const char* _password = nullptr;
    bool _authenticationEnabled = false;

    bool authorized(AsyncWebServerRequest* request);
    void handleUpload(AsyncWebServerRequest* request, String filename,
                      size_t index, uint8_t* data, size_t len, bool final);
};

#endif
