#include <EspWifiUploader.h>

// —— Wi-Fi OTA Update Settings ——
const char* ap_ssid     = "MyEsp32Updater";   // Base SSID
const char* ap_password = "password123";      // Password for AP

EspWifiUploader uploader(ap_ssid, ap_password);

void setup() {
  Serial.begin(115200);
  
  // Initialize the uploader
  uploader.begin();
  
  Serial.println("Setup done.");
}

void loop() {
  // Handle OTA update requests
  uploader.handle();
}
