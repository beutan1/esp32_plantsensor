#!/usr/bin/env python3
"""
MQTT Logger for CS147 Plant Sensor 72-Hour Reliability Test
Subscribes to plant/T19/telemetry and logs all messages with timestamps

Usage:
    python3 mqtt_logger.py

Before running, edit the configuration below with your HiveMQ credentials:
- BROKER: Your HiveMQ Cloud hostname
- USERNAME: Your MQTT username
- PASSWORD: Your MQTT password
"""

import paho.mqtt.client as mqtt
import json
import sys
from datetime import datetime

# ===== CONFIGURATION =====
# Edit these with your HiveMQ Cloud credentials
BROKER = "YOUR_HIVEMQ_HOSTNAME"  # e.g., "a1b2c3d4.s1.eu.hivemq.cloud"
PORT = 8883
USERNAME = "YOUR_USERNAME"
PASSWORD = "YOUR_PASSWORD"
TOPIC = "plant/T19/telemetry"
LOGFILE = "t19_telemetry.jsonl"
# ========================

message_count = 0
start_time = None
failed_to_connect = False


def on_connect(client, userdata, flags, rc):
    """Called when client connects to broker"""
    global start_time, failed_to_connect
    
    if rc == 0:
        failed_to_connect = False
        start_time = datetime.now()
        print(f"\n{'='*70}")
        print(f"[{datetime.now()}] ✓ CONNECTED to MQTT broker")
        print(f"{'='*70}")
        print(f"Broker:  {BROKER}:{PORT}")
        print(f"Topic:   {TOPIC}")
        print(f"Log:     {LOGFILE}")
        print(f"Started: {start_time.strftime('%Y-%m-%d %H:%M:%S')}")
        print(f"{'='*70}\n")
        print("Waiting for telemetry messages...")
        print("(Press Ctrl+C to stop)\n")
        
        client.subscribe(TOPIC)
    else:
        failed_to_connect = True
        print(f"✗ Connection failed with return code {rc}")
        sys.exit(1)


def on_message(client, userdata, msg):
    """Called when a message is received"""
    global message_count
    
    try:
        payload = json.loads(msg.payload.decode())
        log_entry = {
            "timestamp": datetime.now().isoformat(),
            "device_data": payload
        }
        
        with open(LOGFILE, "a") as f:
            f.write(json.dumps(log_entry) + "\n")
        
        message_count += 1
        
        # Print status every 5 messages
        if message_count % 5 == 0:
            soil = payload.get('soil_pct', '?')
            temp = payload.get('temp_c', '?')
            seq = payload.get('seq', '?')
            rssi = payload.get('rssi', '?')
            
            elapsed = (datetime.now() - start_time).total_seconds() / 60
            rate = message_count / (elapsed / 20) * 100 if elapsed > 0 else 0
            
            print(f"  [{message_count:3d}] Seq:{seq:3d}  Soil:{soil:5.1f}%  "
                  f"Temp:{str(temp):6.1f}°C  RSSI:{rssi:3d}dBm  "
                  f"Time:{datetime.now().strftime('%H:%M:%S')}")
            
            if message_count % 20 == 0:
                print(f"       → Delivery rate so far: {rate:.1f}% (elapsed: {elapsed:.0f} min)\n")
    
    except json.JSONDecodeError:
        print(f"✗ Invalid JSON: {msg.payload.decode()[:100]}")
    except Exception as e:
        print(f"✗ Error processing message: {e}")


def on_disconnect(client, userdata, rc):
    """Called when client disconnects from broker"""
    if rc != 0:
        print(f"\n✗ Unexpected disconnection: {rc}")
    else:
        print(f"\n✓ Disconnected cleanly")


def main():
    """Main function"""
    print(f"\nCS147 Plant Sensor 72-Hour Test Logger")
    print(f"{'='*70}\n")
    
    # Validate configuration
    if BROKER == "YOUR_HIVEMQ_HOSTNAME":
        print("✗ ERROR: You must edit BROKER, USERNAME, and PASSWORD in this script")
        print(f"\nExample:")
        print(f"  BROKER = 'a1b2c3d4.s1.eu.hivemq.cloud'")
        print(f"  USERNAME = 'your_username'")
        print(f"  PASSWORD = 'your_password'")
        sys.exit(1)
    
    print(f"Configuration:")
    print(f"  Broker:   {BROKER}:{PORT}")
    print(f"  Username: {USERNAME}")
    print(f"  Topic:    {TOPIC}")
    print(f"  Log file: {LOGFILE}")
    print(f"\nConnecting...\n")
    
    # Create MQTT client
    client = mqtt.Client(mqtt.CallbackAPIVersion.VERSION2)
    client.username_pw_set(USERNAME, PASSWORD)
    client.tls_set(ca_certs=None)  # Use system CA bundle
    client.tls_insecure = False
    
    # Set callbacks
    client.on_connect = on_connect
    client.on_message = on_message
    client.on_disconnect = on_disconnect
    
    # Connect and loop
    try:
        client.connect(BROKER, PORT, keepalive=60)
        client.loop_forever()
    
    except KeyboardInterrupt:
        print(f"\n{'='*70}")
        print(f"✓ STOPPED by user at {datetime.now().strftime('%Y-%m-%d %H:%M:%S')}")
        print(f"{'='*70}")
        
        if start_time:
            elapsed = (datetime.now() - start_time).total_seconds() / 3600
            print(f"\nTest Duration:    {elapsed:.2f} hours")
            print(f"Total Messages:   {message_count}")
            
            if elapsed > 0:
                expected = int(elapsed * 3)  # 1 message per 20 minutes = 3/hour
                rate = (message_count / expected * 100) if expected > 0 else 0
                print(f"Expected (at 20-min interval): ~{expected}")
                print(f"Delivery Rate:    {rate:.1f}%")
            
            print(f"Log File:         {LOGFILE}")
            print(f"Status:           {'✅ PASS' if message_count > 0 else '❌ FAIL - No messages'}")
        
        print(f"\n{'='*70}\n")
        client.disconnect()
    
    except Exception as e:
        print(f"✗ Connection error: {e}")
        print(f"\nTroubleshooting:")
        print(f"  1. Check broker hostname: {BROKER}")
        print(f"  2. Check username/password")
        print(f"  3. Verify network allows port 8883")
        print(f"  4. Check HiveMQ Cloud dashboard for broker status")
        sys.exit(1)


if __name__ == "__main__":
    main()
