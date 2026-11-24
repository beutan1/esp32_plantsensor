#!/usr/bin/env python3
"""
Test Script: Verify WiFi + MQTT firmware is working
Run this AFTER uploading firmware and provisioning credentials
"""

import serial
import time
import sys

def test_plant_sensor():
    """Quick tests to verify the firmware is working"""
    
    try:
        # Connect to ESP32 (adjust port as needed: /dev/ttyUSB0, /dev/cu.USBSERIAL-*, etc.)
        ser = serial.Serial('/dev/cu.USBSERIAL-14420', 115200, timeout=2)
        time.sleep(2)
        
        print("=" * 60)
        print("Plant Sensor WiFi + MQTT Verification")
        print("=" * 60)
        print()
        
        # Test 1: Check STATUS
        print("[TEST 1] Checking device status...")
        ser.write(b'STATUS\n')
        time.sleep(1)
        response = ser.read(1024).decode('utf-8', errors='ignore')
        print(response[:300])
        
        if 'connected' in response.lower() or 'wifi' in response.lower():
            print("✅ Device is responsive")
        else:
            print("⚠️  No clear response - check Serial Monitor manually")
        
        print()
        
        # Test 2: Try to publish
        print("[TEST 2] Testing MQTT publish...")
        ser.write(b'PUB\n')
        time.sleep(2)
        response = ser.read(1024).decode('utf-8', errors='ignore')
        
        if 'published' in response.lower() or 'seq' in response.lower():
            print("✅ Message published successfully")
        else:
            print("⚠️  Publish test inconclusive")
        
        print()
        print("=" * 60)
        print("Next: Open HiveMQ Web Client and subscribe to:")
        print("  Topic: plant/T19/#")
        print("=" * 60)
        
        ser.close()
        
    except FileNotFoundError:
        print("❌ Serial port not found!")
        print("   Try: /dev/cu.USBSERIAL-* or /dev/ttyUSB*")
        print("   Or use Arduino IDE Serial Monitor instead")
    except Exception as e:
        print(f"❌ Error: {e}")
        print("   Make sure ESP32 is connected and device is booted")

if __name__ == '__main__':
    test_plant_sensor()
