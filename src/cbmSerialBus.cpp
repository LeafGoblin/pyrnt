#include "cbmSerialBus.h"

using namespace cbm;

SerialBus::Status SerialBus::sendData(const uint8_t* data, uint32_t len)
{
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

SerialBus::Status SerialBus::sendByte(const uint8_t byte, bool eoi)
{
    Status success = Status::None;
    // -- ready to send --
    setFalse_(pinClk_);
    // -- wait for listener to acknowledge --
    if (eoi) { // handle EOI early to avoid timing issues with the listener
        success = waitForState(pinData_, false, LISTENER_HOLDOFF_TIME);
        if (success != Status::Success) return success;

        success = waitForState(pinData_, true, EOI_RESPONSE_TIME);
        if (success != Status::Success) return success;
        
        success = waitForState(pinData_, false, EOI_RESPONSE_HOLD_TIME);
        if (success != Status::Success) return success;
        setTrue_(pinClk_);
    }
    else {
        Status success = waitForState(pinData_, false, LISTENER_HOLDOFF_TIME);
        if (success != Status::Success)
        {
            abort();
            return success;
        }
        // TODO: make sure pulling clk to true happens in time of 200 mus
        setTrue_(pinClk_);
    }
    
    // -- send bits --
    for (uint8_t i = 0; i < 8; ++i) {
        bool bit = (byte >> i) & 0x01;
        if (!bit) setTrue_(pinData_); // logial 0 is represented by low(==true) voltage on the data line
        setFalse_(pinClk_);
        delayMicro_(DATA_VALID_TIME); // timing might need to be increased
        setTrue_(pinClk_);
        setFalse_(pinData_);
    }
    success = waitForState(pinData_, true, FRAME_HANDSHAKE_TIME);
    if (success != Status::Success) return Status::FrameError;

    return Status::Success;
}


SerialBus::Status SerialBus::waitForState(uint8_t pin, bool state, uint32_t timeout)
{
    uint32_t startTime = micros_();
    while (getState_(pin) != state)
    {
        if (micros_() - startTime > timeout)
        {
            abort();
            return Status::Timeout;
        }
    }
    return Status::Success;
}


SerialBus::Status SerialBus::connect()
{
    setTrue_(pinAtn_);
    setTrue_(pinClk_);
    setFalse_(pinData_); // DEBUG: might need a small delay here to ensure false state of data line
    Status success = waitForState(pinData_, true, ATN_RESPONSE_TIME);
    if (success != Status::Success) return Status::DeviceNotPresent;
    
    uint8_t cmd = CBM_LISTEN | (deviceID_ & CBM_DEVICENUM_MASK);
    sendByte(cmd, false);

    setFalse_(pinAtn_);
    return Status::Success;
}

SerialBus::Status SerialBus::disconnect()
{
    setTrue_(pinAtn_);
    setTrue_(pinClk_);
    setFalse_(pinData_); // DEBUG: might need a small delay here to ensure false state of data line
    Status success = waitForState(pinData_, true, ATN_RESPONSE_TIME);
    if (success != Status::Success) return Status::DeviceNotPresent;
    
    uint8_t cmd = CBM_UNLISTEN;
    sendByte(cmd, false);

    setFalse_(pinAtn_);
    return Status::Success;
}

void SerialBus::abort()
{
    setFalse_(pinAtn_);
    setTrue_(pinClk_);
    setFalse_(pinData_);
    setFalse_(pinReset_);
}