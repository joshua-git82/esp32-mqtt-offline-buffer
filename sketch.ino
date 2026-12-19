// ESP32 Potentiometer Project
const int POT_PIN = 34;   // SIG wire is on GPIO34 (ADC1)

void setup() {
  Serial.begin(115200);
  analogReadResolution(12);          // 0 - 4095
  Serial.println("ESP32 Potentiometer Project");
  Serial.println();
}

void loop() {
  int value = analogRead(POT_PIN);
  float voltage = value * 3.3 / 4095.0;
  Serial.printf("Analog Value: %-6d| Voltage: %.2f V\n", value, voltage);
  delay(1000);
}
