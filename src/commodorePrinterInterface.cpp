#include "commodorePrinterInterface.h"

using namespace printer_interfaces;
using namespace cbm;
using namespace std;

void CommodorePrinterInterface::setPrinter(uint8_t deviceID, uint8_t pinAtn, uint8_t pinClk, uint8_t pinData, uint8_t pinReset)
{
    printer_.emplace(deviceID, pinAtn, pinClk, pinData, pinReset);
}

CommodorePrinterInterface::Status CommodorePrinterInterface::fromBus(SerialBus::Status code)
{
    switch (code) {
        case SerialBus::Status::Success:          return Status::Success;
        case SerialBus::Status::Timeout:          return Status::SerialBus_Timeout;
        case SerialBus::Status::DeviceNotPresent: return Status::PrinterNotPresent;
        case SerialBus::Status::FrameError:       return Status::SerialBus_FrameError;
        case SerialBus::Status::EmptyData:         return Status::EmptyData;
        case SerialBus::Status::AtnNotAcknowledged: return Status::SerialBus_AtnNotAcknowledged;
        case SerialBus::Status::None:             break;
    }
    return Status::MissingSerialBusStatusCodeImplemenation; // "None" should never come back from the bus
}

CommodorePrinterInterface::Status CommodorePrinterInterface::connect()
{
    if (!printer_) return Status::PrinterNotDefined;
    Status success = fromBus(printer_->connect());
    if (success == Status::Success) {
        connected_ = true;
        return Status::Success;
    }
    return success;
}

CommodorePrinterInterface::Status CommodorePrinterInterface::connect(uint8_t sa)
{
    if (!printer_) return Status::PrinterNotDefined;
    Status success = fromBus(printer_->connect(sa));
    if (success == Status::Success) {
        connected_ = true;
        return Status::Success;
    }
    return success;
}

CommodorePrinterInterface::Status CommodorePrinterInterface::disconnect()
{
    if (!printer_) return Status::PrinterNotDefined;
    Status success = fromBus(printer_->disconnect());
    if (success == Status::Success) {
        connected_ = false;
        return Status::Success;
    }
    return success;
}

CommodorePrinterInterface::Status CommodorePrinterInterface::printText(string text)
{
    if (!connected_) return Status::PrinterNotConnected;
    Status success = fromBus(printer_->sendData(reinterpret_cast<const uint8_t *>(text.data()), text.size()));
    return success;
}

CommodorePrinterInterface::Status CommodorePrinterInterface::printBuffer()
{
    if (!connected_) return Status::PrinterNotConnected;
    Status success = fromBus(printer_->sendData(printBuffer_.data(), printBuffer_.size()));
    return success;
}

CommodorePrinterInterface::Status CommodorePrinterInterface::printBitMode(uint8_t data)
{
    if (!connected_) return Status::PrinterNotConnected;
    uint8_t printData[2] = { PRN_BIT_MODE, data };
    Status success = fromBus(printer_->sendData(printData, 2));
    //TODO: finish print (what does the printer need as signal to empty its buffer and print?)
    return success;
}

CommodorePrinterInterface::Status CommodorePrinterInterface::printBitMode(uint8_t* data, uint32_t len)
{
    if (!connected_) return Status::PrinterNotConnected;
    Status success = fromBus(printer_->sendByte(PRN_BIT_MODE, false));
    if (success != Status::Success) {
        return success;
    }
    success = fromBus(printer_->sendData(data, len));
    if (success != Status::Success) {
        return success;
    }
    //TODO: finish print
    return Status::Success;
}

CommodorePrinterInterface::Status CommodorePrinterInterface::sendControl(uint8_t code, bool writeToBuffer)
{
    if (!connected_ && !writeToBuffer) {
        return Status::PrinterNotConnected;
    }
    else if (writeToBuffer) {
        printBuffer_.push_back(code);
        return Status::Success;
    }
    else {
        Status success = fromBus(printer_->sendByte(code, true));
        return success;
    }
}

/* --- Single Control Codes */
CommodorePrinterInterface::Status CommodorePrinterInterface::tabulator(uint8_t column, bool writeToBuffer)
{
    if (!connected_ && !writeToBuffer) {
        return Status::PrinterNotConnected;
    }
    else if (column > 80) {
        return Status::ColumnOutsidePrinterPosition;
    }
    else if (writeToBuffer) {
        printBuffer_.push_back(PRN_POS);
        printBuffer_.push_back(PRN_POS_TENS(column));
        printBuffer_.push_back(PRN_POS_ONES(column));
        return Status::Success;
    }
    else {
        uint8_t print_data[3] = {PRN_POS, PRN_POS_TENS(column), PRN_POS_ONES(column)};
        Status success = fromBus(printer_->sendData(print_data, 3));
        return success;
    }
}

CommodorePrinterInterface::Status CommodorePrinterInterface::printerColumnTabulator(uint16_t column, bool writeToBuffer)
{
    if (!connected_ && !writeToBuffer) {
        return Status::PrinterNotConnected;
    }
    else if (column > 480) {
        return Status::ColumnOutsidePrinterPosition;
    }
    else if (writeToBuffer) {
        printBuffer_.push_back(PRN_PRN_COLUMN);
        printBuffer_.push_back(PRN_POS);
        printBuffer_.push_back(static_cast<uint8_t>(column >> 8));
        printBuffer_.push_back(static_cast<uint8_t>(column & 0xFF));
        return Status::Success;
    }
    else {
        uint8_t print_data[4] = {PRN_PRN_COLUMN, PRN_POS, column >> 8, column & 0xFF};
        Status success = fromBus(printer_->sendData(print_data, 4));
        return success;
    }
}

CommodorePrinterInterface::Status CommodorePrinterInterface::bitPatternRepeat(uint8_t reps, uint8_t data, bool writeToBuffer)
{
    if (!connected_ && !writeToBuffer) {
        return Status::PrinterNotConnected;
    }
    else if (writeToBuffer) {
        printBuffer_.push_back(PRN_BIT_MODE_REP);
        printBuffer_.push_back(reps);
        printBuffer_.push_back(data);
        return Status::Success;
    }
    else {
        uint8_t print_data[3] = {PRN_BIT_MODE_REP, reps, data};
        Status success = fromBus(printer_->sendData(print_data, 3));
        return success;
    }
}

CommodorePrinterInterface::Status CommodorePrinterInterface::activateNLQ(bool writeToBuffer)
{
    if (!connected_ && !writeToBuffer) {
        return Status::PrinterNotConnected;
    }
    else if (writeToBuffer) {
        printBuffer_.push_back(PRN_ESC);
        printBuffer_.push_back('x');
        printBuffer_.push_back(0x01);
        return Status::Success;
    }
    else {
        uint8_t print_data[3] = {PRN_ESC, 'x', 0x01};
        Status success = fromBus(printer_->sendData(print_data, 3));
        return success;
    }
}


CommodorePrinterInterface::Status CommodorePrinterInterface::deactivateNLQ(bool writeToBuffer)
{
    if (!connected_ && !writeToBuffer) {
        return Status::PrinterNotConnected;
    }
    else if (writeToBuffer) {
        printBuffer_.push_back(PRN_ESC);
        printBuffer_.push_back('x');
        printBuffer_.push_back(0x00);
        return Status::Success;
    }
    else {
        uint8_t print_data[3] = {PRN_ESC, 'x', 0x00};
        Status success = fromBus(printer_->sendData(print_data, 3));
        return success;
    }
}

#ifdef DEBUG
CommodorePrinterInterface::Status CommodorePrinterInterface::runDebug(uint32_t duration, uint32_t halfPeriod)
{
    if (!printer_) {
        return Status::PrinterNotConnected;
    }
    else {
        printer_->runDebug(duration, halfPeriod);
        return Status::Success;
    }
}
#endif