# Repository Instructions

## Build and run

- First-time Python setup:
  - `setup/python_setup.sh` creates `.venv` with `uv` and installs `setup/requirements.txt`.
  - Or activate an existing environment with `source .venv/bin/activate` and install with `python3 -m pip install -r setup/requirements.txt`.
- Arduino requirements are M5Stack Tab5 board support and the `M5Unified` library.
- Create `config/wifi.cfg` before building:

  ```ini
  [wifi]
  ssid = YOUR_SSID
  password = YOUR_PASSWORD
  ```

- `make generate` runs all source generators. `make build` runs generation and then Arduino CLI compilation.
- Default build settings come from the Makefile: FQBN `m5stack:esp32:m5stack_tab5`, sketch `main`, and log level `DEBUG` (level 3).
- Override settings on the command line, for example:
  - `make build FQBN=m5stack:esp32:m5stack_tab5`
  - `make build LOG_LEVEL=INFO`
  - `make upload PORT=/dev/cu.usbmodem1101`
- An optional `config.mk` is included by Make, but is not currently tracked. It can override `FQBN`, `SKETCH`, `PORT`, `BAUD`, `LOG_LEVEL`, `PYTHON`, or `ARDUINO_CLI`.
- `make upload`/`make flash` builds first, then uploads with Arduino CLI. `make monitor` opens a 115200-baud serial monitor by default.
- Find the board port with `arduino-cli board list` or `ls /dev/cu.*`.
- There is no automated test or lint suite in this repository. Use `make build` as the primary validation, and run individual generators directly when changing their inputs:
  - `python3 helpers/make_config.py`
  - `python3 helpers/make_icons.py`
  - `python3 helpers/make_themes.py`

## Architecture

- `main/main.ino` is the Arduino entry point. `setup()` connects Wi-Fi, starts the clock and UDP device service, and performs the initial UI draw. `loop()` handles M5 touches, redraws when needed, sends queued UDP packets, updates the clock, and runs at roughly 20 ms.
- `main/devices.cpp/.h` owns the two-light runtime state, levels, themes, touch dispatch, and Govee UDP command queue. Commands are sent at 50 ms intervals to port `4003`.
- `main/gui/ui.h` draws cards and controls using M5Unified; `main/gui/layout.h` defines screen coordinates and the 720-pixel layout. `main/gui/button.h` provides hit-testing for touch targets.
- `main/clock.cpp/.h` manages Pacific-time NTP synchronization and redraws the header.
- Configuration is compiled into headers:
  - `config/wifi.cfg` -> `main/wifi_config.h` (ignored by Git)
  - `config/lights.ini` and `config/themes/*.ini` -> `main/gui/themes.h`
  - `image/*.png` -> `main/gui/icons.h`
- `main/gui/icons.h`, `main/gui/themes.h`, and `main/wifi_config.h` are generated outputs; edit their source inputs or generators instead of hand-editing them.

## Configuration conventions

- Keep `config/wifi.cfg` local; it is deliberately ignored and contains the Wi-Fi password.
- Light configuration currently requires exactly two sections named `[Tower]` and `[Lamp]` in `config/lights.ini`. Both require `ip` and `model`; names and layout positions are coupled to `main/gui/layout.h` and `main/devices.cpp`.
- Theme files must be named `NN-name.ini`, have unique numeric prefixes, and contain `[theme] name` plus `[Tower]` and `[Lamp]` sections. Theme names are limited to 12 characters.
- Theme light values use `OFF`, `LOW`, `MEDIUM`, `HIGH`, or `MAX` and RGB colors as three integers from 0 to 255.
- `main/devices.cpp` has a compile-time assertion that `GENERATED_LIGHT_COUNT == 2`; the current Tab5 layout does not support changing the light count.
- `helpers/make_icons.py` uses 120x180 monochrome bitmaps. The dimensions must match `ICON_W` and `ICON_H` in `main/gui/layout.h`.
- Source PNG names are fixed by `make_icons.py`: `desk_lamp_315x560.png` maps to the Lamp and `floor_lamp_315x560.png` maps to the Tower.

## Code conventions

- Runtime logging uses `LOG_ERROR`, `LOG_INFO`, and `LOG_DEBUG` in `main/log.h`. Log verbosity is compiled in through `-DLOG_LEVEL=<n>` by `make build LOG_LEVEL=...`; accepted levels are `OFF`/0, `ERROR`/1, `INFO`/2, and `DEBUG`/3.
- `LevelMap` is the canonical mapping between `Level` values and the Govee brightness percentages `0/25/50/75/100`.
- Govee LAN commands are JSON strings sent through `WiFiUDP` on port `4003`. New packets should be added to the existing send queue rather than sent directly from touch handlers; `devicesService()` performs actual transmission with a 50 ms throttle.
- Touch changes return `true` from `handleTouch()` when the UI needs a redraw. `main/main.ino` owns the redraw after a press.
- UI geometry uses integer coordinates and `Button.contains()` hit-testing. Preserve the link between a `Button` in `main/gui/layout.h`, its `Light` field in `devices.cpp`, and its drawing/action handling.
