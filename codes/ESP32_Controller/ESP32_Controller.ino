/*
--------------------------------------------------------
Project : Vision-Based Line Following Robot
File    : ESP32_Controller.ino

Description:
This program controls the robot using IR sensors for
line following and communicates with the OpenCV
application through Wi-Fi for real-time color detection.
--------------------------------------------------------
*/

#include <WiFi.h> 
#include <WebServer.h> 
const char* ssid = "YOUR_WIFI_NAME";
const char* password = "YOUR_WIFI_PASSWORD"; 

// ======================================
// IR Sensor Pins
// ======================================

#define IR_LEFT 18 
#define IR_CENTER 19 
#define IR_RIGHT 21

// ======================================
// Motor Driver Pins
// ======================================

#define ENA 22
#define ENB 23
#define IN1 14
#define IN2 26
#define IN3 27
#define IN4 2
#define ENA 22 
#define ENB 23 
#define IN1 14 
#define IN2 26 
#define IN3 27 
#define IN4 2 
WebServer server(80); 
bool redDetected = false, greenDetected = false, blueDetected = false, pausedByColor = false, manualStop = false, allColorsSeen 
= false, secondPhase = false; 
String targetColor = "", serialInput = ""; 

// ======================================
// System Initialization
// ======================================

void setup() { 
Serial.begin(115200); 
pinMode(IR_LEFT, INPUT); pinMode(IR_CENTER, INPUT); pinMode(IR_RIGHT, INPUT); 
pinMode(IN1, OUTPUT); pinMode(IN2, OUTPUT); pinMode(IN3, OUTPUT); pinMode(IN4, OUTPUT); 
ledcAttach(ENA, 1000, 8); ledcAttach(ENB, 1000, 8);

// ======================================
// Connect to Wi-Fi
// ======================================
 
WiFi.begin(ssid, password); 
Serial.print("Connecting to Wi-Fi"); 
while (WiFi.status() != WL_CONNECTED) { delay(500); Serial.print("."); } 
Serial.println("\nConnected! IP: " + WiFi.localIP().toString()); 

// ======================================
// HTTP Server for Color Detection
// ======================================

server.on("/color", []() { 
if (!server.hasArg("c")) { server.send(400, "text/plain", "Missing color"); return; } 
String color = server.arg("c");
  Serial.println(" Color received: " + color); 
    if (!allColorsSeen) { 
      if (color == "red" && !redDetected) { redDetected = true; pauseForColor("Red"); } 
      else if (color == "green" && !greenDetected) { greenDetected = true; pauseForColor("Green"); } 
      else if (color == "blue" && !blueDetected) { blueDetected = true; pauseForColor("Blue"); } 
      if (redDetected && greenDetected && blueDetected) { 
        allColorsSeen = true; manualStop = true; 
        Serial.println(" All colors seen. Waiting for 'start' + target color..."); 
      } 
    } else if (secondPhase && color == targetColor) { 
      Serial.println(" Target color " + color + " reached. Stopping..."); 
      manualStop = true; secondPhase = false; 
    } 
    server.send(200, "text/plain", "OK"); 
  }); 
  server.begin(); 
  Serial.println("HTTP Server started. Use /color?c=red|green|blue from OpenCV."); 
} 
void loop() { 
  server.handleClient(); handleSerialInput(); 
  if (manualStop || pausedByColor) { stopMotors(); return; } 
  int left = digitalRead(IR_LEFT), center = digitalRead(IR_CENTER), right = digitalRead(IR_RIGHT); 
  if (center == 1 && left == 0 && right == 0) moveForward(); 
  else if (left == 1) turnLeft(); 
  else if (right == 1) turnRight(); 
  else stopMotors(); 
  delay(50); 
} 
void pauseForColor(const String& colorName) { 
  pausedByColor = true; stopMotors();
Serial.println(" Paused for " + colorName); 
delay(5000); 
pausedByColor = false; 
Serial.println(" Resuming after " + colorName); 
} 
void moveForward() { 
static String last = ""; 
if (last != "forward") { Serial.println(" Moving Forward"); last = "forward"; } 
digitalWrite(IN1, HIGH); digitalWrite(IN2, LOW); digitalWrite(IN3, HIGH); digitalWrite(IN4, LOW); 
ledcWrite(ENA, 90); ledcWrite(ENB, 90); 
} 
void turnLeft() { 
static String last = ""; 
if (last != "left") { Serial.println(" Turning Left"); last = "left"; } 
digitalWrite(IN1, LOW); digitalWrite(IN2, HIGH); digitalWrite(IN3, HIGH); digitalWrite(IN4, LOW); 
ledcWrite(ENA, 110); ledcWrite(ENB, 110); 
} 
void turnRight() { 
static String last = ""; 
if (last != "right") { Serial.println(" Turning Right"); last = "right"; } 
digitalWrite(IN1, HIGH); digitalWrite(IN2, LOW); digitalWrite(IN3, LOW); digitalWrite(IN4, HIGH); 
ledcWrite(ENA, 110); ledcWrite(ENB, 110); 
} 
void stopMotors() { 
static bool stopped = false; 
if (!stopped) { Serial.println(" Motors Stopped"); stopped = true; } 
ledcWrite(ENA, 0); ledcWrite(ENB, 0); 
} 
void handleSerialInput() { 
while (Serial.available()) {
 char c = Serial.read(); 
    if (c == '\n') { 
      serialInput.trim(); 
      if (serialInput == "start" && allColorsSeen) { 
        manualStop = false; secondPhase = true; targetColor = ""; 
        Serial.println(" Type target color (red, green, or blue):"); 
      } else if (secondPhase && targetColor == "") { 
        if (serialInput == "red" || serialInput == "green" || serialInput == "blue") { 
          targetColor = serialInput; manualStop = false; 
          Serial.println(" Target color set to: " + targetColor); 
        } else Serial.println(" Invalid color. Type red, green, or blue."); 
      } else if (serialInput == "stop") { 
        manualStop = true; 
        Serial.println(" Manual stop command received."); 
      } 
      serialInput = ""; 
    } else serialInput += c; 
  } 
} 
