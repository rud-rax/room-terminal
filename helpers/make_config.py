from configparser import ConfigParser
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
CONFIG = ROOT / "config" / "wifi.cfg"
OUTPUT = ROOT / "main" / "wifi_config.h"


def c_str(value: str) -> str:
    # Escape backslashes and quotes so the value is a valid C string
    escaped = value.replace("\\", "\\\\").replace('"', '\\"')
    return f'"{escaped}"'


def main():
    # interpolation=None keeps characters like % in passwords intact
    cfg = ConfigParser(interpolation=None)
    if not cfg.read(CONFIG):
        raise SystemExit(f"Config file not found: {CONFIG}")

    ssid = cfg.get("wifi", "ssid")
    password = cfg.get("wifi", "password")

    with OUTPUT.open("w") as f:
        f.write("#pragma once\n\n")
        f.write(f"const char* WIFI_SSID = {c_str(ssid)};\n")
        f.write(f"const char* WIFI_PASS = {c_str(password)};\n")

    print(f"Wrote {OUTPUT}")


if __name__ == "__main__":
    main()