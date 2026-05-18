#include <TB6612_ESP32.h>
#include <WiFi.h>
#include <AsyncTCP.h>
#include <ESPAsyncWebServer.h>
#include <Arduino_JSON.h>
#include <ESP32Servo.h>

#define AIN1 13 // ESP32 Pin D13 to TB6612FNG Pin AIN1
#define BIN1 16 // ESP32 Pin D12 to TB6612FNG Pin BIN1
#define AIN2 14 // ESP32 Pin D14 to TB6612FNG Pin AIN2
#define BIN2 27 // ESP32 Pin D27 to TB6612FNG Pin BIN2
#define PWMA 21 // ESP32 Pin D26 to TB6612FNG Pin PWMA
#define PWMB 26 // ESP32 Pin D25 to TB6612FNG Pin PWMB
#define STBY 33 // ESP32 Pin D33 to TB6612FNG Pin STBY

const char* ssid = "Moroz";
const char* password = "87654321";

#define RELAY_PIN 15

#define SERVO1_PIN 18
#define SERVO2_PIN 19

Servo servo1;
Servo servo2;

int speed = 255;
int direction = 0;
int servoAngle1 = 90;
int servoAngle2 = 90;

AsyncWebServer server(80);
AsyncWebSocket ws("/ws");

JSONVar readings;

const int offsetA = 1;
const int offsetB = 1;

Motor motor1 = Motor(AIN1, AIN2, PWMA, offsetA, STBY, 5000, 8, 5);
Motor motor2 = Motor(BIN1, BIN2, PWMB, offsetB, STBY, 5000, 8, 6);

const char index_html[] PROGMEM = R"rawliteral(
<!DOCTYPE HTML><html>
<meta name="viewport" content="width=device-width, initial-scale=1.0">
<style>
  body {height: 100vh; overflow: hidden; margin: 0; font-family: Arial, sans-serif;}
  .parent {
    display: grid;
    grid-template-columns: repeat(2, 1fr);
    grid-template-rows: repeat(2, 1fr);
    height: 100%;
  }
  .div1 { grid-area: 1 / 2 / 3 / 3; height: 100vh; }
  .div2 { grid-area: 1 / 1 / 3 / 2; padding: 1rem; overflow-y: auto; }

  .parent-j {
    display: grid;
    grid-template-columns: repeat(3, 1fr);
    grid-template-rows: repeat(3, 1fr);
    height: 100%;
  }
  .div-u { grid-area: 1 / 2 / 2 / 3; border: 1px solid gray; padding: 2rem 3rem; border-radius: 100% 100% 0 0; }
  .div-l { grid-area: 2 / 1 / 3 / 2; border: 1px solid gray; padding: 2.95rem 2.4rem; border-radius: 100% 0 0 100%; }
  .div-d { grid-area: 3 / 2 / 4 / 3; border: 1px solid gray; padding: 2rem 3rem; border-radius: 0 0 100% 100%; }
  .div-r { grid-area: 2 / 3 / 3 / 4; border: 1px solid gray; padding: 2.95rem 2.4rem; border-radius: 0 100% 100% 0; }
  .div-s { grid-area: 2 / 2 / 3 / 3; border: 1px solid rgb(233, 80, 80); padding: 3rem 2.3rem; }

  .servo-card {
    margin-top: 18px;
    text-align: center;
    padding: 14px;
    border: 1px solid #cfcfcf;
    border-radius: 12px;
  }
  .servo-title {
    font-size: 22px;
    margin-bottom: 10px;
    color: black;
  }
  .range-row {
    display: flex;
    justify-content: space-between;
    width: 80%;
    margin: 10px auto 0;
    color: black;
  }
  .center-btn {
    margin-top: 15px;
    font-size: 18px;
    padding: 10px 20px;
  }

  @media screen and (orientation: portrait) {
    .parent {
      grid-template-columns: 1fr;
      grid-template-rows: auto auto;
    }
    .div1 { grid-area: 2 / 1 / 3 / 2; height: auto; }
    .div2 { grid-area: 1 / 1 / 2 / 2; }
  }
</style>

<div class="parent">
  <div class="div1">
    <div class="parent-j">
      <button class="div-u" id="btn-up">F</button>
      <button class="div-l" id="btn-lt">L</button>
      <button class="div-d" id="btn-dn">B</button>
      <button class="div-r" id="btn-rt">R</button>
      <button class="div-s" id="btn-sp">STOP</button>
    </div>
  </div>

  <div class="div2">
    <div class="servo-card">
      <p class="servo-title">Servo 1 angle: <span id="servoValue1">90</span>°</p>
      <input type="range" id="servoSlider1" min="0" max="180" value="90" style="width:80%;">
      <div class="range-row">
        <span>0°</span>
        <span>90°</span>
        <span>180°</span>
      </div>
      <div style="text-align:center; margin-top:15px;">
        <button id="btn-servo-center1" class="center-btn">CENTER 1</button>
      </div>
    </div>

    <div class="servo-card">
      <p class="servo-title">Servo 2 angle: <span id="servoValue2">90</span>°</p>
      <input type="range" id="servoSlider2" min="0" max="180" value="90" style="width:80%;">
      <div class="range-row">
        <span>0°</span>
        <span>90°</span>
        <span>180°</span>
      </div>
      <div style="text-align:center; margin-top:15px;">
        <button id="btn-servo-center2" class="center-btn">CENTER 2</button>
      </div>
    </div>
  </div>
</div>

<script>
let gateway = `ws://${window.location.hostname}/ws`;
let websocket;

let servoSlider1;
let servoValue1;
let servoCenterBtn1;

let servoSlider2;
let servoValue2;
let servoCenterBtn2;

window.addEventListener("load", onLoad);

function onLoad() {
  servoSlider1 = document.getElementById("servoSlider1");
  servoValue1 = document.getElementById("servoValue1");
  servoCenterBtn1 = document.getElementById("btn-servo-center1");

  servoSlider2 = document.getElementById("servoSlider2");
  servoValue2 = document.getElementById("servoValue2");
  servoCenterBtn2 = document.getElementById("btn-servo-center2");

  initWebSocket();
  initButtons();

  servoSlider1.addEventListener("input", function () {
    const angle = parseInt(this.value);
    servoValue1.textContent = angle;
    if (websocket && websocket.readyState === WebSocket.OPEN) {
      websocket.send(JSON.stringify({ servo1: angle }));
    }
  });

  servoCenterBtn1.addEventListener("click", function () {
    servoSlider1.value = 90;
    servoValue1.textContent = 90;
    if (websocket && websocket.readyState === WebSocket.OPEN) {
      websocket.send(JSON.stringify({ servo1: 90 }));
    }
  });

  servoSlider2.addEventListener("input", function () {
    const angle = parseInt(this.value);
    servoValue2.textContent = angle;
    if (websocket && websocket.readyState === WebSocket.OPEN) {
      websocket.send(JSON.stringify({ servo2: angle }));
    }
  });

  servoCenterBtn2.addEventListener("click", function () {
    servoSlider2.value = 90;
    servoValue2.textContent = 90;
    if (websocket && websocket.readyState === WebSocket.OPEN) {
      websocket.send(JSON.stringify({ servo2: 90 }));
    }
  });
}

function initButtons() {
  document.querySelector('#btn-up').addEventListener('touchstart', ()=>{ websocket.send(JSON.stringify({dir:11})) });
  document.querySelector('#btn-up').addEventListener('touchend', ()=>{ websocket.send(JSON.stringify({dir:12})) });
  document.querySelector('#btn-dn').addEventListener('touchstart', ()=>{ websocket.send(JSON.stringify({dir:21})) });
  document.querySelector('#btn-dn').addEventListener('touchend', ()=>{ websocket.send(JSON.stringify({dir:22})) });
  document.querySelector('#btn-lt').addEventListener('touchstart', ()=>{ websocket.send(JSON.stringify({dir:31})) });
  document.querySelector('#btn-lt').addEventListener('touchend', ()=>{ websocket.send(JSON.stringify({dir:32})) });
  document.querySelector('#btn-rt').addEventListener('touchstart', ()=>{ websocket.send(JSON.stringify({dir:41})) });
  document.querySelector('#btn-rt').addEventListener('touchend', ()=>{ websocket.send(JSON.stringify({dir:42})) });
  document.querySelector('#btn-sp').addEventListener('click', ()=>{ websocket.send(JSON.stringify({dir:12})) });
}

function initWebSocket() {
  console.log('Trying to open a WebSocket connection…');
  websocket = new WebSocket(gateway);
  websocket.onopen = onOpen;
  websocket.onclose = onClose;
  websocket.onmessage = onMessage;
}

function onOpen(event) {
  console.log('Connection opened');
}

function onClose(event) {
  console.log('Connection closed');
  setTimeout(initWebSocket, 2000);
}

function onMessage(event) {
  let data = JSON.parse(event.data);

  if (data.servo1 !== undefined) {
    servoSlider1.value = data.servo1;
    servoValue1.textContent = data.servo1;
  }

  if (data.servo2 !== undefined) {
    servoSlider2.value = data.servo2;
    servoValue2.textContent = data.servo2;
  }
}
</script>
</html>
)rawliteral";

void initWiFi() {
  WiFi.mode(WIFI_STA);
  WiFi.begin(ssid, password);
  Serial.print("Connecting to WiFi ..");
  while (WiFi.status() != WL_CONNECTED) {
    Serial.print('.');
    delay(1000);
  }
  Serial.println();
  Serial.print("IP: ");
  Serial.println(WiFi.localIP());
}

void notifyClients(String sensorReadings) {
  ws.textAll(sensorReadings);
}

String getSensorReadings() {
  readings["servo1"] = String(servoAngle1);
  readings["servo2"] = String(servoAngle2);
  return JSON.stringify(readings);
}

void handleWebSocketMessage(void *arg, uint8_t *data, size_t len) {
  AwsFrameInfo *info = (AwsFrameInfo*)arg;

  if (info->final && info->index == 0 && info->len == len && info->opcode == WS_TEXT) {
    data[len] = 0;
    JSONVar myObject = JSON.parse((char*)data);

    if (myObject.hasOwnProperty("servo1")) {
      servoAngle1 = (int)myObject["servo1"];
      if (servoAngle1 < 0) servoAngle1 = 0;
      if (servoAngle1 > 180) servoAngle1 = 180;
      servo1.write(servoAngle1);
    }

    if (myObject.hasOwnProperty("servo2")) {
      servoAngle2 = (int)myObject["servo2"];
      if (servoAngle2 < 0) servoAngle2 = 0;
      if (servoAngle2 > 180) servoAngle2 = 180;
      servo2.write(servoAngle2);
    }

    if (myObject.hasOwnProperty("dir")) {
      direction = (int)myObject["dir"];
      move(direction, speed);
    }

    notifyClients(getSensorReadings());
  }
}

void move(int direction, int speed) {
  if (direction == 11) {
    forward(motor1, motor2, speed);
  }
  else if (direction == 12) {
    motor1.brake();
    motor2.brake();
  }
  else if (direction == 21) {
    back(motor1, motor2, speed);
  }
  else if (direction == 22) {
    motor1.brake();
    motor2.brake();
  }
  else if (direction == 31) {
    motor1.drive(-255);
    motor2.drive(255);
  }
  else if (direction == 32) {
    motor1.brake();
    motor2.brake();
  }
  else if (direction == 41) {
    motor1.drive(255);
    motor2.drive(-255);
  }
  else if (direction == 42) {
    motor1.brake();
    motor2.brake();
  }
}

void onEvent(AsyncWebSocket *server, AsyncWebSocketClient *client, AwsEventType type, void *arg, uint8_t *data, size_t len) {
  switch (type) {
    case WS_EVT_CONNECT:
      Serial.printf("WebSocket client #%u connected from %s\n", client->id(), client->remoteIP().toString().c_str());
      break;
    case WS_EVT_DISCONNECT:
      Serial.printf("WebSocket client #%u disconnected\n", client->id());
      break;
    case WS_EVT_DATA:
      handleWebSocketMessage(arg, data, len);
      break;
    case WS_EVT_PONG:
    case WS_EVT_ERROR:
      break;
  }
}

void initWebSocket() {
  ws.onEvent(onEvent);
  server.addHandler(&ws);
}

void setup() {
  Serial.begin(115200);
  pinMode(RELAY_PIN, OUTPUT);
  digitalWrite(RELAY_PIN, LOW);

  servo1.attach(SERVO1_PIN);
  servo2.attach(SERVO2_PIN);
  servo1.write(servoAngle1);
  servo2.write(servoAngle2);

  initWiFi();
  initWebSocket();
  server.on("/", HTTP_GET, [](AsyncWebServerRequest *request) {
    request->send_P(200, "text/html", index_html);
  });
  server.begin();
}

void loop() {
}
