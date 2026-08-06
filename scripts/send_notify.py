"""Send a notification to the CYD alert device via USB serial."""
import argparse
import sys
import time

import serial


def send_notify(port: str, title: str, body: str, level: str, baud: int = 115200, timeout: float = 3.0) -> int:
    cmd = f"NOTIFY:{title}:{body}"
    if level:
        cmd += f":{level}"
    for attempt in range(2):
        try:
            with serial.Serial(port, baud, timeout=timeout) as ser:
                time.sleep(0.3)
                ser.reset_input_buffer()
                ser.write((cmd + "\n").encode("utf-8"))
                deadline = time.time() + timeout
                while time.time() < deadline:
                    line = ser.readline().decode("utf-8", errors="replace").strip()
                    if line.startswith(("OK:", "ERR:")):
                        print(line)
                        return 0 if line.startswith("OK:") else 1
        except serial.SerialException as e:
            print(f"ERR:SERIAL:{e}", file=sys.stderr)
            return 1
    print("ERR:NO_RESPONSE", file=sys.stderr)
    return 1


def send_clear(port: str, baud: int = 115200, timeout: float = 3.0) -> int:
    for attempt in range(2):
        try:
            with serial.Serial(port, baud, timeout=timeout) as ser:
                time.sleep(0.3)
                ser.reset_input_buffer()
                ser.write(b"CLEAR\n")
                deadline = time.time() + timeout
                while time.time() < deadline:
                    line = ser.readline().decode("utf-8", errors="replace").strip()
                    if line.startswith(("OK:", "ERR:")):
                        print(line)
                        return 0 if line.startswith("OK:") else 1
        except serial.SerialException as e:
            print(f"ERR:SERIAL:{e}", file=sys.stderr)
            return 1
    print("ERR:NO_RESPONSE", file=sys.stderr)
    return 1


def main() -> int:
    ap = argparse.ArgumentParser(description="Send notification to CYD alert device")
    ap.add_argument("title", nargs="?", help="Notification title")
    ap.add_argument("body", nargs="?", default="", help="Notification body")
    ap.add_argument("--level", choices=["normal", "warning", "critical"], default="", help="Alert level")
    ap.add_argument("--clear", action="store_true", help="Clear all notifications")
    ap.add_argument("--port", default="COM5", help="Serial port (default COM5)")
    args = ap.parse_args()

    if args.clear:
        return send_clear(args.port)
    if not args.title:
        ap.error("title is required (or use --clear)")
    return send_notify(args.port, args.title, args.body, args.level)


if __name__ == "__main__":
    sys.exit(main())
