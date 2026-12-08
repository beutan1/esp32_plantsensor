# Team 19 Plant Sensor

Our project uses an ESP32 to measure soil moisture, temperature, and air
pressure. It publishes readings over Wi-Fi using MQTT and shows connection
information on an OLED display.

```text
Soil sensor + BMP280 -> ESP32 -> Wi-Fi -> MQTT broker -> web client or Node-RED
```

The configured broker hostname in this team's current setup is an EMQX Cloud
endpoint. The firmware connects to the broker entered during provisioning; it
does not create a broker account or deploy Node-RED.

## Hardware

- ESP32 development board, programmed with PlatformIO
- Analog soil moisture sensor
- BMP280 temperature and pressure sensor
- 128x64 SSD1306 SPI OLED display
- LEDs and a passive buzzer, using the pins in `include/iot_pins.h`
- USB cable and a stable USB power supply
- A compatible Wi-Fi network and MQTT broker credentials

The firmware uses the following pins, defined in `include/iot_pins.h`:

| Component | Signal | ESP32 pin |
|---|---|---|
| Soil moisture sensor | Analog output | GPIO 34 |
| BMP280 | SDA / SCL | GPIO 21 / 22 |
| SPI OLED | SCK / MOSI | GPIO 18 / 23 |
| SPI OLED | CS / DC / RESET | GPIO 5 / 16 / 17 |
| Red / yellow / green LEDs | Signal | GPIO 2 / 4 / 15 |
| Passive buzzer | Signal | GPIO 27 |

Connect the components' grounds to ESP32 ground and check the power
requirements of the actual modules. The soil sensor's analog output must not
exceed the ESP32's 3.3 V input range. The BMP280 is configured for I2C
address `0x76`.

## Setup

1. Install [PlatformIO](https://platformio.org/) and open this project. The
   dependencies are listed in `platformio.ini`.
2. Obtain the team's EMQX Cloud broker hostname, MQTT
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
   Subscribe to `plant/T19/telemetry` in an MQTT client connected to the same
   broker, then type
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
2521 in air and 1554 in water, measured for one sensor. Each sensor should be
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

The firmware maps the dry and wet references to 0% and 100%, clamps the
result, and applies smoothing. This is a relative sensor scale, not a measured
volumetric water percentage. If readings are unstable, check the wiring and
repeat the measurements. Calibrate thresholds using the actual plant and soil:
record readings at the point when the plant needs water and after the soil
has been watered and allowed to settle. The defaults are placeholders, not
validated recommendations for a particular plant.

The device samples independently of MQTT, at `SENSOR_INTERVAL_MS` (default
60 seconds), and shows the latest soil percentage, filtered raw ADC,
temperature, pressure, soil state and connectivity on the OLED. The soil
state uses the smoothed percentage. Below the dry threshold (default 30) it
signals `dry` with the red LED; above the wet threshold (default 70) it
signals `wet` with the yellow LED. Otherwise it indicates `normal` with the
green LED. The passive buzzer briefly sounds when entering dry or wet. After
entering dry, the reading must reach 35 to clear it; after entering wet, it
must fall to 65. The 5-point hysteresis and both thresholds are configurable
in `include/team_config.h`. Smoothing and the sampling interval delay state
changes. Extreme values or a disconnected sensor cannot reliably be detected
by this algorithm, so check the plant and sensor rather than relying solely on
the indicator.

`PUBLISH_INTERVAL_MS` currently defaults to `300000` (5 minutes). To use a
different interval, change it in `include/team_config.h`, rebuild, and upload.
For example, `1200000` is 20 minutes. Sampling and alert evaluation continue
at the separate sensor interval during network outages; `PUB` takes an
additional sample before publishing when connected.
Phone alerts depend on received telemetry and can therefore lag a local
state change by roughly one publish interval, plus smoothing and network
delays. Changing the interval does not switch off the soil sensor's power.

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
  "soil_state": "normal",
  "rssi": -61,
  "uptime_s": 2520
}
```

`raw_adc` is the filtered sensor reading, `rssi` is Wi-Fi signal strength in
dBm, and `uptime_s` is time since boot. `soil_state` is `dry`, `normal`, or
`wet`. Temperature and pressure are `null` when unavailable.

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

An MQTT client or Node-RED flow connected to the same EMQX Cloud broker can
subscribe to `plant/T19/#` to inspect live messages. It is not required for
the ESP32 to publish.

### Node-RED dashboard on this Mac

The provided `plant-dashboard-flow.json` is an importable flow for this Mac's
existing FlowFuse Dashboard 2.0 installation. It reuses the existing
`IoT@UCI` dashboard base, theme, and EMQX broker configuration; the broker
configuration is currently named `HiveMQ Cloud` in Node-RED despite pointing
to EMQX. It adds a separate Plant monitor page without replacing the Lab 5
flow.

1. In Terminal, create the initial history file so the first history load
   does not report a missing file:
   ```bash
   touch "$HOME/.node-red/plant-telemetry.jsonl"
   ```
2. Open `http://localhost:1880`, choose menu > Import, select
   `plant-dashboard-flow.json`, and import it. Check both Plant monitor MQTT
   input nodes use your existing EMQX broker on port 8883 with TLS and server
   verification enabled. Configure credentials in Node-RED if required; do not
   put them into the flow file.
3. Deploy, then open `http://localhost:1880/dashboard/plant`. Type `PUB` on
   the ESP32 serial monitor, and verify the readings, state, last-received
   time, and graph. The broker-reported status can be delayed or stale; check
   the last-received time too.
4. Confirm a new line appears in
   `~/.node-red/plant-telemetry.jsonl`. The flow appends telemetry and status
   with UTC receive timestamps and reloads the last 72 hours into the
   moisture chart on deployment or restart. The chart is for visualization;
   the JSONL file is the record. Use the slider below the chart to select a
   time range, or use the mouse wheel over the chart to zoom. The closest
   zoom spans one minute; time labels use minute intervals when zoomed in
   sufficiently. Expand the slider to show the full range. Check Node-RED's
   debug sidebar for file or parsing errors. The file grows without automatic
   rotation.

The logger records messages **received by Node-RED**, not all device
attempts. MQTT QoS 0 cannot guarantee delivery, and Node-RED or network
outages can create gaps that the device does not replay. Keep the Mac powered
and awake with Node-RED running for the whole test, and record its outages
separately. Check storage and logging before starting.

### Railway-hosted dashboard

`plant-dashboard-railway-flow.json` is a separate import for the Railway
Node-RED template with a persistent volume mounted at `/data`. Install
`@flowfuse/node-red-dashboard`, import the flow into a new tab, and enter the
EMQX username and password in the shared MQTT broker configuration. The flow
uses TLS with server certificate verification and writes received telemetry
and status to `/data/plant-telemetry.jsonl`.
The dashboard's Last received field uses Pacific Time (PST or PDT); the
stored receive timestamps remain UTC.

Protect both the editor and dashboard before deployment. For the selected
Railway template, set `NODE_RED_HTTP_NODE_AUTH=true` in the service variables
and redeploy. Verify access from a private browser session, including the
dashboard and its live updates. Do not share credentials or export them in
flow files. The hosted flow has not yet been verified against the live broker
or for 72 hours.

Before the test, verify new records on the volume, restart the service and
confirm history survives, test access from a phone, and check remaining
Railway credit and network restrictions. Download a backup of the log. Trial
or free-tier limits can stop the service; MQTT QoS 0 messages missed while
it is offline will not be replayed.

#### Separate 72-hour test chart

Import `plant-72-hour-chart-flow.json` into a new tab in the Railway
Node-RED editor; do not replace the existing dashboard or its history.
The imported dashboard group references the existing Plant monitor page. If
the editor marks the group as missing its page, edit the `72-hour test`
group and select that existing page. In the **Plant monitor** tab, edit the
existing link-out connected to **Plant telemetry** and add **72-hour telemetry
input** to its targets, keeping its current targets selected. Use a full
deploy so the test log is loaded.

On the Plant monitor dashboard, **Start new 72-hour test** records its exact
UTC start and end and clears only this new chart. An active test cannot be
started again. The chart accepts received telemetry in the half-open interval
`[start, end)`, and its points and test markers are appended to
`/data/plant-72-hour-tests.jsonl`. After a Node-RED restart, the latest test
and its points are restored from that file; starting another test after the
end retains earlier records in the file but shows the latest test on the
chart. The existing telemetry history remains untouched. Chart timestamps
are Node-RED receipt times, not ESP32 sample times.

Before the official run, test the flow in an isolated setup or with a
separate test instance; clicking the button starts a real 72-hour window
and it cannot be reset until that window ends. Check the status, new points,
the volume file, and restart persistence. The test chart does not guarantee
message receipt or record missed offline readings. `PUB` adds a manual
reading, which the telemetry does not label separately; record its time if
used during the test. On a file error, the chart reports an error and stops
adding points until redeployed and successfully restored. The normal
telemetry logger remains separate.

#### Optional ntfy phone alerts

The separate `plant-ntfy-alert-flow.json` can be imported into the Railway
Node-RED editor. Set the service variable `NTFY_TOPIC` to the topic name (not
the URL), and apply the Railway changes. Add a link-out node connected to the
existing Plant telemetry MQTT node, and configure it to link to **Dry alert
input** in the imported flow. Deploy the Node-RED changes.

The flow sends a generic notification when it receives a dry state and
reminders after four hours while dry readings continue. It saves alert state to
`/data/plant-ntfy-state.jsonl` and retries failed requests after five minutes
when another reading arrives. Errors appear in the debug sidebar and service
logs. A successful ntfy request does not guarantee phone delivery. Outages can
delay or miss alerts, and a crash between sending and saving state can cause a
duplicate. Check the phone, service logs, and restart behavior before relying
on the flow.

Unreserved ntfy topics are public: anyone who learns the topic can read and
send messages. Use a random topic, send only generic information, and do not
rely on the topic name as authentication. Test the sensor calibration before
using moisture notifications.

#### Optional alert event log

Import `plant-alert-event-log-flow.json` into a **new tab** in the Railway
Node-RED editor. It does not replace the existing dashboard or ntfy flow.
Connect link-out nodes to its inputs as follows:

1. In **Plant monitor**, edit the existing link-out connected to **Plant
   telemetry** and add **Log soil state input** to its links, leaving the
   existing **Dry alert input** link selected.
2. In **Plant phone alerts**, connect the first output of **Dry alert and
   four-hour reminders** to a new link-out targeting **Log notification
   attempt input**. Keep the existing wire to **Send generic ntfy
   notification**.
3. Connect the output of **Send generic ntfy notification** to another
   link-out targeting **Log notification result input**. Keep the existing
   wire to **Check delivery request**.
4. Connect the output of **Alert errors** to another link-out targeting **Log
   alert error input**. Keep the existing debug wire. Deploy the changes.

The flow appends UTC-timestamped JSON lines to
`/data/plant-alert-events.jsonl` on the Railway volume. It records the first
observed soil state after deployment, subsequent observed state changes,
notification request starts, HTTP acceptance or failure, and alert-flow
errors. An accepted request is not proof of phone delivery; the phone must be
checked separately. Error details remain in the Node-RED debug sidebar and
service logs. The event file excludes the ntfy topic and message.

States are observed from received telemetry, not a complete record of device
activity during MQTT or Node-RED outages. A restart can produce another
initial observation. Event logging begins only after import, wiring, and
deployment; it cannot reconstruct earlier events. If the event file cannot
be written, the event-log error appears in the debug sidebar and service
logs. Verify records and persistence before the unattended run.

#### Optional Railway diagnostics

Import `plant-diagnostics-flow.json` into a new tab; do not replace the
existing flows. Add **Log diagnostic error input** as a target of link-out
nodes connected to each of these existing catch nodes, keeping their existing
wires and link targets:

- **Plant monitor**: **Report dashboard and file errors**.
- **Plant phone alerts**: **Alert errors**.
- **Plant alert event log**: **Event log errors**.

In **Plant monitor**, add a `status` node and configure it to report only the
**Plant telemetry** MQTT input node. Connect the status node to a link-out
targeting **Log MQTT status input**. Deploy. To test, disconnect and reconnect
the Node-RED MQTT broker or restart the Railway service before the official
run, then check the diagnostic file for a connection event. A restart may not
record the preceding disconnect. Do not interrupt the official run just to
test.

`/data/plant-diagnostics.jsonl` contains UTC-timestamped catch-node errors and
MQTT input connection status changes observed by Node-RED. Errors include the
source node ID/type, recognized system error codes, and selected known-safe
reasons; arbitrary error text, message payloads, and ntfy topic names are not
stored. Detailed errors may appear in the debug sidebar and service logs;
review them for sensitive information before sharing. Check that the volume
file actually receives entries. A successful file write does not prove that
all errors were captured.

The status node observes the Node-RED MQTT connection, not the ESP32's Wi-Fi
connection. Events while Node-RED is stopped, ESP32 serial errors, and MQTT
messages lost before receipt are not captured. If the diagnostic file itself
cannot be written, the flow reports the error in Node-RED's debug sidebar and
service logs; it cannot reliably write that failure to the same volume.

### Optional Python MQTT logger

The separate `mqtt_logger.py` reads `secrets.env` in the project directory.
The file is ignored by Git; do not commit or share it. Create it locally with
the following keys (replace the placeholders with your own values):

```dotenv
BROKER=your-emqx-hostname
PORT=8883
USERNAME=your-mqtt-username
PASSWORD=your-mqtt-password
TOPIC=plant/T19/telemetry
LOGFILE=t19_telemetry.jsonl
```

Quote values containing spaces or `#`. `PORT`, `TOPIC`, and `LOGFILE` are
optional; the shown values are defaults. Relative log paths are resolved
against the project directory. Install the dependencies and run:

```bash
python3 -m pip install -r requirements-logger.txt
python3 mqtt_logger.py
```

The logger verifies TLS using the host's trusted CAs and appends JSON Lines
with UTC receive times, raw message payloads, and connection events. The log
can contain sensor data and is not automatically ignored by Git; keep it
private and avoid committing it. It records only what the subscriber receives,
not messages missed while it or the network is offline. It has not been
verified against the team's live broker or for 72 hours. If it runs on your
Mac, it stops recording when your Mac sleeps or leaves the network; use an
always-on host and verify reconnect, storage, and restart behavior before a
reliability run.

For phone access, the dashboard host must remain on and reachable. Same-LAN
access uses `http://<Mac-IP>:1880/dashboard/plant`, if the network permits
device-to-device traffic. For access away from home, use a private VPN such as
Tailscale on both the Mac and phone, then use the Mac's VPN address. Test it
from cellular data before the run. Do not port-forward Node-RED or expose its
editor/dashboard directly to the internet; restrict VPN membership and set up
appropriate Node-RED authentication. The current local Node-RED listener may
also be reachable by other devices on the apartment network.

For a reliability test, set up a subscriber that stays connected and saves
readings for the full test, such as a Node-RED flow writing to a database or
file. Do not rely on an occasional live web-client check as a historical log.
Record the device, calibration, interval, test start and end times, outages,
reboots, and received messages. At a 5-minute interval, about 864 scheduled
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
and hostname against DigiCert Global Root G2, which signs the current EMQX
Cloud broker certificate chain. If the broker changes its certificate
authority, the connection will fail; verify the broker's chain before changing
the trusted CA.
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
