# Usage: make <backend>      e.g. make raspi (TODO: make esp32 | make arduino)

BUILD := build

# ---- Settings (override like: make arduino ARDUINO_FQBN=arduino:avr:mega) ----
ESP32_FQBN   ?= esp32:esp32:esp32
ARDUINO_FQBN ?= arduino:avr:uno
PORT         ?=
DEBUG		 ?= 0

# Debug builds get their own folder, e.g. build/raspi-debug
ifeq ($(DEBUG),1)
  SUFFIX        := -debug
  CMAKE_TYPE    := Debug
else
  CMAKE_TYPE    := Release
endif

# On a Pi, use its own gcc/g++. Anywhere else, cross-compile for 64-bit Pi OS.
ifneq ($(filter aarch64 armv7l armv6l,$(shell uname -m)),)
  RASPI_PREFIX ?=
else
  RASPI_PREFIX ?= aarch64-linux-gnu-
  RASPI_CROSS  := -DCMAKE_SYSTEM_NAME=Linux -DCMAKE_SYSTEM_PROCESSOR=aarch64
endif

# Adds include/ to the header search path if the folder exists
INCLUDES := $(if $(wildcard include),-I$(CURDIR)/include)

.PHONY: help raspi clean
.DEFAULT_GOAL := help

help:
	@echo "Usage: make <backend>"
	@echo "  raspi     Raspberry Pi (CMake + gcc/g++)"
#	@echo "  esp32     ESP32 (arduino-cli, $(ESP32_FQBN))"
#	@echo "  arduino   Arduino (arduino-cli, $(ARDUINO_FQBN))"
	@echo "  clean     Delete all build output"	
	@echo "Add DEBUG=1 for a debug build."


# "make raspi-lgpio" builds build/raspi-lgpio, "make raspi-gpiod" builds build/raspi-gpiod.
# $* is the part after "raspi-", i.e. the GPIO library.
raspi-lgpio raspi-gpiod: raspi-%:
	cmake -S . -B $(BUILD)/$@$(SUFFIX) $(RASPI_CROSS) \
	  -DCMAKE_C_COMPILER=$(RASPI_PREFIX)gcc \
	  -DCMAKE_CXX_COMPILER=$(RASPI_PREFIX)g++ \
	  -DCMAKE_BUILD_TYPE=$(CMAKE_TYPE) \
	  -DGPIO_BACKEND=$*
	cmake --build $(BUILD)/$@$(SUFFIX)

clean:
	rm -r $(BUILD)/*