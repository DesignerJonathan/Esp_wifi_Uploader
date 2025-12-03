#include <EspWifiUploader.h>

// —— Wi-Fi OTA Update Settings ——
const char* ap_ssid     = "FIFEX-RFIDREADER";   // Base SSID
const char* ap_password = "letmein123";    // Password for AP

EspWifiUploader uploader(ap_ssid, ap_password);

void setup() {
  Serial.begin(115200);
  uploader.begin();
}

void loop() {
  uploader.handle();
}
