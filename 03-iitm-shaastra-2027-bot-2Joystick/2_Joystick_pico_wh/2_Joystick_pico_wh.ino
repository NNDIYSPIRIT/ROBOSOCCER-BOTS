#include <ESP8266WiFi.h>
#include <WiFiUdp.h>

const char* ssid = "IITM_RoboBot_B";
const char* pass = "12345678";
IPAddress botIP(192, 168, 4, 1);
const unsigned int botPort = 5005;

WiFiUDP udp;

// Left Stick (Forward / Backward)
const int L_VCC = D1;
const int L_GND = D2;

// Right Stick (Left / Right)
const int R_VCC = D5;
const int R_GND = D6;

const int PIN_ADC = A0;

int centerY = 512;
int centerX = 512;
unsigned long lastSend = 0;
unsigned long connectedTime = 0;

int readIsolatedStick(int actVcc, int actGnd, int inactVcc, int inactGnd) {
  // 1. Float inactive stick completely
  pinMode(inactVcc, INPUT);
  pinMode(inactGnd, INPUT);

  // 2. Power active stick
  pinMode(actVcc, OUTPUT);
  pinMode(actGnd, OUTPUT);
  digitalWrite(actVcc, HIGH);
  digitalWrite(actGnd, LOW);

  // 3. Flush residual A0 capacitor charge from the previous stick
  delayMicroseconds(1200);
  analogRead(PIN_ADC);       // Dummy read to clear sample-and-hold capacitor
  delayMicroseconds(300);
  int val = analogRead(PIN_ADC);

  // 4. Float active stick immediately
  pinMode(actVcc, INPUT);
  pinMode(actGnd, INPUT);
  return val;
}

void setup() {
  Serial.begin(115200);
  pinMode(LED_BUILTIN, OUTPUT);
  digitalWrite(LED_BUILTIN, HIGH);

  pinMode(L_VCC, INPUT); pinMode(L_GND, INPUT);
  pinMode(R_VCC, INPUT); pinMode(R_GND, INPUT);

  // Calibrate resting centers (keep hands off both sticks for 0.5s)
  delay(300);
  long sumY = 0, sumX = 0;
  for (int i = 0; i < 30; i++) {
    sumY += readIsolatedStick(L_VCC, L_GND, R_VCC, R_GND);
    sumX += readIsolatedStick(R_VCC, R_GND, L_VCC, L_GND);
    delay(4);
  }
  centerY = sumY / 30;
  centerX = sumX / 30;

  WiFi.mode(WIFI_STA);
  WiFi.setSleepMode(WIFI_NONE_SLEEP);
  WiFi.setOutputPower(20.5);
  WiFi.begin(ssid, pass);

  while (WiFi.status() != WL_CONNECTED) {
    digitalWrite(LED_BUILTIN, !digitalRead(LED_BUILTIN));
    delay(150);
  }
  digitalWrite(LED_BUILTIN, LOW); // Solid blue = Paired
  connectedTime = millis();
  udp.begin(5005);
}

void loop() {
  if (millis() - lastSend < 25) return; // Fast 40 Hz rate
  lastSend = millis();

  // 1.5s startup lock so bot never jumps on connection
  if (millis() - connectedTime < 1500) {
    udp.beginPacket(botIP, botPort);
    udp.write((const uint8_t*)"0,0", 3);
    udp.endPacket();
    return;
  }

  // 1. Left Stick Tilt: Forward / Reverse
  int rawY = readIsolatedStick(L_VCC, L_GND, R_VCC, R_GND);
  int diffY = rawY - centerY;
  int throttle = 0;

  if (abs(diffY) > 140) {
    // Swap 100 and -100 below if Forward and Reverse are inverted
    throttle = (diffY > 0) ? 100 : -100;
  }

  // 2. Right Stick Tilt: Wider deadzone (185) prevents false curve during full backward tilt
  int rawX = readIsolatedStick(R_VCC, R_GND, L_VCC, L_GND);
  int diffX = rawX - centerX;
  int steer = 0;

  int steerDeadzone = (throttle < 0) ? 210 : 180; // Extra stability when reversing
  if (abs(diffX) > steerDeadzone) {
    if (diffX > 0) {
      steer = map(diffX, steerDeadzone, max(steerDeadzone + 40, 1023 - centerX), 30, 100);
    } else {
      steer = map(diffX, -max(steerDeadzone + 40, centerX), -steerDeadzone, -100, -30);
    }
    steer = constrain(steer, -100, 100);
    // Uncomment next line if Left and Right are swapped:
    // steer = -steer;
  }

  // 3. Smooth Arcade Differential Mixing (no sudden wheel reversal while sprinting/reversing)
  int left = 0, right = 0;
  if (throttle != 0 && steer == 0) {
    left = throttle;
    right = throttle;
  } else if (throttle == 0 && steer != 0) {
    left = (int)(steer * 0.85);
    right = (int)(-steer * 0.85);
  } else if (throttle != 0 && steer != 0) {
    // Slows inner wheel smoothly down to 0% instead of snapping it backward
    int innerWheel = map(abs(steer), 30, 100, (int)(throttle * 0.55), 0);
    if (steer > 0) { left = throttle; right = innerWheel; }
    else           { left = innerWheel; right = throttle; }
  }

  left = constrain(left, -100, 100);
  right = constrain(right, -100, 100);

  char packet[16];
  snprintf(packet, sizeof(packet), "%d,%d", left, right);
  Serial.println(packet);

  udp.beginPacket(botIP, botPort);
  udp.write((uint8_t*)packet, strlen(packet));
  udp.endPacket();
}