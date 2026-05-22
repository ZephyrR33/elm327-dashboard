#include <SoftwareSerial.h>

SoftwareSerial elm(3, 4); // D2 = RX от ELM TXD, D3 = TX к ELM RXD

const float TANK_LITERS = 55.0; // бак Focus 2 примерно 55 л

void clearElmBuffer() {
  while (elm.available()) {
    elm.read();
  }
}

void sendCommand(const char* cmd) {
  clearElmBuffer();
  elm.print(cmd);
  elm.print("\r");
}

String readResponse(unsigned long timeout = 2000) {
  String response = "";
  unsigned long start = millis();

  while (millis() - start < timeout) {
    while (elm.available()) {
      char c = elm.read();

      if (c == '\r' || c == '\n' || c == '>' || c == ' ') {
        continue;
      }

      response += c;
    }
  }

  return response;
}

void initELM() {
  Serial.println("ELM INIT");

  sendCommand("ATZ");
  delay(2000);
  Serial.println(readResponse());

  sendCommand("ATE0");
  Serial.println(readResponse());

  sendCommand("ATL0");
  Serial.println(readResponse());

  sendCommand("ATS0");
  Serial.println(readResponse());

  sendCommand("ATH0");
  Serial.println(readResponse());

  sendCommand("ATSP6"); // Ford Focus 2 CAN 11bit 500k
  Serial.println(readResponse());

  Serial.println("ELM READY");
}

int getCoolantTemp() {
  sendCommand("0105");

  String resp = readResponse();

  Serial.print("TEMP RAW: ");
  Serial.println(resp);

  if (resp.startsWith("4105") && resp.length() >= 6) {
    String hexValue = resp.substring(4, 6);
    int value = strtol(hexValue.c_str(), NULL, 16);
    return value - 40;
  }

  return -999;
}

float getVoltage() {
  sendCommand("0142");

  String resp = readResponse();

  Serial.print("VOLT RAW: ");
  Serial.println(resp);

  if (resp.startsWith("4142") && resp.length() >= 8) {
    String hexValue = resp.substring(4, 8);
    long value = strtol(hexValue.c_str(), NULL, 16);
    return value / 1000.0;
  }

  return -1;
}

float getFuelPercent() {
  sendCommand("012F");

  String resp = readResponse();

  Serial.print("FUEL RAW: ");
  Serial.println(resp);

  if (resp.startsWith("412F") && resp.length() >= 6) {
    String hexValue = resp.substring(4, 6);
    int value = strtol(hexValue.c_str(), NULL, 16);
    return value * 100.0 / 255.0;
  }

  return -1;
}

void setup() {
  Serial.begin(115200);
  elm.begin(38400);

  delay(3000);

  Serial.println("START");

  initELM();
}

void loop() {
  int coolantTemp = getCoolantTemp();
  float voltage = getVoltage();
  float fuelPercent = getFuelPercent();
  float fuelLiters = -1;

  if (fuelPercent >= 0) {
    fuelLiters = fuelPercent * TANK_LITERS / 100.0;
  }

  Serial.println("==============");

  Serial.print("Coolant Temp: ");
  if (coolantTemp != -999) {
    Serial.print(coolantTemp);
    Serial.println(" C");
  } else {
    Serial.println("NO DATA");
  }

  Serial.print("Voltage: ");
  if (voltage >= 0) {
    Serial.print(voltage, 2);
    Serial.println(" V");
  } else {
    Serial.println("NO DATA");
  }

  Serial.print("Fuel: ");
  if (fuelPercent >= 0) {
    Serial.print(fuelPercent, 1);
    Serial.print(" % / ");
    Serial.print(fuelLiters, 1);
    Serial.println(" L");
  } else {
    Serial.println("NO DATA");
  }

  Serial.println("==============");

  delay(2000);
}