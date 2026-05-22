#include <SoftwareSerial.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

// ВАЖНО:
// D3 = RX Arduino, сюда подключается TXD ELM
// D4 = TX Arduino, сюда подключается RXD ELM
SoftwareSerial elm(3, 4);

#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64

Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, -1);

int speedKmh = -1;
int coolantTemp = -1000;
float voltage = -1;

bool elmOk = false;

void clearElmBuffer() {
  while (elm.available()) {
    elm.read();
  }
}

String sendCommand(const char* cmd, unsigned long timeout = 2000) {
  clearElmBuffer();

  elm.print(cmd);
  elm.print("\r");

  String response = "";
  unsigned long start = millis();

  while (millis() - start < timeout) {
    while (elm.available()) {
      char c = elm.read();
      response += c;

      if (c == '>') {
        goto done;
      }
    }
  }

done:

  Serial.print(cmd);
  Serial.print(" -> ");
  Serial.println(response);

  response.replace(" ", "");
  response.replace("\r", "");
  response.replace("\n", "");
  response.replace(">", "");

  return response;
}

int parseByteAfter(String r, String pid) {
  int idx = r.indexOf(pid);

  if (idx == -1) return -1;

  if (r.length() < idx + pid.length() + 2) return -1;

  String hexVal = r.substring(
    idx + pid.length(),
    idx + pid.length() + 2
  );

  return strtol(hexVal.c_str(), NULL, 16);
}

int readSpeed() {
  String r = sendCommand("010D", 1000);

  int raw = parseByteAfter(r, "410D");

  if (raw < 0) return -1;

  return raw;
}

int readCoolant() {
  String r = sendCommand("0105", 1000);

  int raw = parseByteAfter(r, "4105");

  if (raw < 0) return -1000;

  return raw - 40;
}

float readVoltage() {
  String r = sendCommand("0142", 1000);

  int idx = r.indexOf("4142");

  if (idx == -1) return -1;

  if (r.length() < idx + 8) return -1;

  String a = r.substring(idx + 4, idx + 6);
  String b = r.substring(idx + 6, idx + 8);

  int A = strtol(a.c_str(), NULL, 16);
  int B = strtol(b.c_str(), NULL, 16);

  return ((A * 256) + B) / 1000.0;
}

bool initELM() {
  display.clearDisplay();
  display.setCursor(0, 0);
  display.println("ELM INIT...");
  display.display();

  Serial.println("ELM INIT");

  delay(1000);

  String r;

  r = sendCommand("ATZ", 3000);

  if (r.length() < 2) {
    display.clearDisplay();
    display.setCursor(0, 0);
    display.println("ELM NOT FOUND");
    display.println("NO ATZ REPLY");
    display.println("CHECK:");
    display.println("TX RX");
    display.println("POWER");
    display.println("BAUD");
    display.display();

    Serial.println("ELM NOT FOUND: NO ATZ REPLY");

    return false;
  }

  delay(1000);

  sendCommand("ATE0", 1500);
  sendCommand("ATL0", 1500);
  sendCommand("ATS0", 1500);
  sendCommand("ATH0", 1500);
  sendCommand("ATSP6", 2000);

  r = sendCommand("0100", 2500);

  display.clearDisplay();
  display.setCursor(0, 0);

  if (r.indexOf("4100") != -1) {
    display.println("ELM READY");
    display.println("ECU CONNECTED");

    Serial.println("ELM READY, ECU CONNECTED");
  } else {
    display.println("ELM READY");
    display.println("ECU NO 0100");
    display.println("TRY ENGINE ON");

    Serial.println("ELM READY, BUT ECU NO 0100 RESPONSE");
  }

  display.display();

  delay(1500);

  return true;
}

void drawScreen() {
  display.clearDisplay();

  display.setTextColor(SSD1306_WHITE);

  display.setTextSize(1);
  display.setCursor(0, 0);
  display.print("Car Information:");

  display.setTextSize(3);
  display.setCursor(0, 16);

  if (speedKmh >= 0)
    display.print(speedKmh);
  else
    display.print("--");

  display.setTextSize(1);
  display.setCursor(80, 28);
  display.print("km/h");

  display.setCursor(0, 52);

  display.print("T:");

  if (coolantTemp > -100) {
    display.print(coolantTemp);
    display.print("C");
  } else {
    display.print("--C");
  }

  display.setCursor(65, 52);

  display.print("V:");

  if (voltage > 0)
    display.print(voltage, 1);
  else
    display.print("--.-");

  display.display();
}

void setup() {
  Serial.begin(115200);

  elm.begin(38400);

  display.begin(SSD1306_SWITCHCAPVCC, 0x3C);

  display.clearDisplay();
  display.setTextColor(SSD1306_WHITE);
  display.setTextSize(1);

  display.setCursor(0, 0);
  display.println("START");
  display.display();

  Serial.println("START");

  elmOk = initELM();
}

void loop() {
  if (!elmOk) {
    return;
  }

  speedKmh = readSpeed();

  static unsigned long lastSlowRead = 0;

  if (millis() - lastSlowRead > 1000) {
    coolantTemp = readCoolant();
    voltage = readVoltage();

    lastSlowRead = millis();
  }

  Serial.println("==============");

  Serial.print("Speed: ");
  if (speedKmh >= 0) {
    Serial.print(speedKmh);
    Serial.println(" km/h");
  } else {
    Serial.println("NO DATA");
  }

  Serial.print("Coolant: ");
  if (coolantTemp > -100) {
    Serial.print(coolantTemp);
    Serial.println(" C");
  } else {
    Serial.println("NO DATA");
  }

  Serial.print("Voltage: ");
  if (voltage > 0) {
    Serial.print(voltage, 2);
    Serial.println(" V");
  } else {
    Serial.println("NO DATA");
  }

  Serial.println("==============");

  drawScreen();

  delay(500);
}