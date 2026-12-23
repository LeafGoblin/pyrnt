#pragma once

#include <stdint.h>

/*
 * GPIO backend: pin access and timing for SerialBus.
 *
 * Here the functions for the hardware logic for setting the lines of the serial bus (high, low)
 * and timing are defined.
 * This depends on your wiring. (e.g. if you handle in/output via two pins or over one)
 * 
 */

/* --- Define for which backend to compile --- */
//#define GPIO_BACKEND_RPI_GPIOD
//#define GPIO_BACKEND_RPI_LGPIO
//#define GPIO_BACKEND_ARDUINO
//#define GPIO_BACKEND_ESP32

/*
 * Line convention.
 *   setTrue(pin)   -> actively pull the line LOW
 *   setFalse(pin)  -> release the line to HIGH (only release, no active pull of pin)
 *   getState(pin)  -> true if the line is currently LOW
 */

namespace gpio {

bool     init(uint8_t pinAtn, uint8_t pinClk, uint8_t pinData, uint8_t pinReset);                 // open the GPIO device; false on failure
void     shutdown();             // release all lines

void     setTrue(uint8_t pin);
void     setFalse(uint8_t pin);
bool     getState(uint8_t pin);

uint32_t micros();               // free-running microsecond counter (wraps)
void     delayMicros(uint32_t us);

}
