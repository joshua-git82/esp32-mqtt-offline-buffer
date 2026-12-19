# Level 3: Resilient MQTT sensor node (ESP32)

An ESP32 reads a potentiometer every 5 seconds and publishes the value over WiFi to an
MQTT broker. If the connection drops, readings are buffered and sent after it reconnects.

**Simulation (Wokwi):** PASTE_YOUR_WOKWI_LINK_HERE

## What it does

| Requirement | How it is done |
|---|---|
| Data published over WiFi/MQTT | `PubSubClient` publishes JSON to `broker.hivemq.com:1883`, topic `melfi/iot/level3/readings` |
| Reconnect logic | Non-blocking retry of WiFi, then MQTT, with backoff from 1 s up to 30 s |
| Readings buffered offline | 100-entry ring buffer; sent oldest-first after reconnect, with `seq` numbers to show nothing is lost |

Example message: `{"seq":12,"ts":1766170000,"value":2048}`

## Files

| File | Purpose |
|---|---|
| `sketch.ino` | ESP32 Arduino code |
| `diagram.json` | Wokwi circuit |
| `libraries.txt` | Library needed by Wokwi (`PubSubClient`) |
| `subscriber.py` | Receives messages on a PC and saves them to `evidence.log` |
| `evidence/` | Screenshots and log showing data arriving |

## Wiring

| Potentiometer | ESP32 |
|---|---|
| VCC | 3V3 |
| SIG | GPIO34 |
| GND | GND |

## How to run

1. Open the Wokwi link above and press **Run**.
   Or create a new ESP32 Arduino project on wokwi.com and paste in `sketch.ino`, `diagram.json` and `libraries.txt`.
2. Watch the Serial Monitor. You should see `MQTT connected` and then `Published seq=...` every 5 seconds.
3. To see the data arrive, do one of these:
   - Run `pip install paho-mqtt`, then `python subscriber.py`.
   - Or open the HiveMQ web client, connect, and subscribe to `melfi/iot/level3/readings`.
4. To test offline behaviour:
   1. Type `o` in the Serial Monitor. It prints `Outage simulation: ON` and readings are buffered.
   2. Wait about 30 seconds.
   3. Type `o` again. The node reconnects and the buffered readings arrive in a burst.

## Decisions

- **Public HiveMQ broker:** free and needs no account. Anyone can read the topic, so I used a unique topic name and no private data.
- **RAM buffer:** the simplest option that meets the brief. Readings are lost if the board resets, and the oldest are dropped after about 8 minutes offline.
- **Potentiometer as the sensor:** a stand-in so the project stays focused on networking. Any sensor can replace the `analogRead` call.
- **Outage simulated with the `o` key:** a simulator cannot unplug WiFi, so this forces the offline path for testing.

## Evidence

Messages arriving at the subscriber:

![Messages arriving](evidence/mqtt-messages.png)

Offline buffering and the burst after reconnect:

![Offline buffering and flush](evidence/outage-buffering.png)

Raw log: [evidence/evidence.log](evidence/evidence.log)
