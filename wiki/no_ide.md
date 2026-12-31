# Terminal Workflow (No Arduino IDE)

This guide covers building, flashing, and monitoring the M5Stack Tab5 from the terminal with Arduino CLI and `make`. You don't need the Arduino IDE.

## Prerequisites

- macOS with Homebrew
- Python 3 with Pillow (`pip3 install -r setup/requirements.txt`)
- M5Stack Tab5 connected by USB-C, using a cable that carries data

## 1. Install Arduino CLI

```bash
brew install arduino-cli
arduino-cli version
```

## 2. Add the M5Stack board package

```bash
arduino-cli config init
arduino-cli config add board_manager.additional_urls https://static-cdn.m5stack.com/resource/arduino/package_m5stack_index.json
arduino-cli core update-index
arduino-cli core install m5stack:esp32
```

To confirm the install and find the exact board name for the Tab5:

```bash
arduino-cli core list
arduino-cli board listall | grep -i tab5
```

Put the board name you find into `FQBN` in `config.mk`.

## 3. Install libraries

Libraries are listed in `setup/libraries.txt`, one per line:

```
M5Unified
```

Install them with:

```bash
make libs
```

To install a single library by hand:

```bash
arduino-cli lib install "M5Unified"
arduino-cli lib list
arduino-cli lib upgrade
```

To pin a version, add it to `setup/libraries.txt`, for example `M5Unified@0.2.7`.

## 4. Find the port

Connect the Tab5, then run:

```bash
make ports

# OR
# list all the ports
ls /dev/cu.* 

```

This lists every connected board and its port. The Makefile tries to detect the port automatically by looking for `usbmodem` or `usbserial` in the name. To use a different port, pass it on the command line:

```bash
make flash PORT=/dev/cu.usbmodem1201
```

## 5. Build, flash, and monitor

```bash
make generate   # regenerate wifi_config.h and icons.h
make build      # compile (runs generate first)
make flash      # upload to the Tab5
make monitor    # open the serial monitor at 115200 baud
```

To leave the serial monitor, press `Ctrl+C`.

## Settings

All settings that may change are in `config.mk`:

```make
FQBN      = m5stack:esp32:m5stack_tab5
SKETCH    = main
BAUD      = 115200
LIBS_FILE = setup/libraries.txt
```

Change the board, sketch folder, or baud rate there. The Makefile reads it automatically.

## Download mode

If the upload fails or the port doesn't appear:

1. Hold the **BOOT** button.
2. Press and release **RESET** while holding BOOT.
3. Release **BOOT**.
4. Run `make flash` again.

## Troubleshooting

- **Port not listed:** Check the cable first. Many USB-C cables only charge. Then run `make ports` again.
- **"missing separator" in make:** Makefile indentation must use real tab characters, not spaces.
- **Wrong board or compile errors about the board:** Run `arduino-cli board listall | grep -i tab5` and compare with `FQBN` in `config.mk`.
- **Library not found:** Run `make libs`, then `arduino-cli lib list` to confirm it installed.
- **Upload fails midway:** Put the Tab5 in download mode and try again.
- **Serial monitor is blank:** Make sure the baud rate is 115200, then press RESET on the Tab5 while the monitor is open.

## Useful commands

```bash
arduino-cli board list          # connected boards and ports
arduino-cli core list           # installed board packages
arduino-cli lib list            # installed libraries
arduino-cli lib upgrade         # update all libraries
make clean                      # remove the build folder
```



```bash

# List all ports
ls /dev/cu.*

# List and port names
arduino-cli board list

# Find Fully Qualified Board Name (FQBN) for a board "tab5" 
arduino-cli board listall | grep -i tab5



```





