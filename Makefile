ARDUINO_CLI ?= arduino-cli
PYTHON ?= python3
FQBN ?= m5stack:esp32:m5stack_tab5
SKETCH ?= main
PORT ?= /dev/cu.usbmodem1101

-include config.mk

BAUD ?= 115200
LOG_LEVEL ?= 3
LOG_LEVEL_CODE := $(LOG_LEVEL)

ifeq ($(LOG_LEVEL),OFF)
LOG_LEVEL_CODE := 0
else ifeq ($(LOG_LEVEL),ERROR)
LOG_LEVEL_CODE := 1
else ifeq ($(LOG_LEVEL),INFO)
LOG_LEVEL_CODE := 2
else ifeq ($(LOG_LEVEL),DEBUG)
LOG_LEVEL_CODE := 3
endif

ifneq ($(filter $(LOG_LEVEL),0 1 2 3 OFF ERROR INFO DEBUG),$(LOG_LEVEL))
$(error LOG_LEVEL must be 0/OFF, 1/ERROR, 2/INFO, or 3/DEBUG)
endif

.PHONY: generate config icons themes build upload flash monitor

generate: config icons themes

config:
	$(PYTHON) helpers/make_config.py

icons:
	$(PYTHON) helpers/make_icons.py

themes:
	$(PYTHON) helpers/make_themes.py

build: generate
	$(ARDUINO_CLI) compile --fqbn "$(FQBN)" --build-property "compiler.cpp.extra_flags=-DLOG_LEVEL=$(LOG_LEVEL_CODE)" "$(SKETCH)"

upload:
	@test -n "$(PORT)" || { echo "Set PORT, e.g. make upload PORT=/dev/cu.usbmodem1101"; exit 1; }
	$(MAKE) build
	$(ARDUINO_CLI) upload --fqbn "$(FQBN)" --port "$(PORT)" "$(SKETCH)"

flash: upload

monitor:
	@test -n "$(PORT)" || { echo "Set PORT, e.g. make monitor PORT=/dev/cu.usbmodem1101"; exit 1; }
	$(ARDUINO_CLI) monitor --port "$(PORT)" --config "baudrate=$(BAUD)"
