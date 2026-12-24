#pragma once

#include <cstdint>
#include <string>
#include <vector>
#include <optional>

#include "cbmSerialBus.h"

/* --- Commodore Printer Codes --- */
#define PRN_BIT_MODE         8   /* bit-image graphics mode on                */
#define PRN_LF             10   /* line feed                                  */
#define PRN_FF             12   /* form feed                                   */
#define PRN_CR             13   /* carriage return (print line)                */
#define PRN_WIDE_ON        14   /* double width on                             */
#define PRN_WIDE_OFF       15   /* double width off                            */
#define PRN_POS            16   /* print position: followed by 2 digits,       */
                                /*   e.g. CHR$(16)"20" -> column 20            */
#define PRN_TEXT_MODE      17   /* text mode (text-mode character table) */
#define PRN_RVS_ON         18   /* reverse printing on (character white - background black)                       */
#define PRN_PAGE_LAYOUT_OFF 19  /* predefined page layout no longer active */
#define PRN_BIT_MODE_REP         26   /* repeat graphic byte: followed by count    */
                                /*   and data byte                           */
#define PRN_ESC            27   /* escape */
#define PRN_PRN_COLUMN   PRN_ESC /* use printer columns width for tabulation instead of character width */
#define PRN_STR_TER       29    /* signals the end of an alphabetic string, all characters are printed in the predefined formating data in secondary address (sa) = 1  */
#define PRN_QUOTE_MODE    34    /* between an uneven number of quotes(") and the line end or next quote, the following characters are printed in reverse mode */
#define PRN_GRAPHIC_MODE  145   /* graphic mode (graphic-mode character table)      */
#define PRN_RVS_OFF       146   /* reverse printing off                      */
#define PRN_PAGE_LAYOUT_ON 147  /* predefined page layout becomes active (x blank lines at start & end of page) */

/* --- Helper Macros --- */
#define PRN_POS_TENS(n)  ((uint8_t)('0' + ((n) / 10) % 10))
#define PRN_POS_ONES(n)  ((uint8_t)('0' + (n) % 10))

namespace printer_interfaces {

class CommodorePrinterInterface
{
public:

    enum class Status : uint8_t { // TODO: handle errors as exceptions
        Success = 0,
        ConnectFailed,
        DisconnectFailed,
        PrinterNotPresent,
        PrinterNotConnected,
        ColumnOutsidePrinterPosition,
        PrinterNotDefined,

        EmptyData,
        MissingSerialBusStatusCodeImplemenation,
        SerialBus_Timeout,
        SerialBus_FrameError,
        SerialBus_AtnNotAcknowledged,
    };

    enum class CharSet : uint8_t {
        ASCII = 0,
        french = 1,
        german = 2,
        UK_ASCII = 3,
        ASCII_CC = 4,
    };

private:
    std::optional<cbm::SerialBus> printer_; // TODO: implement handling of multiple printers
    bool connected_ = false;
    std::vector<uint8_t> printBuffer_ = {};

    CharSet activeCharSet_ = CharSet::ASCII;

public:
    CommodorePrinterInterface() = default;
    ~CommodorePrinterInterface() = default;

    void setPrinter(uint8_t deviceID, uint8_t pinAtn, uint8_t pinClk, uint8_t pinData, uint8_t pinReset); // BCM GPIO numbers
    void setCharSet( CharSet charSet) { activeCharSet_ = charSet; };

    Status connect();
    Status connect(uint8_t sa); // connect with a secondary address defined
    Status disconnect();

    bool isConnected() {return connected_; };

    Status printText(std::string text); // TODO: does the printer print without a CR in the end?
    Status printBuffer(); // return success, buffer empty,
    void clearBuffer() { printBuffer_.clear(); }

    Status printBitMode(uint8_t data);
    Status printBitMode(uint8_t* data, uint32_t len);

    /* Single Control Commands */
    Status lineFeed(bool writeToBuffer) { return sendControl(PRN_LF, writeToBuffer); };
    Status formfeed(bool writeToBuffer) { return sendControl(PRN_FF, writeToBuffer); };
    Status carriageReturn(bool writeToBuffer) { return sendControl(PRN_CR, writeToBuffer); };
    Status spacedTypeOn(bool writeToBuffer) { return sendControl(PRN_WIDE_ON, writeToBuffer); };
    Status spacedTypeOff(bool writeToBuffer) { return sendControl(PRN_WIDE_OFF, writeToBuffer); };
    Status tabulator(uint8_t column, bool writeToBuffer); // column equals one character (max. position 80)
    Status textMode(bool writeToBuffer) { return sendControl(PRN_TEXT_MODE, writeToBuffer); };
    Status graphicMode(bool writeToBuffer) { return sendControl(PRN_GRAPHIC_MODE, writeToBuffer); };
    Status reversePrintOn(bool writeToBuffer) { return sendControl(PRN_RVS_ON, writeToBuffer); };
    Status reversePrintOff(bool writeToBuffer) { return sendControl(PRN_RVS_OFF, writeToBuffer); };
    Status pageLayoutOn(bool writeToBuffer) { return sendControl(PRN_PAGE_LAYOUT_ON, writeToBuffer); }; // TODO: changeable via sa = 3
    Status pageLayoutOff(bool writeToBuffer) { return sendControl(PRN_PAGE_LAYOUT_OFF, writeToBuffer); };
    //Status stringTermination(bool writeToBuffer) {sendControl(ASCII_, writeToBuffer); }; // TODO: needs implementation
    //Status quoteMode(bool writeToBuffer) {sendControl(PRN_QUOTE_MODE, writeToBuffer); }; // reverse text should be handled via the corresponding commands
    Status printerColumnTabulator(uint16_t column, bool writeToBuffer); // column equals a printer column (max. position 480)
    Status bitPatterOn(bool writeToBuffer) { return sendControl(PRN_BIT_MODE, writeToBuffer); };
    Status bitPatternRepeat(uint8_t reps, uint8_t data, bool writeToBuffer); // NOTE: could be used for optimized bit data transfer
    Status activateNLQ(bool writeToBuffer); // NLQ: near letter quality
    Status deactivateNLQ(bool writeToBuffer);

#ifdef DEBUG
    Status runDebug(uint32_t duration, uint32_t halfPeriod); // duration in microsec, halfPeriod in ms
#endif

private:
    Status sendControl(uint8_t code, bool writeToBuffer);
    // TODO: check if quotes(") need sanitization
    Status fromBus(cbm::SerialBus::Status code);
    std::string sanitizeInput(std::string text); // sanitize contorl codes in input which could result in unexpected printing results
};

}