#pragma once

#include <cstdint>

#include "gpio_backend.h"

/* --- Timings (in μs) --- */
#define ATN_RESPONSE_TIME 1000 // min: -, max: 1000
#define LISTENER_HOLDOFF_TIME 1000000 // min: 0, max: infinite
// #define NON_EOI_RESPONSE_TO_RFD_TIME 40 // min: -, max: 200, typ: 40
#define BIT_SETUP_TALKER_TIME 100 // min: 20, max: -, typ: 70
#define DATA_VALID_TIME 150 // min: 20, max: -, typ: 20   * needs to be 60μs if C64 is listening (64's video chip may interrupt processor for 42μs)
#define FRAME_HANDSHAKE_TIME 1000 // min: 0, max: 1000, typ: 20
// #define FRAME_TO_RELEASE_OF_ATN_TIME 20 // min: 20, max: -
// #define BETWEEN_BYTES_TIME 100 // min: 100, max: -
#define EOI_RESPONSE_TIME 500 // min: 200, max: -, typ: 250
#define EOI_RESPONSE_HOLD_TIME 150 // min: 60, max: -
// #define TALKER_RESPONSE_LIMIT_TIME 30 // min: 0, max: 60, typ: 30
// #define BYTE_ACKNOWLEDGE_TIME 30 // min: 20, max: -, typ: 30
// #define TALK_ATTENTION_RELEASE_TIME 30 // min: 20, max: 100, typ: 30
// #define TALK_ATTENTION_ACKNOWLEDGE_TIME 0 // min: 0, max: -
// #define TALK_ATTENTION_ACK_HOLD_TIME 80 // min: 80, max: -
// #define EOI_ACKNOWLEDGE_TIME 60 // min: 60, max: -

#define RESET_TIME 10000 // μs - estimated

/* --- CBM Serial Bus Control Codes --- */
#define CBM_LISTEN          0x20            // + device number (0-30)
#define CBM_UNLISTEN        0x3F
// #define CBM_TALK            0x40            // + device number (0-30)
// #define CBM_UNTALK          0x5F
#define CBM_OPEN_CHANNEL    0x60            // + secondary addres
// #define CBM_DATA            CBM_OPEN_CHANNEL    // channel (0-15)
// #define CBM_CLOSE           0xE0            // + secondary address / +channel (0-15)
// #define CBM_OPEN            0xF0            // + secondary address / +channel (0-15)
/* --- CBM Masks --- */
#define CBM_DEVICENUM_MASK 0x1F


namespace cbm {

class SerialBus
{
public:

    enum class Status : uint8_t { // TODO: rename to something more suitable (how does cuda do it?)
    None = 0,
    Success,
    Timeout,
    DeviceNotPresent,
    FrameError,
    EmptyData,
    // DeviceNotPresent,
    // BusBusy,
    AtnNotAcknowledged,
    // FrameError,
    // EndOfFile,        // EOI received
    // InvalidPin,
    };

private:

    uint8_t deviceID_ = -1;

    uint8_t pinAtn_ = -1;
    uint8_t pinClk_ = -1;
    uint8_t pinData_ = -1;
    uint8_t pinReset_ = -1;

public:
	SerialBus(uint8_t deviceID, uint8_t pinAtn, uint8_t pinClk, uint8_t pinData, uint8_t pinReset);
    ~SerialBus();
	// Not copyable: the destructor shuts the GPIO down, so destroying a copy would
    // release the pins the original is still using.
    SerialBus(const SerialBus&) = delete;
    SerialBus& operator=(const SerialBus&) = delete;
    

    void setDeviceID(uint8_t deviceID) { deviceID_ = deviceID; };

    Status sendData(const uint8_t* data, uint32_t len);
    Status sendByte(const uint8_t byte, bool eoi);

    Status connect();
    Status connect(uint8_t sa); // connect with a secondary address defined
    Status disconnect();

#ifdef DEBUG
    void runDebug(uint32_t duration, uint32_t halfPeriod); // duration in microsec, halfPeriod in ms
#endif

private:
    void reset();
    void abort();

    Status waitForState(uint8_t pin, bool state, uint32_t timeout);
};

}