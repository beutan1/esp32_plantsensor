#!/usr/bin/env python3
"""Log MQTT telemetry and connection events to a JSON Lines file."""

import json
import sys
from datetime import datetime, timezone, timedelta
from pathlib import Path

import paho.mqtt.client as mqtt
from dotenv import dotenv_values

PROJECT_DIR = Path(__file__).resolve().parent
SECRETS_FILE = PROJECT_DIR / "secrets.env"

def load_config(path=SECRETS_FILE):
    if not path.is_file():
        raise ValueError(f"Configuration file not found: {path}")
    values = dotenv_values(path, interpolate=False)
    required = ("BROKER", "USERNAME", "PASSWORD")
    missing = [key for key in required if not values.get(key)]
    if missing:
        raise ValueError(f"Missing values in {path.name}: {', '.join(missing)}")
    try:
        port = int(values.get("PORT") or "8883")
    except ValueError as exc:
        raise ValueError("PORT must be an integer between 1 and 65535") from exc
    if not 1 <= port <= 65535:
        raise ValueError("PORT must be an integer between 1 and 65535")
    logfile = Path(values.get("LOGFILE") or "t19_telemetry.jsonl").expanduser()
    if not logfile.is_absolute():
        logfile = PROJECT_DIR / logfile
    return {
        "broker": values["BROKER"],
        "username": values["USERNAME"],
        "password": values["PASSWORD"],
        "port": port,
        "topic": values.get("TOPIC") or "plant/T19/telemetry",
        "logfile": logfile,
    }


def write_record(logfile, event, **fields):
    PST = timezone(timedelta(hours=-8), "PST")
    record = {
        "timestamp": datetime.now(PST).isoformat(),
        "event": event,
        **fields,
    }
    with logfile.open("a", encoding="utf-8") as log:
        log.write(json.dumps(record, ensure_ascii=True) + "\n")


def on_connect(client, userdata, flags, reason_code, properties):
    if reason_code.is_failure:
        write_record(userdata["logfile"], "connect_failed", reason=str(reason_code))
        raise RuntimeError(f"MQTT connection rejected: {reason_code}")
    write_record(userdata["logfile"], "connected")
    result, mid = client.subscribe(userdata["topic"], qos=0)
    if result != mqtt.MQTT_ERR_SUCCESS:
        raise RuntimeError(f"MQTT subscribe request failed: {mqtt.error_string(result)}")
    print(f"Connected; subscribing to {userdata['topic']} (request {mid})", flush=True)


def on_subscribe(client, userdata, mid, reason_code_list, properties):
    if any(code.is_failure for code in reason_code_list):
        reason = ", ".join(str(code) for code in reason_code_list)
        write_record(userdata["logfile"], "subscribe_failed", reason=reason)
        raise RuntimeError(f"MQTT subscription rejected: {reason}")
    write_record(userdata["logfile"], "subscribed", topic=userdata["topic"])
    print(f"Subscribed to {userdata['topic']}", flush=True)


def on_message(client, userdata, msg):
    payload = msg.payload.decode("utf-8", errors="replace")
    write_record(userdata["logfile"], "message", topic=msg.topic, payload=payload)
    print(f"Recorded message on {msg.topic}", flush=True)


def on_disconnect(client, userdata, disconnect_flags, reason_code, properties):
    write_record(userdata["logfile"], "disconnected", reason=str(reason_code))
    print(f"Disconnected: {reason_code}", flush=True)


def on_connect_fail(client, userdata):
    write_record(userdata["logfile"], "connection_retry")
    print("Connection failed; retrying", file=sys.stderr, flush=True)


def main():
    try:
        config = load_config()
        write_record(config["logfile"], "logger_start", topic=config["topic"])
        client = mqtt.Client(mqtt.CallbackAPIVersion.VERSION2, userdata=config)
        client.username_pw_set(config["username"], config["password"])
        client.tls_set()
        client.on_connect = on_connect
        client.on_subscribe = on_subscribe
        client.on_message = on_message
        client.on_disconnect = on_disconnect
        client.on_connect_fail = on_connect_fail
        client.connect_async(config["broker"], config["port"], keepalive=60)
        print(f"Connecting to {config['broker']}:{config['port']}; log: {config['logfile']}", flush=True)
        try:
            client.loop_forever(retry_first_connection=True)
        except KeyboardInterrupt:
            print("Stopping logger", flush=True)
            client.disconnect()
        finally:
            write_record(config["logfile"], "logger_stop")
    except (OSError, ValueError, RuntimeError) as exc:
        print(f"Logger error: {exc}", file=sys.stderr, flush=True)
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main())
