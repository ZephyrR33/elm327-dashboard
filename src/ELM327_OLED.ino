#include <SoftwareSerial.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

SoftwareSerial elm(3, 4); // D2 RX, D3 TX

#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64

Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, -1);

int speedKmh = -1;
int coolantTemp = -1000;
float voltage = -1;

bool elmOk = false;

String sendCommand(const char* cmd, int waitMs = 500) {
  while (elm.available()) elm.read();

  elm.print(cmd);
  elm.print("\r");

  delay(waitMs);

  String response = "";

  while (elm.available()) {
    char c = elm.read();
    response += c;
  }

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

  String hexVal = r.substring(
    idx + pid.length(),
    idx + pid.length() + 2
  );

  return strtol(hexVal.c_str(), NULL, 16);
}

int readSpeed() {
  String r = sendCommand("010D", 250);

  return parseByteAfter(r, "410D");
}

int readCoolant() {
  String r = sendCommand("0105", 300);

  int raw = parseByteAfter(r, "4105");

  if (raw < 0) return -1000;

  return raw - 40;
}

float readVoltage() {
  String r = sendCommand("0142", 300);

  int idx = r.indexOf("4142");

  if (idx == -1) return -1;

  String a = r.substring(idx + 4, idx + 6);
  String b = r.substring(idx + 6, idx + 8);

  int A = strtol(a.c_str(), NULL, 16);
  int B = strtol(b.c_str(), NULL, 16);

  return ((A * 256) + B) / 1000.0;
}

void drawScreen() {
  display.clearDisplay();

  display.setTextColor(SSD1306_WHITE);

  display.setTextSize(1);
  display.setCursor(0, 0);
  display.print("FORD FOCUS 2");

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
  display.println("ELM INIT...");
  display.display();

  delay(1500);

  String test = sendCommand("ATI", 1500);

  if (test.indexOf("ELM") == -1 && test.length() < 3) {

    display.clearDisplay();

    display.setCursor(0, 0);
    display.println("ELM NOT FOUND");
    display.println("CHECK:");
    display.println("TX RX");
    display.println("POWER");
    display.println("BAUD");

    display.display();

    Serial.println("ELM NOT FOUND");

    return;
  }

  elmOk = true;

  sendCommand("ATZ", 1500);
  sendCommand("ATE0");
  sendCommand("ATL0");
  sendCommand("ATS0");
  sendCommand("ATH0");
  sendCommand("ATAT1");
  sendCommand("ATST0A");
  sendCommand("ATSP6");

  display.clearDisplay();
  display.setCursor(0, 0);
  display.println("ELM READY");
  display.display();

  delay(1000);
}

void loop() {

  if (!elmOk)
    return;

  speedKmh = readSpeed();

  static unsigned long lastSlowRead = 0;

  if (millis() - lastSlowRead > 1000) {

    coolantTemp = readCoolant();

    voltage = readVoltage();

    lastSlowRead = millis();
  }

  drawScreen();

  delay(100);
}