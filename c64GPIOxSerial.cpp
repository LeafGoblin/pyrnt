#include "c64GPIOxSerial.h"


C64SerialConnection::Error C64SerialConnection::sendData(uint8_t* data, uint32_t len)
{
    Error success = Error::None;
    for (uint32_t i = 0; i < len-1; i++)
    {
        success = sendByte(data[i], false);
        if (success != Error::Success) return success;
    }
    success = sendByte(data[len-1], true);
    if (success != Error::Success) return success;

    return Error::Success;
}

C64SerialConnection::Error C64SerialConnection::sendByte(uint8_t byte, bool eoi)
{
    Error success = Error::None;
    // -- ready to send --
    setFalse_(pinClk_);
    // -- wait for listener to acknowledge --
    if (eoi) { // handle EOI early to avoid timing issues with the listener
        success = waitForState(pinData_, false, LISTENER_HOLDOFF_TIME);
        if (success != Error::Success) return success;

        success = waitForState(pinData_, true, EOI_RESPONSE_TIME);
        if (success != Error::Success) return success;
        
        success = waitForState(pinData_, false, EOI_RESPONSE_HOLD_TIME);
        if (success != Error::Success) return success;
        setTrue_(pinClk_);
    }
    else {
        Error success = waitForState(pinData_, false, LISTENER_HOLDOFF_TIME);
        if (success != Error::Success)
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
    if (success != Error::Success) return Error::FrameError;

    return Error::Success;
}


C64SerialConnection::Error C64SerialConnection::waitForState(uint8_t pin, bool state, uint32_t timeout)
{
    uint32_t startTime = micros();
    while (getState_(pin) != state)
    {
        if (micros() - startTime > timeout)
        {
            abort();
            return Error::Timeout;
        }
    }
    return Error::Success;
}


C64SerialConnection::Error C64SerialConnection::connect()
{
    setTrue_(pinAtn_);
    setTrue_(pinClk_);
    setFalse_(pinData_); // DEBUG: might need a small delay here to ensure false state of data line
    Error success = waitForState(pinData_, true, ATN_RESPONSE_TIME);
    if (success != Error::Success) return Error::DeviceNotPresent;
    
    uint8_t cmd = CBM_LISTEN | (deviceID_ & CBM_DEVICENUM_MASK);
    sendByte(cmd, false);

    setFalse_(pinAtn_);
    return Error::Success;
}

C64SerialConnection::Error C64SerialConnection::disconnect()
{
    setTrue_(pinAtn_);
    setTrue_(pinClk_);
    setFalse_(pinData_); // DEBUG: might need a small delay here to ensure false state of data line
    Error success = waitForState(pinData_, true, ATN_RESPONSE_TIME);
    if (success != Error::Success) return Error::DeviceNotPresent;
    
    uint8_t cmd = CBM_UNLISTEN;
    sendByte(cmd, false);

    setFalse_(pinAtn_);
    return Error::Success;
}

void C64SerialConnection::abort()
{
    setFalse_(pinAtn_);
    setTrue_(pinClk_);
    setFalse_(pinData_);
    setFalse_(pinReset_);
}