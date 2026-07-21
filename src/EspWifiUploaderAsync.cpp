#include "EspWifiUploaderAsync.h"

namespace {
const char firmware_update_page[] PROGMEM = R"rawliteral(
<!DOCTYPE html><html lang="en"><head><meta charset="UTF-8">
<meta name="viewport" content="width=device-width,initial-scale=1.0">
<title>ESP32 Firmware Update</title><style>
body{font-family:Arial,sans-serif;background:linear-gradient(135deg,#667eea,#764ba2);display:grid;place-items:center;min-height:100vh;margin:0;color:#333}
.container{background:#fffffff2;padding:2rem;border-radius:15px;box-shadow:0 10px 25px #0003;text-align:center;width:min(90%,400px)}
button{background:#667eea;color:#fff;padding:10px 20px;border:0;border-radius:5px;cursor:pointer;font-size:1rem}button:disabled{background:#ccc;cursor:not-allowed}
#progress-container{width:100%;background:#e0e0e0;border-radius:5px;margin-top:1rem;display:none}#progress-bar{width:0;height:20px;background:#4caf50;border-radius:5px}#status{margin-top:1rem;font-weight:bold}
</style></head><body><div class="container"><h1>Firmware Update</h1>
<input type="file" id="file" accept=".bin"><p id="file-name">No file selected</p>
<button id="upload-btn" disabled>Upload</button><div id="progress-container"><div id="progress-bar"></div></div><p id="status"></p>
</div><script>
const input=document.getElementById('file'),button=document.getElementById('upload-btn');
input.onchange=()=>{button.disabled=!input.files.length;document.getElementById('file-name').textContent=input.files.length?input.files[0].name:'No file selected'};
button.onclick=()=>{const xhr=new XMLHttpRequest(),data=new FormData();data.append('update',input.files[0]);
xhr.upload.onprogress=e=>{if(e.lengthComputable){const p=Math.round(e.loaded/e.total*100);document.getElementById('progress-container').style.display='block';document.getElementById('progress-bar').style.width=p+'%';document.getElementById('status').textContent=p+'% uploaded... please wait'}};
xhr.onload=()=>document.getElementById('status').textContent=xhr.responseText;xhr.onerror=()=>document.getElementById('status').textContent='Upload Failed';
xhr.open('POST','/update');button.disabled=true;xhr.send(data)};
</script></body></html>
)rawliteral";
}

EspWifiUploaderAsync::EspWifiUploaderAsync(AsyncWebServer& server) : _server(server) {}

void EspWifiUploaderAsync::setAuthentication(const char* username, const char* password) {
    _username = username;
    _password = password;
    _authenticationEnabled = true;
}

bool EspWifiUploaderAsync::authorized(AsyncWebServerRequest* request) {
    if (!_authenticationEnabled || request->authenticate(_username, _password)) {
        return true;
    }
    request->requestAuthentication();
    return false;
}

void EspWifiUploaderAsync::begin() {
    _server.on("/firmware", HTTP_GET, [this](AsyncWebServerRequest* request) {
        if (!authorized(request)) return;
        request->send_P(200, "text/html", firmware_update_page);
    });

    _server.on("/update", HTTP_POST,
        [this](AsyncWebServerRequest* request) {
            if (!authorized(request)) return;
            const bool failed = Update.hasError();
            request->send(200, "text/plain", failed ? "Update Failed" : "Update Success! Rebooting...");
            if (!failed) {
                delay(250);
                ESP.restart();
            }
        },
        [this](AsyncWebServerRequest* request, String filename, size_t index,
               uint8_t* data, size_t len, bool final) {
            handleUpload(request, filename, index, data, len, final);
        });
}

void EspWifiUploaderAsync::handleUpload(AsyncWebServerRequest* request, String filename,
                                        size_t index, uint8_t* data, size_t len, bool final) {
    if (_authenticationEnabled && !request->authenticate(_username, _password)) {
        request->requestAuthentication();
        return;
    }

    if (index == 0) {
        Serial.printf("Update: %s\n", filename.c_str());
        if (!Update.begin(UPDATE_SIZE_UNKNOWN)) {
            Update.printError(Serial);
        }
    }

    if (len && Update.write(data, len) != len) {
        Update.printError(Serial);
    }

    if (final) {
        if (Update.end(true)) {
            Serial.printf("Update Success: %u bytes\n", index + len);
        } else {
            Update.printError(Serial);
        }
    }
}
