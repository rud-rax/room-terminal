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

## Finding the light IPs

The Govee lights answer a discovery broadcast on the local network. A small listener on your Mac catches their replies, and each reply contains the light's IP and model.

1. Turn on LAN Control for each light in the Govee Home app, and make sure the lights are on.

2. Start the listener in one terminal. It stays open and prints every reply:

   ```bash
   python3 -c "
   import socket
   s = socket.socket(socket.AF_INET, socket.SOCK_DGRAM)
   s.setsockopt(socket.SOL_SOCKET, socket.SO_REUSEADDR, 1)
   s.bind(('0.0.0.0', 4002))
   while True:
       data, addr = s.recvfrom(2048)
       print(addr[0], data.decode(errors='replace'), flush=True)
   "
   ```

3. In a second terminal, send the scan request. Repeat it a few times, since a light may miss the first packet:

   ```bash
   for i in 1 2 3; do
     echo '{"msg":{"cmd":"scan","data":{"account_topic":"reserve"}}}' | nc -u -w 1 239.255.255.250 4001
     sleep 1
   done
   ```

4. Each light replies in the first terminal with a line like this:

   ```
   192.168.1.184 {"msg":{"cmd":"scan","data":{"ip":"192.168.1.184",...,"sku":"H6004",...}}}
   ```

   The first value is the light's IP address, and `sku` is its model. Write down each IP.

5. Stop the listener with `Ctrl+C`.

**Matching IPs to lamps:** The scan doesn't tell you which lamp is which. To check, send a test command to one IP and watch which lamp responds:

```bash
echo '{"msg":{"cmd":"turn","data":{"value":0}}}' | nc -u -w 1 192.168.1.184 4003
```

Use `value: 1` to turn it back on.

**Keeping the IPs fixed:** Dynamic addresses can change after a reboot. Reserve each light's IP in your router's DHCP settings, under names such as "DHCP reservation" or "Address reservation", using the light's MAC address. The MAC is shown in the router's connected-devices list next to the light's IP.

**If only one light replies:** Confirm LAN Control is on for both lights, power-cycle the one that's silent, and run the scan again. Some lights reply only after a second or third scan packet.



## Modifications :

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
- The Govee LAN protocol is community-documented. Check Govee's current [documentation](https://developer.govee.com/reference/get-you-devices) if a model doesn't respond.
