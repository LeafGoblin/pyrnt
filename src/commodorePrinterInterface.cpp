#include "commodorePrinterInterface.h"

//using namespace cbm;
using namespace printer_interfaces;

void CommodorePrinterInterface::setPrinter(uint8_t deviceID, uint8_t pinAtn, uint8_t pinClk, uint8_t pinData, uint8_t pinReset, SerialBus::SetTrueFn setTrueFn, SerialBus::SetFalseFn setFalseFn, SerialBus::GetStateFn getStateFn, SerialBus::MicrosFn microsFn, SerialBus::DelayMicroFn delayMicroFn)
{
    printer_ = SerialBus(deviceID, pinAtn, pinClk, pinData, pinReset, setTrueFn, setFalseFn, getStateFn, microsFn, delayMicroFn);
}

CommodorePrinterInterface::Status CommodorePrinterInterface::connect()
{
    printer_.connect(); // TODO: handle status messages
    return Status::Success;
}

CommodorePrinterInterface::Status CommodorePrinterInterface::disconnect()
{
    printer_.disconnect(); // TODO: handle status messages
    return Status::Success;
}

CommodorePrinterInterface::Status CommodorePrinterInterface::printText(string text)
{
    printer_.sendData(reinterpret_cast<const uint8_t *>(text.data()), text.size()); // TODO: handle status messages
    return Status::Success;
}

CommodorePrinterInterface::Status CommodorePrinterInterface::printBuffer()
{
    printer_.sendData(printBuffer_.data(), printBuffer_.size()); // TODO: handle status messages
    return Status::Success;
}

CommodorePrinterInterface::Status CommodorePrinterInterface::printBitMode(uint8_t data)
{
    uint8_t printData[2] = { PRN_BIT_MODE, data };
    printer_.sendData(printData, 2); // TODO: handle status messages
    //TODO: finish print
    return Status::Success;
}

CommodorePrinterInterface::Status CommodorePrinterInterface::printBitMode(uint8_t* data, uint32_t len)
{
    printer_.sendByte(PRN_BIT_MODE, false);
    printer_.sendData(data, len); // TODO: handle status messages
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
        printer_.sendByte(code, true);
        return Status::Success;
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
        printBuffer_.push_back(PRN_POS_ONES(column));
        printBuffer_.push_back(PRN_POS_TENS(column));
        return Status::Success;
    }
    else {
        uint8_t print_data[3] = {PRN_POS, PRN_POS_ONES(column), PRN_POS_TENS(column)};
        printer_.sendData(print_data, 3);
        return Status::Success;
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
        printBuffer_.push_back(column >> 8);
        printBuffer_.push_back(column & 0xFF);
        return Status::Success;
    }
    else {
        uint8_t print_data[4] = {PRN_PRN_COLUMN, PRN_POS, column >> 8, column & 0xFF};
        printer_.sendData(print_data, 4);
        return Status::Success;
    }
}

CommodorePrinterInterface::Status CommodorePrinterInterface::bitPatternRepeat(uint8_t reps, uint8_t data, bool writeToBuffer)
{
    if (!connected_ && !writeToBuffer) {
        return Status::PrinterNotConnected;
    }
    else if (writeToBuffer) {
        printBuffer_.push_back(PRN_BIT_MODE);
        printBuffer_.push_back(reps);
        printBuffer_.push_back(data);
        return Status::Success;
    }
    else {
        uint8_t print_data[3] = {PRN_BIT_MODE, reps, data};
        printer_.sendData(print_data, 3);
        return Status::Success;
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
        printer_.sendData(print_data, 3);
        return Status::Success;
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
        printer_.sendData(print_data, 3);
        return Status::Success;
    }
}