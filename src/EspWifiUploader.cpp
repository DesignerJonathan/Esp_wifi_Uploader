#include "EspWifiUploader.h"

// HTML Content with embedded CSS and JS
const char* index_html = R"rawliteral(
<!DOCTYPE html>
<html lang="en">
<head>
    <meta charset="UTF-8">
    <meta name="viewport" content="width=device-width, initial-scale=1.0">
    <title>ESP32 Firmware Update</title>
    <style>
        body {
            font-family: 'Segoe UI', Tahoma, Geneva, Verdana, sans-serif;
            background: linear-gradient(135deg, #667eea 0%, #764ba2 100%);
            display: flex;
            justify-content: center;
            align-items: center;
            height: 100vh;
            margin: 0;
            color: #333;
        }
        .container {
            background: rgba(255, 255, 255, 0.95);
            padding: 2rem;
            border-radius: 15px;
            box-shadow: 0 10px 25px rgba(0,0,0,0.2);
            text-align: center;
            width: 90%;
            max-width: 400px;
        }
        h1 { margin-bottom: 1.5rem; color: #444; }
        .file-input-wrapper {
            position: relative;
            overflow: hidden;
            display: inline-block;
            margin-bottom: 1rem;
        }
        .file-input-wrapper input[type=file] {
            font-size: 100px;
            position: absolute;
            left: 0;
            top: 0;
            opacity: 0;
            cursor: pointer;
        }
        .btn {
            background-color: #667eea;
            color: white;
            padding: 10px 20px;
            border: none;
            border-radius: 5px;
            cursor: pointer;
            font-size: 1rem;
            transition: background 0.3s;
            display: inline-block;
        }
        .btn:hover { background-color: #5a6fd6; }
        .btn:disabled { background-color: #ccc; cursor: not-allowed; }
        #progress-container {
            width: 100%;
            background-color: #e0e0e0;
            border-radius: 5px;
            margin-top: 1rem;
            display: none;
        }
        #progress-bar {
            width: 0%;
            height: 20px;
            background-color: #4caf50;
            border-radius: 5px;
            transition: width 0.2s;
        }
        #status { margin-top: 1rem; font-weight: bold; }
    </style>
</head>
<body>
    <div class="container">
        <h1>Firmware Update</h1>
        <form id="upload_form" enctype="multipart/form-data" method="post">
            <div class="file-input-wrapper">
                <button class="btn" type="button" onclick="document.getElementById('file').click()">Select Firmware</button>
                <input type="file" name="update" id="file" accept=".bin" onchange="updateFileName()">
            </div>
            <div id="file-name" style="margin-bottom: 1rem; font-style: italic;">No file selected</div>
            <button type="button" class="btn" id="upload-btn" onclick="uploadFile()" disabled>Upload</button>
        </form>
        <div id="progress-container">
            <div id="progress-bar"></div>
        </div>
        <div id="status"></div>
    </div>

    <script>
        function updateFileName() {
            var input = document.getElementById('file');
            var fileName = document.getElementById('file-name');
            var uploadBtn = document.getElementById('upload-btn');
            if (input.files.length > 0) {
                fileName.textContent = input.files[0].name;
                uploadBtn.disabled = false;
            } else {
                fileName.textContent = "No file selected";
                uploadBtn.disabled = true;
            }
        }

        function uploadFile() {
            var fileInput = document.getElementById('file');
            var file = fileInput.files[0];
            var formdata = new FormData();
            formdata.append("update", file);
            
            var ajax = new XMLHttpRequest();
            
            ajax.upload.addEventListener("progress", progressHandler, false);
            ajax.addEventListener("load", completeHandler, false);
            ajax.addEventListener("error", errorHandler, false);
            ajax.addEventListener("abort", abortHandler, false);
            
            ajax.open("POST", "/update");
            ajax.send(formdata);
            
            document.getElementById('upload-btn').disabled = true;
            document.getElementById('progress-container').style.display = 'block';
            document.getElementById('status').innerHTML = "Uploading...";
        }

        function progressHandler(event) {
            var percent = (event.loaded / event.total) * 100;
            document.getElementById("progress-bar").style.width = Math.round(percent) + "%";
            document.getElementById("status").innerHTML = Math.round(percent) + "% uploaded... please wait";
        }

        function completeHandler(event) {
            document.getElementById("status").innerHTML = event.target.responseText;
            document.getElementById("progress-bar").style.width = "100%";
        }

        function errorHandler(event) {
            document.getElementById("status").innerHTML = "Upload Failed";
        }

        function abortHandler(event) {
            document.getElementById("status").innerHTML = "Upload Aborted";
        }
    </script>
</body>
</html>
)rawliteral";

EspWifiUploader::EspWifiUploader(const char* ssid, const char* password)
    : _ssid(ssid), _password(password), _httpServer(80) {
}

void EspWifiUploader::begin() {
    // Start Wi-Fi in AP + STA mode
    WiFi.mode(WIFI_AP_STA);
    if (WiFi.softAP(_ssid, _password)) {
        IPAddress ip = WiFi.softAPIP();
        Serial.printf("AP started. Connect to SSID \"%s\" at %s\n", _ssid, ip.toString().c_str());
    } else {
        Serial.println("AP creation failed.");
    }

    // Setup Web Server
    _httpServer.on("/", HTTP_GET, [this]() {
        handleRoot();
    });

    _httpServer.on("/update", HTTP_POST, [this]() {
        _httpServer.send(200, "text/plain", (Update.hasError()) ? "Update Failed" : "Update Success! Rebooting...");
        ESP.restart();
    }, [this]() {
        handleUpdate();
    });

    _httpServer.begin();
    Serial.println("HTTP Server ready!");
}

void EspWifiUploader::handle() {
    _httpServer.handleClient();
}

void EspWifiUploader::handleRoot() {
    _httpServer.send(200, "text/html", index_html);
}

void EspWifiUploader::handleUpdate() {
    HTTPUpload& upload = _httpServer.upload();
    if (upload.status == UPLOAD_FILE_START) {
        Serial.printf("Update: %s\n", upload.filename.c_str());
        if (!Update.begin(UPDATE_SIZE_UNKNOWN)) { // start with max available size
            Update.printError(Serial);
        }
    } else if (upload.status == UPLOAD_FILE_WRITE) {
        if (Update.write(upload.buf, upload.currentSize) != upload.currentSize) {
            Update.printError(Serial);
        }
    } else if (upload.status == UPLOAD_FILE_END) {
        if (Update.end(true)) { // true to set the size to the current progress
            Serial.printf("Update Success: %u\nRebooting...\n", upload.totalSize);
        } else {
            Update.printError(Serial);
        }
    }
}
