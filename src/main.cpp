#include <WiFi.h>
#include <WebServer.h>
#include <DHT.h>
#include <ESPmDNS.h>

// Define pins
#define motor1A 16
#define motor2A 17
#define LED_PIN 5
#define DHT_PIN 18
#define LIGHT_SENSOR_PIN 32

// Define DHT sensor type
#define DHT_TYPE DHT11

// Create objects
DHT dht(DHT_PIN, DHT_TYPE);
WebServer server(80);

// Store current states
bool fanState = false;
bool ledState = false;
float temperature = 0;
float humidity = 0;
int lightLevel = 0;

// PWM configuration
const int freq = 5000;
const int resolution = 8;
const int fanChannel1 = 0;
const int fanChannel2 = 1;

// connection to WiFi router configuration
const char* ssid = "TP-Link_F883";
const char* password = "nyD8ZSx3";
// WiFi hotspot configuration
const char* ap_ssid = "ESP32-Control";
const char* ap_password = "12345678";

void updateSensorData();
void handleRoot();
void handleControl();
void handleData();

void setup() {
  Serial.begin(115200);

  // Configure PWM
  ledcSetup(fanChannel1, freq, resolution);
  ledcSetup(fanChannel2, freq, resolution);
  ledcAttachPin(motor1A, fanChannel1);
  ledcAttachPin(motor2A, fanChannel2);

  // Initialize pins
  pinMode(LED_PIN, OUTPUT);
  pinMode(LIGHT_SENSOR_PIN, INPUT);

  // Initialize sensors
  dht.begin();

  // Initialize device states
  ledcWrite(fanChannel1, 0);
  ledcWrite(fanChannel2, 0);
  digitalWrite(LED_PIN, LOW);

  // Connect to router (Station Mode)
  WiFi.mode(WIFI_AP_STA);
  WiFi.begin(ssid, password);

  Serial.print("Connecting to WiFi");

  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println();
  Serial.println("Connected to router");
  Serial.print("Station IP: ");
  Serial.println(WiFi.localIP());

  // Create WiFi hotspot (AP Mode)
  WiFi.softAP(ap_ssid, ap_password);
  IPAddress IP = WiFi.softAPIP();
  Serial.print("AP IP address: ");
  Serial.println(IP);

  MDNS.begin("esp32");

  // Set server routes
  server.on("/", handleRoot);
  server.on("/control", handleControl);
  server.on("/data", handleData);

  // Start server
  server.begin();
  Serial.println("HTTP server started");
}

void loop() {
  server.handleClient();

  // Update sensor data every 2 seconds
  static unsigned long lastUpdate = 0;
  if (millis() - lastUpdate > 2000) {
    updateSensorData();
    lastUpdate = millis();
  }
}

// Update sensor data
void updateSensorData() {

  float newTemp = dht.readTemperature();
  float newHumidity = dht.readHumidity();
  int newLightLevel = analogRead(LIGHT_SENSOR_PIN);

  if (!isnan(newTemp)) temperature = newTemp;
  if (!isnan(newHumidity)) humidity = newHumidity;
  lightLevel = newLightLevel;

  Serial.print("Temperature: ");
  Serial.print(temperature);
  Serial.print("°C, Humidity: ");
  Serial.print(humidity);
  Serial.print("%, Light: ");
  Serial.println(lightLevel);
}

// Root web page
void handleRoot() {

  String html = R"rawliteral(
<!DOCTYPE html>
<html>
<head>
<meta charset="UTF-8">
<meta name="viewport" content="width=device-width, initial-scale=1">
<title>ESP32 Controller</title>

<style>
body { font-family: Arial, sans-serif; margin:0 auto; padding:20px; max-width:600px;}
.card { background:#f9f9f9; padding:20px; margin:10px 0; border-radius:10px;
box-shadow:0 2px 5px rgba(0,0,0,0.1);}
.switch { position:relative; display:inline-block; width:60px; height:34px;}
.switch input {opacity:0; width:0; height:0;}
.slider {position:absolute; cursor:pointer; top:0; left:0; right:0; bottom:0;
background-color:#ccc; transition:.4s; border-radius:34px;}
.slider:before {position:absolute; content:""; height:26px; width:26px;
left:4px; bottom:4px; background:white; transition:.4s; border-radius:50%;}
input:checked + .slider {background:#2196F3;}
input:checked + .slider:before {transform:translateX(26px);}
.sensor-data {font-size:24px; font-weight:bold;}
.error {color:red;}
.footer {margin-top:30px;font-size:12px;color:#666;border-top:1px solid #ddd;padding-top:10px;}
</style>

</head>
<body>

<h1>ESP32 Device Controller 13</h1>

<div class="card">
<h2>Fan Control</h2>
<label class="switch">
<input type="checkbox" id="fanSwitch"
onchange="controlDevice('fan',this.checked)">
<span class="slider"></span>
</label>
<span id="fanStatus">Off</span>
</div>

<div class="card">
<h2>LED Control</h2>
<label class="switch">
<input type="checkbox" id="ledSwitch"
onchange="controlDevice('led',this.checked)">
<span class="slider"></span>
</label>
<span id="ledStatus">Off</span>
</div>

<div class="card">
<h2>Sensor Data</h2>
<p>Temperature: <span id="temperature" class="sensor-data">0</span> °C</p>
<p>Humidity: <span id="humidity" class="sensor-data">0</span> %</p>
<p>Light Level: <span id="light" class="sensor-data">0</span></p>
<p id="dataError" class="error" style="display:none;">Failed to get data</p>
</div>
)rawliteral";

  // ----- Dynamic footer with IP addresses -----

  html += "<div class='footer'>";
  html += "<b>Network Info</b><br>";
  html += "LAN IP: " + WiFi.localIP().toString() + "<br>";
  html += "AP IP: " + WiFi.softAPIP().toString();
  html += "</div>";

  html += R"rawliteral(
<script>

function controlDevice(device,state){
var xhr=new XMLHttpRequest();
xhr.open("GET","/control?device="+device+"&state="+(state?"on":"off"),true);
xhr.send();
document.getElementById(device+"Status").textContent=state?"On":"Off";
}

function updateSensorData(){
var xhr=new XMLHttpRequest();

xhr.onreadystatechange=function(){
if(this.readyState==4){
if(this.status==200){
try{
var data=JSON.parse(this.responseText);

document.getElementById("temperature").textContent=data.temperature.toFixed(1);
document.getElementById("humidity").textContent=data.humidity.toFixed(1);
document.getElementById("light").textContent=data.light;

document.getElementById("dataError").style.display="none";

}catch(e){
document.getElementById("dataError").style.display="block";
}
}else{
document.getElementById("dataError").style.display="block";
}
}
};

xhr.onerror=function(){
document.getElementById("dataError").style.display="block";
};

xhr.open("GET","/data",true);
xhr.send();
}

setInterval(updateSensorData,2000);

window.onload=function(){
updateSensorData();
};

</script>

</body>
</html>
)rawliteral";

  server.sendHeader("Content-Type", "text/html; charset=UTF-8");
  server.send(200, "text/html", html);
}

// Handle control request
void handleControl() {

  String device = server.arg("device");
  String state = server.arg("state");

  if (device == "fan") {

    fanState = (state == "on");

    if (fanState) {
      ledcWrite(fanChannel1, 255);
      ledcWrite(fanChannel2, 0);
      Serial.println("Fan: On");
    } else {
      ledcWrite(fanChannel1, 0);
      ledcWrite(fanChannel2, 0);
      Serial.println("Fan: Off");
    }

  } else if (device == "led") {

    ledState = (state == "on");
    digitalWrite(LED_PIN, ledState ? HIGH : LOW);
    Serial.println("LED: " + state);
  }

  server.sendHeader("Content-Type", "text/plain; charset=UTF-8");
  server.send(200, "text/plain", "OK");
}

// Handle data request
void handleData() {

  String json = "{\"temperature\":" + String(temperature) +
                ",\"humidity\":" + String(humidity) +
                ",\"light\":" + String(lightLevel) + "}";

  Serial.println("Sending JSON data: " + json);

  server.sendHeader("Content-Type", "application/json; charset=UTF-8");
  server.send(200, "application/json", json);
}