#include "cbmSerialBus.h"

#ifdef DEBUG
#include <iostream>
#include <thread>
#include <chrono>
#endif

using namespace cbm;

SerialBus::SerialBus(uint8_t deviceID, uint8_t pinAtn, uint8_t pinClk, uint8_t pinData, uint8_t pinReset)
    : deviceID_(deviceID), pinAtn_(pinAtn), pinClk_(pinClk), pinData_(pinData), pinReset_(pinReset) {
    gpio::init(pinAtn, pinClk, pinData, pinReset);
}

SerialBus::~SerialBus() {
    gpio::shutdown();
}

SerialBus::Status SerialBus::sendData(const uint8_t* data, uint32_t len)
{
    if (len == 0) return Status::EmptyData;

    Status success = Status::None;
    for (uint32_t i = 0; i < len-1; i++)
    {
        success = sendByte(data[i], false);
        if (success != Status::Success) return success;
    }
    success = sendByte(data[len-1], true);
    if (success != Status::Success) return success;

    return Status::Success;
}

#define NO_EOI
SerialBus::Status SerialBus::sendByte(const uint8_t byte, bool eoi)
{
#ifdef NO_EOI
    eoi = false;
#endif
    Status success = Status::None;
    // -- ready to send --
    gpio::setFalse(pinClk_);
    // -- wait for listener to acknowledge --
    if (eoi) { // handle EOI early to avoid timing issues with the listener
    #ifdef DEBUG
        std::cout << "DEBUG: Start EOI" << std::endl;
    #endif
        success = waitForState(pinData_, false, LISTENER_HOLDOFF_TIME);
        if (success != Status::Success) return success;

        success = waitForState(pinData_, true, EOI_RESPONSE_TIME);
        if (success != Status::Success) return success;
        
        success = waitForState(pinData_, false, EOI_RESPONSE_HOLD_TIME);
        if (success != Status::Success) return success;
        gpio::setTrue(pinClk_);
    #ifdef DEBUG
        std::cout << "DEBUG: End EOI" << std::endl;
    #endif
    }
    else {
    #ifdef DEBUG
        std::cout << "DEBUG: Start not-EOI" << std::endl;
    #endif
        Status success = waitForState(pinData_, false, LISTENER_HOLDOFF_TIME);
        if (success != Status::Success)
        {
            abort();
            return success;
        }
        // TODO: make sure pulling clk to true happens in time of 200 mus
        gpio::setTrue(pinClk_);
    #ifdef DEBUG
        std::cout << "DEBUG: End not-EOI" << std::endl;
    #endif
    }
    
    // -- send bits --
    for (uint8_t i = 0; i < 8; ++i) {
        bool bit = (byte >> i) & 0x01;
        if (!bit) gpio::setTrue(pinData_); // logial 0 is represented by low(==true) voltage on the data line
        gpio::setFalse(pinClk_);
        gpio::delayMicros(DATA_VALID_TIME); // timing might need to be increased
        gpio::setTrue(pinClk_);
        gpio::setFalse(pinData_);
        gpio::delayMicros(BIT_SETUP_TALKER_TIME);
    }
    // TODO: make sure that this is needed
    success = waitForState(pinData_, true, FRAME_HANDSHAKE_TIME);
    if (success != Status::Success) return Status::FrameError;

    return Status::Success;
}


SerialBus::Status SerialBus::waitForState(uint8_t pin, bool state, uint32_t timeout)
{
#ifdef DEBUG
    std::cout << "DEBUG: Waiting for state " << state << " of pin " << static_cast<int>(pin) << std::endl;
#endif
    uint32_t startTime = gpio::micros();
    while (gpio::getState(pin) != state)
    {
        if (gpio::micros() - startTime > timeout)
        {
            abort();
            return Status::Timeout;
        }
    }
    return Status::Success;
}


SerialBus::Status SerialBus::connect()
{
    gpio::setTrue(pinAtn_);
    gpio::setTrue(pinClk_);
    gpio::setFalse(pinData_); // DEBUG: might need a small delay here to ensure false state of data line
    Status success = waitForState(pinData_, true, ATN_RESPONSE_TIME);
    if (success != Status::Success) return Status::DeviceNotPresent;

    gpio::setFalse(pinClk_);
    
    uint8_t cmd = CBM_LISTEN | (deviceID_ & CBM_DEVICENUM_MASK);
    success = sendByte(cmd, false);
    if (success != Status::Success) return success;

    gpio::setFalse(pinAtn_);
    return Status::Success;
}

SerialBus::Status SerialBus::connect(uint8_t sa)
{
    gpio::setTrue(pinAtn_);
    gpio::setTrue(pinClk_);
    gpio::setFalse(pinData_); // DEBUG: might need a small delay here to ensure false state of data line
    Status success = waitForState(pinData_, true, ATN_RESPONSE_TIME);
    if (success != Status::Success) return Status::DeviceNotPresent;
    
    uint8_t cmd = CBM_LISTEN | (deviceID_ & CBM_DEVICENUM_MASK);
    success = sendByte(cmd, false);
    if (success != Status::Success) return success;

    uint8_t sa_cmd = CBM_OPEN_CHANNEL | sa;
    success = sendByte(sa_cmd, false);
    if (success != Status::Success) return success;

    gpio::setFalse(pinAtn_);
    return Status::Success;
}

SerialBus::Status SerialBus::disconnect()
{
    gpio::setTrue(pinAtn_);
    gpio::setTrue(pinClk_);
    gpio::setFalse(pinData_); // DEBUG: might need a small delay here to ensure false state of data line
    Status success = waitForState(pinData_, true, ATN_RESPONSE_TIME);
    if (success != Status::Success) return Status::DeviceNotPresent;
    
    gpio::setFalse(pinClk_);

    uint8_t cmd = CBM_UNLISTEN;
    success = sendByte(cmd, false);
    if (success != Status::Success) return success;

    gpio::setFalse(pinClk_);
    gpio::setFalse(pinAtn_);
    return Status::Success;
}

void SerialBus::reset()
{
#ifdef DEBUG
    std::cout << "DEBUG: reset called" <<  std::endl;
#endif
    gpio::setTrue(pinReset_);
    gpio::delayMicros(RESET_TIME);
    gpio::setFalse(pinReset_);
}

void SerialBus::abort()
{
#ifdef DEBUG
    std::cout << "DEBUG: abort called" << std::endl;
#endif
    gpio::setFalse(pinAtn_);
    gpio::setFalse(pinClk_);
    gpio::setFalse(pinData_);
    reset();
}

#ifdef DEBUG
void SerialBus::runDebug(uint32_t duration, uint32_t halfPeriod)
{
    uint32_t start = gpio::micros();
    while(gpio::micros() - start < duration) {
        std::cout << "DEBUG: Set all signals FALSE (high)" << std::endl;;
        gpio::setFalse(pinAtn_);
        gpio::setFalse(pinClk_);
        gpio::setFalse(pinData_);
        gpio::setFalse(pinReset_);

        std::this_thread::sleep_for(std::chrono::milliseconds(halfPeriod));
        //gpio::delayMicros(DEBUG_HALF_PERIOD_TIME);

        std::cout << "DEBUG: Set all signals TRUE (low)" << std::endl;;
        gpio::setTrue(pinAtn_);
        gpio::setTrue(pinClk_);
        gpio::setTrue(pinData_);
        gpio::setTrue(pinReset_);

        std::this_thread::sleep_for(std::chrono::milliseconds(halfPeriod));
        //gpio::delayMicros(DEBUG_HALF_PERIOD_TIME);
    }
}
#endif