#!/usr/bin/env python3
"""Capture a short ESP32-S3 UART log without an interactive monitor."""

import argparse
import sys
import time

import serial


def main() -> int:
    parser = argparse.ArgumentParser()
    parser.add_argument("--port", default="COM5")
    parser.add_argument("--seconds", type=float, default=12.0)
    parser.add_argument("--reset", action="store_true")
    args = parser.parse_args()

    connection = serial.Serial()
    connection.port = args.port
    connection.baudrate = 115200
    connection.timeout = 0.2
    connection.dtr = False
    connection.rts = False
    connection.open()
    try:
        if args.reset:
            connection.rts = True
            time.sleep(0.15)
            connection.rts = False
        deadline = time.monotonic() + args.seconds
        while time.monotonic() < deadline:
            chunk = connection.read(connection.in_waiting or 1)
            if chunk:
                sys.stdout.buffer.write(chunk)
                sys.stdout.buffer.flush()
    finally:
        connection.close()
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
