# Light Control

Control Govee lights from an M5Stack Tab5 over the local network, using UDP. The project is built, flashed, and monitored from the terminal with `make` and Arduino CLI.

## Project layout

```
.
├── config/
│   └── wifi.cfg            Wi-Fi credentials (not committed)
├── helpers/
│   ├── make_config.py      Generates main/wifi_config.h from wifi.cfg
│   └── make_icons.py       Generates main/gui/icons.h from the PNGs
├── image/                  Source PNG icons
├── main/
│   ├── main.ino            Entry point
│   ├── devices.cpp/.h      Lights, Govee commands, touch handling
│   ├── wifi_config.h       Generated
│   └── gui/
│       ├── button.h        Button struct
│       ├── layout.h        Screen positions and sizes
│       ├── ui.h            Drawing
│       └── icons.h         Generated
├── setup/
│   ├── python_setup.sh
│   ├── requirements.txt
│   └── libraries.txt       Arduino libraries
├── config.mk               Board, port, and sketch settings
└── Makefile
```

## Requirements

- macOS with Homebrew
- Python 3 with Pillow (`pip3 install -r setup/requirements.txt`)
- Arduino CLI (`brew install arduino-cli`) or Arduino IDE
- M5Stack Tab5 connected by USB-C, using a cable that carries data
- Govee lights with LAN Control enabled in the Govee Home app

## First-time setup

1. Create `config/wifi.cfg`:

   ```ini
   [wifi]
   ssid = YOUR_SSID
   password = YOUR_PASSWORD
   ```

2. Install the M5Stack board package (or follow this guide to [Setup Arduino IDE and Board](https://docs.m5stack.com/en/arduino/m5tab5/program)):

   ```bash
   arduino-cli config init
   arduino-cli config add board_manager.additional_urls https://static-cdn.m5stack.com/resource/arduino/package_m5stack_index.json
   arduino-cli core update-index
   arduino-cli core install m5stack:esp32
   ```

3. Confirm the board name for the Tab5 and set it as `FQBN` in `config.mk` if it differs:

   ```bash
   arduino-cli board listall | grep -i tab5
   ```

4. Install the libraries:

   ```bash
   make libs
   ```

## Usage

```bash
make ports      # list connected boards and their ports
make libs       # install libraries from setup/libraries.txt
make generate   # regenerate wifi_config.h and icons.h
make build      # generate headers, then compile
make flash      # upload to the Tab5
make monitor    # open the serial monitor at 115200 baud
make clean      # remove the build folder
```

To use a different port:

```bash
make flash PORT=/dev/cu.usbmodem1201
```

To leave the serial monitor, press `Ctrl+C`.

If the upload fails or the port doesn't appear, put the Tab5 in download mode: hold BOOT, press and release RESET while holding BOOT, then release BOOT. Run `make flash` again.

## Settings

Settings that may change are in `config.mk`:

```make
FQBN      = m5stack:esp32:m5stack_tab5
SKETCH    = main
BAUD      = 115200
LIBS_FILE = setup/libraries.txt
```

Other changes:

- **Wi-Fi:** edit `config/wifi.cfg`, then run `make build`.
- **Icons:** replace the PNGs in `image/`, then run `make build`.
- **Light IPs and names:** edit `main/devices.cpp`.
- **Button layout:** edit `main/gui/layout.h`.
- **Colors:** edit `main/gui/ui.h`.

## Troubleshooting

- **Port not found:** check the cable, then run `make ports`.
- **Lights don't respond:** make sure LAN Control is on in the Govee Home app, and that the lights and the Tab5 are on the same network.
- **Cards control the wrong lamp:** tap a card and see which lamp turns on, then swap the IPs in `main/devices.cpp`.
- **Icons missing:** confirm the icon size in `helpers/make_icons.py` matches `ICON_W` and `ICON_H` in `main/gui/layout.h`.
- **"missing separator" from make:** Makefile indentation must use tab characters, not spaces.
- **Serial monitor blank:** confirm the baud rate is 115200, then press RESET on the Tab5 while the monitor is open.

## Notes

- Keep `config/wifi.cfg` out of version control. It holds your Wi-Fi password.
- The Govee LAN protocol is community-documented. Check Govee's current documentation if a model doesn't respond.