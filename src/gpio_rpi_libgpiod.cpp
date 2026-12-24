// Raspberry Pi GPIO backend, using libgpiod v2.
//
//   sudo apt install libgpiod-dev       (must be version 2.x)
//   link with -lgpiod
//
// All four bus lines are requested once as OPEN-DRAIN outputs:
//   write 0 -> line pulled LOW   (asserted)
//   write 1 -> line released     (pull-up takes it HIGH, the pin never drives it)
// Reading returns the level on the pin, so we also see the printer pulling
// the line low while we have released it.

#include "gpio_backend.h"

#ifdef GPIO_BACKEND_RPI_GPIOD

#include <gpiod.h>

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <memory>
#include <string>
#include <time.h>

#ifdef DEBUG
#include <iostream>
#endif

namespace gpio {

// libgpiod calls the two levels "active" and "inactive".
// We don't use its active-low option, so active = HIGH and inactive = LOW.
static const gpiod_line_value LEVEL_LOW  = GPIOD_LINE_VALUE_INACTIVE;
static const gpiod_line_value LEVEL_HIGH = GPIOD_LINE_VALUE_ACTIVE;

// Our reservation of the four pins. nullptr = not initialised.
static gpiod_line_request* request = nullptr;
static unsigned int pins[4] = {};

// Smart pointers, so the libgpiod objects are freed on every return path.
using ChipPtr       = std::unique_ptr<gpiod_chip,           void (*)(gpiod_chip*)>;
using ChipInfoPtr   = std::unique_ptr<gpiod_chip_info,      void (*)(gpiod_chip_info*)>;
using SettingsPtr   = std::unique_ptr<gpiod_line_settings,  void (*)(gpiod_line_settings*)>;
using LineConfigPtr = std::unique_ptr<gpiod_line_config,    void (*)(gpiod_line_config*)>;
using ReqConfigPtr  = std::unique_ptr<gpiod_request_config, void (*)(gpiod_request_config*)>;

static ChipPtr openChip(int number)
{
    std::string path = "/dev/gpiochip" + std::to_string(number);
    return ChipPtr(gpiod_chip_open(path.c_str()), gpiod_chip_close);
}

// Finds the chip with the header pins by its name, because its number differs
// between Pi models and kernel versions (0 or 4 on the Pi 5).
// Override with env var PRINTER_GPIO_CHIP.
static ChipPtr openHeaderChip()
{
    if (const char* env = std::getenv("PRINTER_GPIO_CHIP"))
        return openChip(std::atoi(env));

    for (int i = 0; i < 16; ++i) {
        ChipPtr chip = openChip(i);
        if (!chip) continue;

        ChipInfoPtr info(gpiod_chip_get_info(chip.get()), gpiod_chip_info_free);
        if (!info) continue;

        const char* label = gpiod_chip_info_get_label(info.get());
        if (std::strncmp(label, "pinctrl-bcm", 11) == 0 ||   // Pi 0 to 4
            std::strcmp(label, "pinctrl-rp1") == 0)          // Pi 5
            return chip;
    }
    return ChipPtr(nullptr, gpiod_chip_close);
}

bool init(uint8_t pinAtn, uint8_t pinClk, uint8_t pinData, uint8_t pinReset)
{
    shutdown();   // give back the old pins if init() is called again

    ChipPtr chip = openHeaderChip();
    if (!chip) {
        std::fprintf(stderr, "gpio: cannot open the GPIO chip (is the user in the group 'gpio'?)\n");
        return false;
    }

    SettingsPtr   settings(gpiod_line_settings_new(), gpiod_line_settings_free);
    LineConfigPtr lineConfig(gpiod_line_config_new(), gpiod_line_config_free);
    ReqConfigPtr  reqConfig(gpiod_request_config_new(), gpiod_request_config_free);
    if (!settings || !lineConfig || !reqConfig) return false;

    gpiod_line_settings_set_direction(settings.get(), GPIOD_LINE_DIRECTION_OUTPUT);
    gpiod_line_settings_set_drive(settings.get(), GPIOD_LINE_DRIVE_OPEN_DRAIN);
    gpiod_line_settings_set_bias(settings.get(), GPIOD_LINE_BIAS_DISABLED);   // pull-ups are on the level shifter
    gpiod_line_settings_set_output_value(settings.get(), LEVEL_HIGH);         // start released

    pins[0] = pinAtn;
    pins[1] = pinClk;
    pins[2] = pinData;
    pins[3] = pinReset;
    if (gpiod_line_config_add_line_settings(lineConfig.get(), pins, 4, settings.get()) < 0) {
        std::perror("gpio: invalid pin configuration");
        return false;
    }
    gpiod_request_config_set_consumer(reqConfig.get(), "cbm-printer");        // name shown by gpioinfo

    request = gpiod_chip_request_lines(chip.get(), reqConfig.get(), lineConfig.get());
    if (!request) {
        std::perror("gpio: cannot reserve the pins");
        return false;
    }
    return true;   // the chip may be closed now, the request stays valid
}

void shutdown()
{
    if (!request) return;
    for (unsigned int pin : pins)
        gpiod_line_request_set_value(request, pin, LEVEL_HIGH);   // release before giving the pins back
    gpiod_line_request_release(request);
    request = nullptr;
}

/* --- change here the code if the hardware logic is different --- */
void setTrue(uint8_t pin)
{
#ifdef DEBUG
    std::cout << "DEBUG: Set pin " << static_cast<int>(pin) << " true" << std::endl;
#endif
    if (request) gpiod_line_request_set_value(request, pin, LEVEL_LOW);
}

void setFalse(uint8_t pin)
{
#ifdef DEBUG
    std::cout << "DEBUG: Set pin " << static_cast<int>(pin) << " false" << std::endl;
#endif
    if (request) gpiod_line_request_set_value(request, pin, LEVEL_HIGH);
}

// Also returns false if init() failed or the pin cannot be read.
bool getState(uint8_t pin)
{
    return request && gpiod_line_request_get_value(request, pin) == LEVEL_LOW;
}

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