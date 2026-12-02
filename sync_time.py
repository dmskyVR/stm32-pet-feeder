#!/usr/bin/env python3

from datetime import datetime
import serial
import time

PORT = "/dev/ttyACM0"
BAUD = 115200

def main():
    with serial.Serial(PORT, BAUD, timeout=2) as ser:
        time.sleep(0.2)
        ser.reset_input_buffer()
        now = datetime.now()
        command = now.strftime("TIME:%H:%M:%S\n")
        print(f"Sending: {command.strip()}")
        ser.write(command.encode("ascii"))
        ser.flush()
        deadline = time.monotonic() + 5
        while time.monotonic() < deadline:
            response = ser.readline().decode(
                "ascii", errors="replace"
            ).strip()
            if not response:
                continue
            print(f"STM32: {response}")
            if response == "RTC: Time synchronized":
                print("RTC synchronization successful!")
                return
            if response in (
                "RTC: I2C write failed",
                "UART: Invalid time command",
                "UART: Command too long",
            ):
                print("RTC synchronization failed.")
                return
        print("Timed out waiting for RTC confirmation.")

if __name__ == "__main__":
    main()
