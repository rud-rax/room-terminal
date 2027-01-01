ARDUINO_CLI ?= arduino-cli
PYTHON ?= python3
FQBN ?= m5stack:esp32:m5stack_tab5
SKETCH ?= main
PORT ?=

-include config.mk

.PHONY: generate config icons themes build upload flash

generate: config icons themes

config:
	$(PYTHON) helpers/make_config.py

icons:
	$(PYTHON) helpers/make_icons.py

themes:
	$(PYTHON) helpers/make_themes.py

build: generate
	$(ARDUINO_CLI) compile --fqbn "$(FQBN)" "$(SKETCH)"

upload:
	@test -n "$(PORT)" || { echo "Set PORT, e.g. make upload PORT=/dev/cu.usbmodem1101"; exit 1; }
	$(MAKE) build
	$(ARDUINO_CLI) upload --fqbn "$(FQBN)" --port "$(PORT)" "$(SKETCH)"

flash: upload
