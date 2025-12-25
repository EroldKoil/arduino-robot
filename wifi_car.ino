#include <SoftwareSerial.h>

// --- Pin Definitions ---
// WiFi (ESP8266)
const int PIN_ESP_RX = 2; // Connect to ESP TX
const int PIN_ESP_TX = 3; // Connect to ESP RX (via divider)

// Motors (L298N)
const int PIN_MOTOR_IN1 = 4;
const int PIN_MOTOR_IN2 = 5;
const int PIN_MOTOR_IN3 = 6;
const int PIN_MOTOR_IN4 = 7;

// Sonar (HC-SR04)
const int PIN_SONAR_TRIG = 8;
const int PIN_SONAR_ECHO = 9;

// LEDs
const int PIN_LED_WHITE = A0;
const int PIN_LED_RED   = A1;

// --- Globals ---
SoftwareSerial esp8266(PIN_ESP_RX, PIN_ESP_TX);
long duration;
int distance;
bool lightState = false;

void setup() {
  // Debug Serial
  Serial.begin(9600);

  // ESP Serial
  esp8266.begin(9600);

  // Motor Pins
  pinMode(PIN_MOTOR_IN1, OUTPUT);
  pinMode(PIN_MOTOR_IN2, OUTPUT);
  pinMode(PIN_MOTOR_IN3, OUTPUT);
  pinMode(PIN_MOTOR_IN4, OUTPUT);

  // Sonar Pins
  pinMode(PIN_SONAR_TRIG, OUTPUT);
  pinMode(PIN_SONAR_ECHO, INPUT);

  // LED Pins
  pinMode(PIN_LED_WHITE, OUTPUT);
  pinMode(PIN_LED_RED, OUTPUT);

  Serial.println("System Initialized");

  // Initialize WiFi
  initWiFi();
}

void loop() {
  if (esp8266.available()) {
    if (esp8266.find("+IPD,")) {
      delay(100);
      int connectionId = esp8266.read() - 48; // ASCII to Int

      String request = "";
      long startTime = millis();
      while(millis() - startTime < 200) { // Timeout reading request
         if(esp8266.available()) {
            char c = esp8266.read();
            request += c;
         }
      }

      handleRequest(request);
      sendHTML(connectionId);

      String closeCommand = "AT+CIPCLOSE=";
      closeCommand += connectionId;
      closeCommand += "\r\n";
      sendData(closeCommand, 1000, false);
    }
  }
}

// --- WiFi Functions ---

void sendData(String command, const int timeout, boolean debug) {
  esp8266.print(command);
  long int time = millis();
  while ((time + timeout) > millis()) {
    while (esp8266.available()) {
      char c = esp8266.read();
      if (debug) Serial.write(c);
    }
  }
}

void initWiFi() {
  Serial.println("Resetting ESP...");
  sendData("AT+RST\r\n", 2000, true);

  Serial.println("Setting Mode to AP...");
  sendData("AT+CWMODE=2\r\n", 1000, true); // AP Mode

  Serial.println("Configuring AP...");
  // SSID: CarWiFi, PWD: password123, Ch: 5, Enc: WPA2_PSK
  sendData("AT+CWSAP=\"CarWiFi\",\"password123\",5,3\r\n", 4000, true);

  Serial.println("Enable Multiple Connections...");
  sendData("AT+CIPMUX=1\r\n", 1000, true);

  Serial.println("Starting Server on Port 80...");
  sendData("AT+CIPSERVER=1,80\r\n", 1000, true);

  Serial.println("WiFi Initialized! Connect to 'CarWiFi' and go to 192.168.4.1");
}

void handleRequest(String req) {
  if (req.indexOf("GET /F") != -1) moveForward();
  else if (req.indexOf("GET /B") != -1) moveBackward();
  else if (req.indexOf("GET /L") != -1) turnLeft();
  else if (req.indexOf("GET /R") != -1) turnRight();
  else if (req.indexOf("GET /S") != -1) stopCar();
  else if (req.indexOf("GET /Light") != -1) toggleLights();
}

void sendHTML(int connectionId) {
  String html = "<!DOCTYPE html><html><head><meta name='viewport' content='width=device-width, initial-scale=1.0, user-scalable=no'>";
  html += "<style>body{text-align:center;font-family:sans-serif;background-color:#222;color:#fff;}";
  html += ".btn{display:inline-block;width:80px;height:80px;margin:10px;font-size:20px;border-radius:10px;border:none;color:white;}";
  html += ".green{background-color:#4CAF50;}.red{background-color:#f44336;}.blue{background-color:#2196F3;}";
  html += "</style></head><body><h1>WiFi Car</h1>";
  html += "<p>Distance: " + String(getDistance()) + " cm</p>";

  // Controls
  html += "<div><a href='/F'><button class='btn green'>^</button></a></div>";
  html += "<div><a href='/L'><button class='btn green'><</button></a>";
  html += "<a href='/S'><button class='btn red'>STOP</button></a>";
  html += "<a href='/R'><button class='btn green'>></button></a></div>";
  html += "<div><a href='/B'><button class='btn green'>v</button></a></div>";
  html += "<br><div><a href='/Light'><button class='btn blue'>Lights</button></a></div>";
  html += "</body></html>";

  String cipSend = "AT+CIPSEND=";
  cipSend += connectionId;
  cipSend += ",";
  cipSend += html.length();
  cipSend += "\r\n";

  sendData(cipSend, 1000, false);
  sendData(html, 1000, false);
}

// --- Movement Functions ---
void stopCar() {
  digitalWrite(PIN_MOTOR_IN1, LOW);
  digitalWrite(PIN_MOTOR_IN2, LOW);
  digitalWrite(PIN_MOTOR_IN3, LOW);
  digitalWrite(PIN_MOTOR_IN4, LOW);
  digitalWrite(PIN_LED_RED, LOW); // Turn off red lights when stopped (optional, or keep on?) -> Off is better
}

void moveForward() {
  digitalWrite(PIN_MOTOR_IN1, HIGH);
  digitalWrite(PIN_MOTOR_IN2, LOW);
  digitalWrite(PIN_MOTOR_IN3, HIGH);
  digitalWrite(PIN_MOTOR_IN4, LOW);
  digitalWrite(PIN_LED_RED, LOW);
}

void moveBackward() {
  digitalWrite(PIN_MOTOR_IN1, LOW);
  digitalWrite(PIN_MOTOR_IN2, HIGH);
  digitalWrite(PIN_MOTOR_IN3, LOW);
  digitalWrite(PIN_MOTOR_IN4, HIGH);
  digitalWrite(PIN_LED_RED, HIGH); // Red lights ON
}

void turnLeft() {
  digitalWrite(PIN_MOTOR_IN1, LOW);
  digitalWrite(PIN_MOTOR_IN2, HIGH);
  digitalWrite(PIN_MOTOR_IN3, HIGH);
  digitalWrite(PIN_MOTOR_IN4, LOW);
  digitalWrite(PIN_LED_RED, LOW);
}

void turnRight() {
  digitalWrite(PIN_MOTOR_IN1, HIGH);
  digitalWrite(PIN_MOTOR_IN2, LOW);
  digitalWrite(PIN_MOTOR_IN3, LOW);
  digitalWrite(PIN_MOTOR_IN4, HIGH);
  digitalWrite(PIN_LED_RED, LOW);
}

void toggleLights() {
  lightState = !lightState;
  digitalWrite(PIN_LED_WHITE, lightState ? HIGH : LOW);
}

int getDistance() {
  digitalWrite(PIN_SONAR_TRIG, LOW);
  delayMicroseconds(2);
  digitalWrite(PIN_SONAR_TRIG, HIGH);
  delayMicroseconds(10);
  digitalWrite(PIN_SONAR_TRIG, LOW);

  duration = pulseIn(PIN_SONAR_ECHO, HIGH, 30000); // 30ms timeout (~5m)

  if (duration == 0) return -1; // Out of range or error
  return duration * 0.034 / 2;
}
