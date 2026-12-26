
#include <ESP8266WiFi.h>
#include <ESP8266WebServer.h>
#include <ESP8266mDNS.h>
#include <math.h>

// =================================
// WIFI SETTINGS
// =================================

const char* ssid = "Mokhaberat-551841";
const char* password = "1789817179";

// =================================
// RGB PINS
// =================================

// نگاشت تأییدشده با تست لامپ
#define GREEN_PIN 14
#define BLUE_PIN  12
#define RED_PIN   13

// =================================
// RELAY PINS
// =================================

#define RELAY1_PIN 5
#define RELAY2_PIN 4

// =================================
// RGB CALIBRATION
// =================================

float GAMMA_VALUE = 2.2;

float RED_GAIN   = 0.9;
float GREEN_GAIN = 0.92;
float BLUE_GAIN  = 1.0;

int redValue = 255;
int greenValue = 255;
int blueValue = 255;

int brightness = 255;

bool rgbPower = true;
bool relay1On = false;
bool relay2On = false;

// =================================
// SERVER
// =================================

ESP8266WebServer server(80);

// =================================
// GAMMA CORRECTION
// =================================

int gammaCorrect(int value, float gain) {
  float normalized = value / 255.0;
  float corrected = pow(normalized, GAMMA_VALUE);

  int output = corrected * 1023.0 * gain;

  return constrain(output, 0, 1023);
}

// =================================
// UPDATE RGB
// =================================

void updateRGB() {

  int r = (redValue * brightness) / 255;
  int g = (greenValue * brightness) / 255;
  int b = (blueValue * brightness) / 255;

  if (!rgbPower) {
    r = 0;
    g = 0;
    b = 0;
  }

  // GPIO14 = GREEN
  // GPIO12 = BLUE
  // GPIO13 = RED

  analogWrite(GREEN_PIN, gammaCorrect(g, GREEN_GAIN));
  analogWrite(BLUE_PIN,  gammaCorrect(b, BLUE_GAIN));
  analogWrite(RED_PIN,   gammaCorrect(r, RED_GAIN));
}

// =================================
// UPDATE RELAYS
// =================================

void updateRelays() {
  digitalWrite(RELAY1_PIN, relay1On ? HIGH : LOW);
  digitalWrite(RELAY2_PIN, relay2On ? HIGH : LOW);
}

// =================================
// HTML PAGE
// =================================

const char webpage[] PROGMEM = R"rawliteral(

<!DOCTYPE html>
<html>
<head>
<meta charset="UTF-8">
<meta name="viewport" content="width=device-width, initial-scale=1">

<title>RGB Smart Lamp</title>

<style>

* {
  box-sizing: border-box;
}

body {
  margin: 0;
  padding: 20px;
  background: #10131c;
  color: white;
  font-family: Arial, sans-serif;
  text-align: center;
}

.container {
  max-width: 450px;
  margin: auto;
}

h1 {
  font-size: 25px;
  margin-bottom: 8px;
}

.subtitle {
  color: #9da7bb;
  margin-bottom: 25px;
}

.card {
  background: #1b2130;
  padding: 20px;
  border-radius: 18px;
  margin-bottom: 18px;
}

canvas {
  width: 100%;
  max-width: 300px;
  height: auto;
  cursor: crosshair;
  touch-action: none;
}

input[type=range] {
  width: 100%;
  margin: 18px 0;
  accent-color: #8b5cf6;
}

button {
  border: none;
  border-radius: 12px;
  padding: 13px 20px;
  font-size: 15px;
  font-weight: bold;
  cursor: pointer;
  margin: 5px;
}

.on {
  background: #16a34a;
  color: white;
}

.off {
  background: #dc2626;
  color: white;
}

.relay {
  background: #334155;
  color: white;
}

.status {
  color: #aab4c8;
  font-size: 14px;
  margin-top: 10px;
}

.colorPreview {
  width: 45px;
  height: 45px;
  border-radius: 50%;
  margin: 10px auto;
  border: 3px solid white;
}

</style>
</head>

<body>

<div class="container">

<h1>RGB SMART LAMP</h1>
<div class="subtitle">ESP8266 Wireless Controller</div>

<div class="card">

<h3>COLOR CONTROL</h3>

<canvas id="wheel" width="300" height="300"></canvas>

<div class="colorPreview" id="preview"></div>

<h3>Brightness</h3>

<input type="range" min="0" max="255"
value="255" id="brightness">

<p id="brightnessValue">100%</p>

<button class="on" onclick="powerControl(1)">
RGB ON
</button>

<button class="off" onclick="powerControl(0)">
RGB OFF
</button>

<div class="status" id="rgbStatus">
RGB READY
</div>

</div>

<div class="card">

<h3>RELAY CONTROL</h3>

<p id="relay1Status">RELAY 1: OFF</p>

<button class="on"
onclick="controlRelay(1,1)">
RELAY 1 ON
</button>

<button class="off"
onclick="controlRelay(1,0)">
RELAY 1 OFF
</button>

<hr>

<p id="relay2Status">RELAY 2: OFF</p>

<button class="on"
onclick="controlRelay(2,1)">
RELAY 2 ON
</button>

<button class="off"
onclick="controlRelay(2,0)">
RELAY 2 OFF
</button>

</div>

<div class="status">
ESP8266 | HTTP LOCAL CONTROL
</div>

</div>

<script>

const canvas = document.getElementById("wheel");
const ctx = canvas.getContext("2d");

const center = 150;
const radius = 140;

let selectedColor = {
  r: 255,
  g: 0,
  b: 0
};

let currentBrightness = 255;

function drawWheel() {

  const image = ctx.createImageData(300, 300);

  for (let y = 0; y < 300; y++) {
    for (let x = 0; x < 300; x++) {

      let dx = x - center;
      let dy = y - center;

      let distance = Math.sqrt(dx*dx + dy*dy);
      let angle = Math.atan2(dy, dx);

      let index = (y * 300 + x) * 4;

      if (distance <= radius) {

        let hue = (angle * 180 / Math.PI + 360) % 360;
        let saturation = distance / radius;

        let rgb = hsvToRgb(hue, saturation, 1);

        image.data[index] = rgb.r;
        image.data[index+1] = rgb.g;
        image.data[index+2] = rgb.b;
        image.data[index+3] = 255;

      } else {
        image.data[index+3] = 0;
      }
    }
  }

  ctx.putImageData(image, 0, 0);
}

function hsvToRgb(h, s, v) {

  let f = (n, k = (n + h / 60) % 6) =>
    v - v * s * Math.max(
      Math.min(k, 4-k, 1), 0
    );

  return {
    r: Math.round(f(5) * 255),
    g: Math.round(f(3) * 255),
    b: Math.round(f(1) * 255)
  };
}

function selectColor(event) {

  const rect = canvas.getBoundingClientRect();

  const x = (event.clientX - rect.left) *
            (canvas.width / rect.width);

  const y = (event.clientY - rect.top) *
            (canvas.height / rect.height);

  const dx = x - center;
  const dy = y - center;

  if (Math.sqrt(dx*dx + dy*dy) > radius) return;

  let angle = Math.atan2(dy, dx);
  let hue = (angle * 180 / Math.PI + 360) % 360;

  let saturation = Math.sqrt(dx*dx + dy*dy) / radius;

  selectedColor = hsvToRgb(hue, saturation, 1);

  document.getElementById("preview").style.background =
    `rgb(${selectedColor.r},${selectedColor.g},${selectedColor.b})`;

  sendColor();
}

async function sendColor() {

  const url =
    `/api/color?r=${selectedColor.r}` +
    `&g=${selectedColor.g}` +
    `&b=${selectedColor.b}` +
    `&brightness=${currentBrightness}`;

  try {
    const response = await fetch(url);

    if (!response.ok) throw new Error();

    document.getElementById("rgbStatus").innerText =
      "COLOR UPDATED";

  } catch(e) {
    document.getElementById("rgbStatus").innerText =
      "CONNECTION ERROR";
  }
}

canvas.addEventListener("pointerdown", event => {
  canvas.setPointerCapture(event.pointerId);
  selectColor(event);
});

canvas.addEventListener("pointermove", event => {
  if (event.buttons) selectColor(event);
});

document.getElementById("brightness")
.addEventListener("input", event => {

  currentBrightness = Number(event.target.value);

  document.getElementById("brightnessValue").innerText =
    Math.round(currentBrightness / 255 * 100) + "%";

  sendColor();
});

async function powerControl(state) {

  try {

    const response = await fetch(
      `/api/power?state=${state}`
    );

    if (!response.ok) throw new Error();

    document.getElementById("rgbStatus").innerText =
      state ? "RGB ON" : "RGB OFF";

  } catch(e) {
    document.getElementById("rgbStatus").innerText =
      "CONNECTION ERROR";
  }
}

async function controlRelay(relay, state) {

  try {

    const response = await fetch(
      `/api/relay${relay}?state=${state}`
    );

    if (!response.ok) throw new Error();

    document.getElementById(`relay${relay}Status`)
      .innerText =
      `RELAY ${relay}: ${state ? "ON" : "OFF"}`;

  } catch(e) {

    document.getElementById(`relay${relay}Status`)
      .innerText = "CONNECTION ERROR";
  }
}

drawWheel();

</script>

</body>
</html>

)rawliteral";

// =================================
// API ROUTES
// =================================

void setupRoutes() {

  server.on("/", HTTP_GET, []() {
    server.send_P(200, "text/html", webpage);
  });

  // RGB COLOR

  server.on("/api/color", HTTP_GET, []() {

    if (server.hasArg("r"))
      redValue = constrain(server.arg("r").toInt(), 0, 255);

    if (server.hasArg("g"))
      greenValue = constrain(server.arg("g").toInt(), 0, 255);

    if (server.hasArg("b"))
      blueValue = constrain(server.arg("b").toInt(), 0, 255);

    if (server.hasArg("brightness"))
      brightness = constrain(
        server.arg("brightness").toInt(), 0, 255
      );

    updateRGB();

    server.send(200, "text/plain", "COLOR OK");
  });

  // RGB POWER

  server.on("/api/power", HTTP_GET, []() {

    if (server.hasArg("state")) {
      rgbPower = server.arg("state").toInt() == 1;
    }

    updateRGB();

    server.send(200, "text/plain", "POWER OK");
  });

  // RELAY 1

  server.on("/api/relay1", HTTP_GET, []() {

    if (server.hasArg("state")) {
      relay1On = server.arg("state").toInt() == 1;
    }

    updateRelays();

    server.send(200, "text/plain", "RELAY 1 OK");
  });

  // RELAY 2

  server.on("/api/relay2", HTTP_GET, []() {

    if (server.hasArg("state")) {
      relay2On = server.arg("state").toInt() == 1;
    }

    updateRelays();

    server.send(200, "text/plain", "RELAY 2 OK");
  });

  server.onNotFound([]() {
    server.send(404, "text/plain", "NOT FOUND");
  });
}

// =================================
// WIFI CONNECTION
// =================================

void connectWiFi() {

  WiFi.mode(WIFI_STA);
  WiFi.persistent(false);
  WiFi.setAutoReconnect(true);

  WiFi.begin(ssid, password);

  Serial.print("Connecting to building WiFi");

  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }

  Serial.println();
  Serial.println("WiFi Connected!");

  Serial.print("IP Address: ");
  Serial.println(WiFi.localIP());

  if (MDNS.begin("rgblamp")) {
    Serial.println("mDNS Started");
    Serial.println("http://rgblamp.local");
  }
}

// =================================
// SETUP
// =================================

void setup() {

  Serial.begin(115200);

  // RGB OUTPUTS

  pinMode(RED_PIN, OUTPUT);
  pinMode(GREEN_PIN, OUTPUT);
  pinMode(BLUE_PIN, OUTPUT);

  analogWriteRange(1023);
  analogWriteFreq(1000);

  // RELAY OUTPUTS

  pinMode(RELAY1_PIN, OUTPUT);
  pinMode(RELAY2_PIN, OUTPUT);

  relay1On = false;
  relay2On = false;

  rgbPower = false;

  updateRGB();
  updateRelays();

  // WIFI

  connectWiFi();

  // SERVER

  setupRoutes();

  server.begin();

  Serial.println("HTTP SERVER STARTED");
}

// =================================
// LOOP
// =================================

void loop() {

  server.handleClient();

  MDNS.update();

  // Reconnect if WiFi is disconnected
  static unsigned long lastCheck = 0;

  if (millis() - lastCheck > 5000) {

    lastCheck = millis();

    if (WiFi.status() != WL_CONNECTED) {
      Serial.println("WiFi Disconnected - Reconnecting");
      WiFi.reconnect();
    }
  }
}
