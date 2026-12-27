// Raspberry Pi GPIO backend, using the lgpio library.
//
//   sudo apt install liblgpio-dev       (Raspberry Pi OS / Debian)
//
// lgpio works on all Pi models including the Pi 5
//
// Each bus line is claimed once as an OPEN-DRAIN output:
//   write 0 -> line pulled LOW   (asserted)
//   write 1 -> line released     (external pull-up takes it HIGH)
// Reading the line returns the real level on the pin, so we see the
// printer pulling it low too.

#include "gpio_backend.h"

#ifdef GPIO_BACKEND_RPI_LGPIO

#include <lgpio.h>

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <time.h>

#ifdef DEBUG
#include <iostream>
#endif

namespace gpio {

static int  chip = -1;
static bool claimed[64] = {};

// Pi 5: the header GPIOs are on gpiochip4 (newer kernels keep a symlink).
// Older models: gpiochip0. Override with env var PRINTER_GPIO_CHIP.
static int detectChip()
{
    if (const char* env = std::getenv("PRINTER_GPIO_CHIP"))
        return std::atoi(env);

    char model[128] = {};
    if (FILE* f = std::fopen("/proc/device-tree/model", "r")) {
        std::fread(model, 1, sizeof(model) - 1, f);
        std::fclose(f);
    }
    return std::strstr(model, "Raspberry Pi 5") ? 4 : 0;
}


bool init(uint8_t pinAtn, uint8_t pinClk, uint8_t pinData, uint8_t pinReset)
{
    if (chip < 0) {
        chip = lgGpiochipOpen(detectChip());
    }
    claimed[pinAtn] = true;
    claimed[pinClk] = true;
    claimed[pinData] = true;
    claimed[pinReset] = true;

    // lgGpioClaimOutput(chip, LG_SET_OPEN_DRAIN, pinAtn, 0);              // set all pins to output level 0 for safety
    // lgGpioClaimInput(chip, LG_SET_PULL_NONE, pinAtn);   /* release again */
    // lgGpioClaimOutput(chip, LG_SET_OPEN_DRAIN, pinClk, 0);
    // lgGpioClaimInput(chip, LG_SET_PULL_NONE, pinClk);
    // lgGpioClaimOutput(chip, LG_SET_OPEN_DRAIN, pinData, 0);
    // lgGpioClaimInput(chip, LG_SET_PULL_NONE, pinData);
    // lgGpioClaimOutput(chip, LG_SET_OPEN_DRAIN, pinReset, 0);
    // lgGpioClaimInput(chip, LG_SET_PULL_NONE, pinReset);
    return chip >= 0;
}

void shutdown()
{
    if (chip < 0) return;
    for (int pin = 0; pin < 64; ++pin) {
        if (claimed[pin]) {
            lgGpioClaimInput(chip, LG_SET_PULL_NONE, pin);     // release before freeing
            lgGpioFree(chip, pin);
            claimed[pin] = false;
        }
    }
    lgGpiochipClose(chip);
    chip = -1;
}

/* --- change here the code if the hardware logic is differnt */
void setTrue(uint8_t pin)  {
#ifdef DEBUG
    std::cout << "DEBUG: Set pin " << static_cast<int>(pin) << " true" << std::endl;
#endif
    lgGpioClaimOutput(chip, LG_SET_OPEN_DRAIN, pin, 0);
}
void setFalse(uint8_t pin) {
#ifdef DEBUG
    std::cout << "DEBUG: Set pin " << static_cast<int>(pin) << " false" << std::endl;
#endif
    lgGpioClaimInput(chip, LG_SET_PULL_NONE, pin);
}
bool getState(uint8_t pin) { return lgGpioRead(chip, pin) == 0; } // getState should always be called on a previously setFalse, so it should already be claimed as input

uint32_t micros()
{
    timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return static_cast<uint32_t>(ts.tv_sec * 1000000ULL + ts.tv_nsec / 1000);
}

void delayMicros(uint32_t us)
{
    // busy-wait: usleep() can oversleep by 50+ µs on Linux
    uint32_t start = micros();
    while (micros() - start < us) {}
}

}

#endif // GPIO_BACKEND_RPI
