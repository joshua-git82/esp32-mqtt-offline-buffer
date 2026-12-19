// Level 3: publish readings over WiFi/MQTT, reconnect, buffer while offline.
// Board: ESP32 (simulated in Wokwi). Sensor: potentiometer on GPIO34.
#include <WiFi.h>
#include <PubSubClient.h>
#include <time.h>

const char* WIFI_SSID = "Wokwi-GUEST";   // change for real hardware
const char* WIFI_PASS = "";
const char* MQTT_HOST = "broker.hivemq.com";
const int   MQTT_PORT = 1883;
const char* TOPIC     = "melfi/iot/level3/readings";   // make this unique to you
const int   SENSOR_PIN = 34;

const unsigned long SAMPLE_MS = 5000;     // one reading every 5 s
const unsigned long RETRY_MIN = 1000;     // reconnect backoff: 1 s ...
const unsigned long RETRY_MAX = 30000;    // ... up to 30 s

struct Reading { uint32_t seq; time_t ts; int value; };
const int BUF_SIZE = 100;                 // ~8 min offline at 5 s/sample
Reading buf[BUF_SIZE];
int head = 0, count = 0;                  // ring buffer: oldest dropped when full

WiFiClient net;
PubSubClient mqtt(net);
uint32_t seq = 0;
unsigned long lastSample = 0, lastTry = 0, retryDelay = RETRY_MIN;
bool simulateOutage = false;              // type 'o' in Serial Monitor to toggle

void bufPush(const Reading& r) {
  int idx = (head + count) % BUF_SIZE;
  buf[idx] = r;
  if (count < BUF_SIZE) count++; else head = (head + 1) % BUF_SIZE;  // overwrite oldest
}

bool publishReading(const Reading& r) {
  char msg[96];
  snprintf(msg, sizeof(msg), "{\"seq\":%lu,\"ts\":%lld,\"value\":%d}",
           (unsigned long)r.seq, (long long)r.ts, r.value);
  return mqtt.publish(TOPIC, msg);
}

void flushBuffer() {
  int sent = 0;
  while (count > 0 && mqtt.connected()) {
    if (!publishReading(buf[head])) break;   // keep it if publish fails
    head = (head + 1) % BUF_SIZE; count--; sent++;
    mqtt.loop();
  }
  if (sent) Serial.printf("Flushed %d buffered readings, %d left\n", sent, count);
}

bool online() { return !simulateOutage && WiFi.status() == WL_CONNECTED && mqtt.connected(); }

void tryReconnect() {                        // non-blocking, exponential backoff
  if (millis() - lastTry < retryDelay) return;
  lastTry = millis();
  if (WiFi.status() != WL_CONNECTED) {
    Serial.printf("WiFi down, retrying (wait %lu ms)\n", retryDelay);
    WiFi.disconnect(); WiFi.begin(WIFI_SSID, WIFI_PASS);
  } else {
    String id = "esp32-level3-" + String((uint32_t)ESP.getEfuseMac(), HEX);
    if (mqtt.connect(id.c_str())) {
      Serial.println("MQTT connected");
      retryDelay = RETRY_MIN;
      flushBuffer();
      return;
    }
    Serial.printf("MQTT failed rc=%d\n", mqtt.state());
  }
  retryDelay = min(retryDelay * 2, RETRY_MAX);
}

void setup() {
  Serial.begin(115200);
  mqtt.setServer(MQTT_HOST, MQTT_PORT);
  WiFi.begin(WIFI_SSID, WIFI_PASS);
  configTime(0, 0, "pool.ntp.org");          // real timestamps once synced
  Serial.println("Type 'o' to toggle simulated outage");
}

void loop() {
  if (Serial.available() && Serial.read() == 'o') {
    simulateOutage = !simulateOutage;
    if (simulateOutage) { mqtt.disconnect(); WiFi.disconnect(); }
    else { retryDelay = RETRY_MIN; lastTry = 0; WiFi.begin(WIFI_SSID, WIFI_PASS); }
    Serial.printf("Outage simulation: %s\n", simulateOutage ? "ON" : "OFF");
  }

  if (!simulateOutage) { if (!mqtt.connected()) tryReconnect(); else mqtt.loop(); }

  if (millis() - lastSample >= SAMPLE_MS) {
    lastSample = millis();
    time_t now = time(nullptr);
    if (now < 100000) now = 0;               // NTP not synced yet
    Reading r = { seq++, now, analogRead(SENSOR_PIN) };
    if (online() && publishReading(r)) Serial.printf("Published seq=%lu value=%d\n", (unsigned long)r.seq, r.value);
    else { bufPush(r); Serial.printf("Offline: buffered seq=%lu (%d in buffer)\n", (unsigned long)r.seq, count); }
  }
}
