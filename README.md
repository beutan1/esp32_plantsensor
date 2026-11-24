# Team 19 Plant Sensor

Our project uses an ESP32 to measure soil moisture, temperature, and air
pressure. It publishes readings over Wi-Fi using MQTT and shows connection
information on an OLED display.

```text
Soil sensor + BMP280 -> ESP32 -> Wi-Fi -> MQTT broker -> web client or Node-RED
```

We use HiveMQ Cloud as the broker. The firmware connects to the broker entered
during provisioning; it does not create a HiveMQ account or deploy Node-RED.

## Hardware

- ESP32 development board, programmed with PlatformIO
- Analog soil moisture sensor
- BMP280 temperature and pressure sensor
- 128x64 SSD1306 SPI OLED display
- USB cable and a stable USB power supply
- A compatible Wi-Fi network and MQTT broker credentials

The firmware uses the following pins, defined in `include/iot_pins.h`:

| Component | Signal | ESP32 pin |
|---|---|---|
| Soil moisture sensor | Analog output | GPIO 34 |
| BMP280 | SDA / SCL | GPIO 21 / 22 |
| SPI OLED | SCK / MOSI | GPIO 18 / 23 |
| SPI OLED | CS / DC / RESET | GPIO 5 / 16 / 17 |

Connect the components' grounds to ESP32 ground and check the power
requirements of the actual modules. The soil sensor's analog output must not
exceed the ESP32's 3.3 V input range. The BMP280 is configured for I2C
address `0x76`.

## Setup

1. Install [PlatformIO](https://platformio.org/) and open this project. The
   dependencies are listed in `platformio.ini`.
2. Set up a HiveMQ Cloud cluster, or obtain the team's broker hostname, MQTT
   username, and password. Each device also needs its Wi-Fi credentials.
3. Connect the ESP32 by USB and, from the project directory, run:

   ```bash
   platformio run --target upload
   platformio device monitor --baud 115200
   ```

4. On first startup, the device automatically asks for credentials. If
   credentials are already saved, type `PROVISION` either during the startup
   window or later at the serial console to replace them.
5. Enter the Wi-Fi SSID and password, followed by the MQTT hostname, username,
   and password. Press Enter after each value. The host should be the hostname,
   not a dashboard URL. Provisioning prompts wait up to 30 seconds for each
   response.
6. Type `STATUS` and check for `Wi-Fi: connected` and `MQTT : 0 CONNECTED`.
   Subscribe to `plant/T19/telemetry` in the HiveMQ Web Client, then type
   `PUB` to send a reading immediately. Seeing the message in the subscriber
   confirms that it arrived.

Use **115200 baud** and LF or CRLF line endings in the serial monitor.
The device does not echo typed input; the monitor may have a local echo
setting. Disable local echo when entering passwords if possible.

Credentials are saved in the board's NVS flash and persist across power
cycles. They are entered at runtime, not placed in the source files. `STATUS`
masks passwords, but also displays the network name, broker hostname, and
MQTT username; redact any sensitive details before sharing output. `FORGET`
erases the saved credentials.

## Serial commands

| Command | Action |
|---|---|
| `HELP` | List commands |
| `STATUS` | Show connection status, configuration, and publish counts |
| `PUB` | Publish a sensor reading immediately when MQTT is connected |
| `PROVISION` | Enter new Wi-Fi and MQTT credentials |
| `FORGET` | Erase saved credentials and reboot |

## Calibration and configuration

Settings are in `include/team_config.h`. The current calibration values are
2256 in air and 1725 in water, measured for one sensor. Each sensor should be
measured before relying on its moisture percentage.

1. Connect to MQTT and leave the sensor's sensing section dry and in air. Once
   the reading stabilizes, type `PUB` and record the `Raw ADC` value printed
   after a successful publish.
2. Place only the sensing section in water or consistently wet soil. Keep the
   electronics, connectors, and any non-waterproof parts dry. Wait for the
   reading to stabilize, type `PUB`, and record the wet `Raw ADC` value.
3. Replace `SOIL_DRY_VALUE` and `SOIL_WET_VALUE` in `include/team_config.h`
   with those measurements. They must be different to avoid division by zero.
4. Rebuild and upload, then use `PUB` to check readings at both endpoints.
   The displayed percentage is smoothed across readings, so it may take
   several publishes to settle. Check the sensor in actual soil as well:
   air and water are reference points, not guaranteed plant-soil percentages.

The firmware maps the dry and wet values to 0% and 100%, clamps the result,
and applies smoothing. If readings are unstable, check the wiring and repeat
the measurements.

`PUBLISH_INTERVAL_MS` currently defaults to `60000` (60 seconds). To use a
different interval, change it in `include/team_config.h`, rebuild, and upload.
For example, `1200000` is 20 minutes. The configured moisture thresholds are
not currently used for alerts.

The project requires `include/team_config.h` to build. Each teammate can change
calibration locally before uploading; review changes before committing to avoid
unintentionally replacing the shared settings. Different calibration values
produce different firmware builds. Never commit Wi-Fi or MQTT credentials.

## MQTT data

The team ID in `include/team_config.h` determines the topics:

| Topic | Contents |
|---|---|
| `plant/T19/telemetry` | Sensor readings as JSON |
| `plant/T19/status` | Retained `online` or `offline` connection status |

Example telemetry:

```json
{
  "seq": 42,
  "soil_pct": 42.5,
  "temp_c": 23.4,
  "press_hpa": 1012.60,
  "raw_adc": 2048,
  "rssi": -61,
  "uptime_s": 2520
}
```

`raw_adc` is the filtered sensor reading, `rssi` is Wi-Fi signal strength in
dBm, and `uptime_s` is time since boot. Temperature and pressure are `null`
if the BMP280 is not detected.

The firmware attempts to publish on the configured interval when MQTT is
connected. It skips scheduled readings while disconnected; they are not
buffered for later. Telemetry uses MQTT QoS 0, and a successful local publish
does not by itself prove a subscriber received the message. Sequence numbers
reset on reboot and do not count skipped readings.

All devices with the same team ID use the same topics, and the telemetry
payload does **not** contain a device identifier. The shared retained status
also cannot represent each device independently. If we test several devices
at once, we need to address this before attributing readings or status to
individual devices.

## Monitoring and the 72-hour test

The HiveMQ Web Client can subscribe to `plant/T19/#` to inspect live messages.
An existing Node-RED deployment can also subscribe to the same broker and
topic; it is not required for the ESP32 to publish.

For a reliability test, set up a subscriber that stays connected and saves
readings for the full test, such as a Node-RED flow writing to a database or
file. Do not rely on an occasional live web-client check as a historical log.
Record the device, calibration, interval, test start and end times, outages,
reboots, and received messages. At a 20-minute interval, about 216 scheduled
attempts fit in 72 hours; exact counts depend on timing and connectivity.
Separate test runs or a firmware change are needed to identify multiple
devices' readings.

After provisioning, the ESP32 can run without a laptop if powered by a
reliable USB adapter and connected to Wi-Fi. Test reconnection and the data
logger before starting the full run. Completion and delivery rates must be
measured; the firmware alone does not demonstrate a 72-hour pass.

## Troubleshooting

| Problem | Check |
|---|---|
| Unreadable serial output | Set the monitor to 115200 baud. |
| Commands do not respond | Send LF or CRLF when pressing Enter. |
| Wi-Fi is down | Check the SSID and password, signal, and network compatibility; try `PROVISION` again. |
| MQTT timeout or connection failure | Check the broker hostname, TLS error output, broker certificate chain, and whether the network permits outbound port 8883. |
| `BAD_CREDENTIALS` | Check the MQTT username and password, then re-provision. |
| No telemetry in the web client | Subscribe to the correct broker and topic, check `STATUS`, then use `PUB`. |
| `BMP280 not found` | Check power, wiring, and the sensor's I2C address (`0x76`). |
| OLED initialization fails | Check OLED power and SPI wiring; the firmware stops if initialization fails. |

## Security

The firmware uses TLS on port 8883 and verifies the broker's certificate chain
and hostname against ISRG Root X1. If the broker uses a different CA, the
connection will fail; verify the broker's chain before changing the trusted CA.
The default build's ESP32 framework was built without certificate validity-date
checks, so expired or not-yet-valid certificates may be accepted. Full TLS
validation requires date checking and a reliable time source.

An experimental `tls_dates` build enables certificate validity-date checks:

```bash
platformio run -e tls_dates
# After reviewing the flash-layout warning below:
platformio run -e tls_dates --target upload
```

It waits for an NTP time update before connecting to MQTT. If time sync fails,
it does not connect; check that the network permits NTP (UDP port 123). NTP
is unauthenticated, so an attacker who can manipulate time responses may
still influence certificate-date validation. The build is not yet verified on
the device; test a valid and an expired or not-yet-valid certificate before
relying on it.

The experimental build uses a different framework and writes a partition
table. The generated table matches the normal build's table byte-for-byte, but
backing up important data and being prepared to re-provision credentials is
prudent before uploading. No eFuse settings are changed by this configuration.

NVS persistence alone does not establish that the saved credentials are
encrypted at rest. Keep the device physically secure and use a dedicated MQTT
account restricted to the required topics. Hardware flash/NVS encryption has
not been configured or verified.

## Project files

- `src/main.cpp` - sensor sampling, Wi-Fi, MQTT, and serial console
- `include/iot_pins.h` - hardware pin assignments
- `include/team_config.h` - team ID, calibration, and timing settings
- `include/iot_common.h`, `iot_display.h`, `iot_provision.h` - shared helpers
- `platformio.ini` - board and dependency configuration
- `test_wifi.py` - optional serial test script; its serial port is
  machine-specific and must be adjusted before use
