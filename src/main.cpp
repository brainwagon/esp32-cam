#include <Arduino.h>
#include <WiFi.h>
#include <WebServer.h>
#include <ESPmDNS.h>
#include "esp_camera.h"
#include "wifi_config.h"

WebServer server(80);
bool stream_enabled = true;

// Camera pins for Seeed Studio XIAO ESP32S3 Sense
#define PWDN_GPIO_NUM  -1
#define RESET_GPIO_NUM -1
#define XCLK_GPIO_NUM  10
#define SIOD_GPIO_NUM  40
#define SIOC_GPIO_NUM  39
#define Y9_GPIO_NUM    48
#define Y8_GPIO_NUM    11
#define Y7_GPIO_NUM    12
#define Y6_GPIO_NUM    14
#define Y5_GPIO_NUM    16
#define Y4_GPIO_NUM    18
#define Y3_GPIO_NUM    17
#define Y2_GPIO_NUM    15
#define VSYNC_GPIO_NUM 38
#define HREF_GPIO_NUM  47
#define PCLK_GPIO_NUM  13

void initCamera() {
  camera_config_t config;
  config.ledc_channel = LEDC_CHANNEL_0;
  config.ledc_timer = LEDC_TIMER_0;
  config.pin_d0 = Y2_GPIO_NUM;
  config.pin_d1 = Y3_GPIO_NUM;
  config.pin_d2 = Y4_GPIO_NUM;
  config.pin_d3 = Y5_GPIO_NUM;
  config.pin_d4 = Y6_GPIO_NUM;
  config.pin_d5 = Y7_GPIO_NUM;
  config.pin_d6 = Y8_GPIO_NUM;
  config.pin_d7 = Y9_GPIO_NUM;
  config.pin_xclk = XCLK_GPIO_NUM;
  config.pin_pclk = PCLK_GPIO_NUM;
  config.pin_vsync = VSYNC_GPIO_NUM;
  config.pin_href = HREF_GPIO_NUM;
  config.pin_sccb_sda = SIOD_GPIO_NUM;
  config.pin_sccb_scl = SIOC_GPIO_NUM;
  config.pin_pwdn = PWDN_GPIO_NUM;
  config.pin_reset = RESET_GPIO_NUM;
  config.xclk_freq_hz = 20000000;
  config.frame_size = FRAMESIZE_VGA;
  config.pixel_format = PIXFORMAT_JPEG;
  config.grab_mode = CAMERA_GRAB_WHEN_EMPTY;
  config.fb_location = CAMERA_FB_IN_PSRAM;
  config.jpeg_quality = 12;
  config.fb_count = 1;

  if(psramFound()){
    config.jpeg_quality = 10;
    config.fb_count = 2;
    config.grab_mode = CAMERA_GRAB_LATEST;
  } else {
    config.frame_size = FRAMESIZE_SVGA;
    config.fb_location = CAMERA_FB_IN_DRAM;
  }

  // Initialize the camera
  esp_err_t err = esp_camera_init(&config);
  if (err != ESP_OK) {
    Serial.printf("Camera init failed with error 0x%x", err);
    return;
  }
}

void streamTask(void * pvParameters) {
  WiFiServer streamServer(81);
  streamServer.begin();
  
  while (true) {
    WiFiClient client = streamServer.available();
    if (client) {
      String response = "HTTP/1.1 200 OK\r\n";
      response += "Access-Control-Allow-Origin: *\r\n";
      response += "Content-Type: multipart/x-mixed-replace; boundary=frame\r\n\r\n";
      client.print(response);
      
      while (client.connected()) {
        if (!stream_enabled) {
          vTaskDelay(100 / portTICK_PERIOD_MS);
          continue;
        }
        
        camera_fb_t * fb = esp_camera_fb_get();
        if (!fb) {
          vTaskDelay(100 / portTICK_PERIOD_MS);
          continue;
        }
        
        response = "--frame\r\n";
        response += "Content-Type: image/jpeg\r\n";
        response += "Content-Length: " + String(fb->len) + "\r\n\r\n";
        client.print(response);
        client.write((const uint8_t *)fb->buf, fb->len);
        client.print("\r\n");
        
        esp_camera_fb_return(fb);
      }
      client.stop();
    }
    vTaskDelay(10 / portTICK_PERIOD_MS);
  }
}

void handleTemperature() {
  float tempC = temperatureRead();
  float tempF = (tempC * 9.0 / 5.0) + 32.0;
  
  String json = "{\"c\":" + String(tempC, 1) + ",\"f\":" + String(tempF, 1) + "}";
  server.send(200, "application/json", json);
}

void handleControl() {
  if (!server.hasArg("var") || !server.hasArg("val")) {
    server.send(400, "text/plain", "Missing args");
    return;
  }
  String var = server.arg("var");
  int val = server.arg("val").toInt();
  
  sensor_t * s = esp_camera_sensor_get();
  if (!s) {
    server.send(500, "text/plain", "Camera not found");
    return;
  }
  
  if (var == "brightness") s->set_brightness(s, val);
  else if (var == "contrast") s->set_contrast(s, val);
  else if (var == "hmirror") s->set_hmirror(s, val);
  else if (var == "vflip") s->set_vflip(s, val);
  else if (var == "flicker") s->set_aec2(s, val); 
  else if (var == "framesize") {
    framesize_t fs = FRAMESIZE_VGA;
    if (val == 0) fs = FRAMESIZE_QVGA;
    else if (val == 1) fs = FRAMESIZE_VGA;
    else if (val == 2) fs = FRAMESIZE_SVGA;
    else if (val == 3) fs = FRAMESIZE_XGA;
    else if (val == 4) fs = FRAMESIZE_UXGA;
    s->set_framesize(s, fs);
  }
  else if (var == "stream") {
    stream_enabled = (val == 1);
  }
  
  server.send(200, "text/plain", "OK");
}

void handleRoot() {
  String html = R"rawliteral(
<!DOCTYPE html>
<html lang="en">
<head>
    <meta charset="UTF-8">
    <meta name="viewport" content="width=device-width, initial-scale=1.0">
    <title>Xiao Sense Camera</title>
    <style>
        @import url('https://fonts.googleapis.com/css2?family=Inter:wght@400;600&display=swap');
        body {
            font-family: 'Inter', sans-serif;
            background: linear-gradient(135deg, #0f2027, #203a43, #2c5364);
            color: #ffffff;
            display: flex;
            justify-content: center;
            align-items: center;
            min-height: 100vh;
            margin: 0;
            padding: 20px;
        }
        .card {
            background: rgba(255, 255, 255, 0.1);
            padding: 30px;
            border-radius: 20px;
            box-shadow: 0 8px 32px 0 rgba(0, 0, 0, 0.37);
            backdrop-filter: blur(10px);
            -webkit-backdrop-filter: blur(10px);
            border: 1px solid rgba(255, 255, 255, 0.18);
            text-align: center;
            display: flex;
            flex-direction: column;
            align-items: center;
            width: 100%;
            max-width: 640px;
        }
        h1 {
            font-size: 2.2rem;
            margin-bottom: 15px;
            background: -webkit-linear-gradient(#00f2fe, #4facfe);
            -webkit-background-clip: text;
            -webkit-text-fill-color: transparent;
        }
        .stream-container {
            margin-top: 10px;
            border-radius: 10px;
            overflow: hidden;
            box-shadow: 0 4px 15px rgba(0,0,0,0.5);
            width: 100%;
        }
        img {
            width: 100%;
            height: auto;
            display: block;
        }
        .controls {
            margin-top: 20px;
            display: grid;
            grid-template-columns: 1fr 1fr;
            gap: 15px;
            width: 100%;
        }
        .control-group {
            background: rgba(0,0,0,0.2);
            padding: 15px;
            border-radius: 10px;
            display: flex;
            flex-direction: column;
            align-items: center;
            justify-content: center;
        }
        .control-group label {
            margin-bottom: 10px;
            font-weight: 600;
            font-size: 0.9rem;
            color: #e2e8f0;
        }
        input[type=range] {
            width: 100%;
            cursor: pointer;
        }
        input[type=checkbox] {
            transform: scale(1.5);
            cursor: pointer;
            accent-color: #4facfe;
        }
        .status {
            display: inline-block;
            margin-top: 20px;
            padding: 10px 20px;
            border-radius: 50px;
            background: rgba(16, 185, 129, 0.2);
            color: #34d399;
            font-weight: 600;
            letter-spacing: 1px;
            border: 1px solid rgba(16, 185, 129, 0.4);
        }
    </style>
</head>
<body>
    <div class="card">
        <h1>Xiao Sense Camera Stream</h1>
        <div class="stream-container">
            <img id="stream-img" alt="Camera Stream">
        </div>

        <div id="temperature-display" style="margin-top: 15px; background: rgba(0,0,0,0.3); padding: 10px 20px; border-radius: 10px; font-weight: 600; color: #fbbf24; border: 1px solid rgba(251, 191, 36, 0.3);">
            🌡️ Internal Temp: <span id="temp-c">--</span>°C / <span id="temp-f">--</span>°F
        </div>
        
        <div class="controls">
            <div class="control-group">
                <label>Brightness</label>
                <input type="range" id="brightness" min="-2" max="2" value="0" onchange="updateConfig(this.id, this.value)">
            </div>
            <div class="control-group">
                <label>Contrast</label>
                <input type="range" id="contrast" min="-2" max="2" value="0" onchange="updateConfig(this.id, this.value)">
            </div>
            <div class="control-group">
                <label>Stream Enabled</label>
                <input type="checkbox" id="stream" onchange="updateConfig(this.id, this.checked ? 1 : 0)" checked>
            </div>
            <div class="control-group">
                <label>Anti-Flicker (AEC)</label>
                <input type="checkbox" id="flicker" onchange="updateConfig(this.id, this.checked ? 1 : 0)" checked>
            </div>
            <div class="control-group">
                <label>Resolution</label>
                <select id="framesize" onchange="updateConfig(this.id, this.value)" style="width:100%; padding: 5px; border-radius: 5px; background: rgba(255,255,255,0.8); border: none; font-weight: 600; color: #333;">
                    <option value="0">QVGA (320x240)</option>
                    <option value="1" selected>VGA (640x480)</option>
                    <option value="2">SVGA (800x600)</option>
                    <option value="3">XGA (1024x768)</option>
                    <option value="4">UXGA (1600x1200)</option>
                </select>
            </div>
            <div class="control-group" style="flex-direction: row; gap: 20px; justify-content: space-around;">
                <div style="display:flex; flex-direction:column; align-items:center;">
                    <label>H-Flip</label>
                    <input type="checkbox" id="hmirror" onchange="updateConfig(this.id, this.checked ? 1 : 0)">
                </div>
                <div style="display:flex; flex-direction:column; align-items:center;">
                    <label>V-Flip</label>
                    <input type="checkbox" id="vflip" onchange="updateConfig(this.id, this.checked ? 1 : 0)">
                </div>
            </div>
        </div>

        <div class="status">● LIVE</div>
    </div>
    <script>
        document.getElementById('stream-img').src = `http://${window.location.hostname}:81/`;
        function updateConfig(varName, val) {
            fetch(`/control?var=${varName}&val=${val}`)
                .then(response => console.log(`${varName} set to ${val}`))
                .catch(error => console.error('Error:', error));
        }

        setInterval(() => {
            fetch('/temperature')
                .then(res => res.json())
                .then(data => {
                    document.getElementById('temp-c').innerText = data.c;
                    document.getElementById('temp-f').innerText = data.f;
                })
                .catch(err => console.error(err));
        }, 1000);
    </script>
</body>
</html>
  )rawliteral";
  
  server.send(200, "text/html", html);
}

void setup() {
  Serial.begin(115200);
  delay(1000);
  
  initCamera();
  
  Serial.println("Connecting to WiFi...");
  WiFi.begin(ssid, password);
  
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  
  Serial.println("");
  Serial.println("WiFi connected");
  Serial.print("IP address: ");
  Serial.println(WiFi.localIP());
  
  if (MDNS.begin("sense")) {
    Serial.println("MDNS responder started at http://sense.local");
  }

  server.on("/", handleRoot);
  server.on("/control", handleControl);
  server.on("/temperature", handleTemperature);
  
  server.begin();
  MDNS.addService("http", "tcp", 80);
  Serial.println("HTTP server started");
  
  // Start the video stream on a separate FreeRTOS task so it doesn't block the WebServer
  xTaskCreatePinnedToCore(streamTask, "StreamTask", 4096, NULL, 1, NULL, 1);
}

void loop() {
  server.handleClient();
}
