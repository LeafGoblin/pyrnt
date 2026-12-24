// Python bindings for CommodorePrinterInterface (pybind11).
//
// Builds the Python module "pyrnt":
//
//     import pyrnt as pi
//     p = pi.Printer(device_id=4, pin_atn=17, pin_clk=27, pin_data=22, pin_reset=23)
//     p.connect()
//     p.print_text(b"HELLO\r")
//
// Every method that returns a non-Success Status raises pi.PrinterError.

#include "gpio_backend.h"
#if defined(GPIO_BACKEND_RPI_LGPIO) || defined(GPIO_BACKEND_RPI_GPIOD)

#include <pybind11/pybind11.h>
#include <pybind11/stl.h>

#include <stdexcept>
#include <string>

#include "commodorePrinterInterface.h"

namespace py = pybind11;
using printer_interfaces::CommodorePrinterInterface;
using Status  = CommodorePrinterInterface::Status;
using CharSet = CommodorePrinterInterface::CharSet;

namespace {

/* ---------- error handling: Status -> C++ exception -> Python exception ---------- */

const char* statusName(Status s)
{
    switch (s) {
        case Status::Success:                      return "Success";
        case Status::ConnectFailed:                 return "ConnectionFailed";
        case Status::DisconnectFailed:              return "DisconnectFailed";
        case Status::PrinterNotPresent:            return "PrinterNotPresent";
        case Status::PrinterNotConnected:          return "PrinterNotConnected";
        case Status::ColumnOutsidePrinterPosition: return "ColumnOutsidePrinterPosition";
        case Status::PrinterNotDefined:            return "PrinterNotDefined";
        case Status::EmptyData:                    return "EmptyData";
        case Status::MissingSerialBusStatusCodeImplemenation:   return "MissingSerialBusStatusCodeImplemenation";
        case Status::SerialBus_Timeout:            return "SerialBus_Timeout";
        case Status::SerialBus_FrameError:         return "SerialBus_FrameError";
        case Status::SerialBus_AtnNotAcknowledged:  return "SerialBus_AtnNotAcknowledged";
    }
    return "Unknown";
}

class PrinterError : public std::runtime_error {
public:
    explicit PrinterError(Status s) : std::runtime_error(statusName(s)) {}
};

void check(Status s)
{
    if (s != Status::Success)
        throw PrinterError(s);
}

/* ---------- the Python-facing class ---------- */

// Wraps CommodorePrinterInterface
class Printer {
public:
    Printer(uint8_t deviceId, uint8_t pinAtn, uint8_t pinClk, uint8_t pinData, uint8_t pinReset)
    {
        p_.setPrinter(deviceId, pinAtn, pinClk, pinData, pinReset);
    }

    CommodorePrinterInterface& commodoreInterface() { return p_; }

private:
    CommodorePrinterInterface p_;
};

} // namespace


PYBIND11_MODULE(pyrnt, m)
{
    m.doc() = "Commodore serial-bus printer interface";

    // Which GPIO library this module was built with
#ifdef GPIO_BACKEND_RPI_GPIOD
    m.attr("backend") = "gpiod";
#else
    m.attr("backend") = "lgpio";
#endif

    py::register_exception<PrinterError>(m, "PrinterError");

    py::enum_<Status>(m, "Status")
        .value("Success",                      Status::Success)
        .value("ConnectFailed",                Status::ConnectFailed)
        .value("DisconnectFailed",             Status::DisconnectFailed)
        .value("PrinterNotPresent",            Status::PrinterNotPresent)
        .value("PrinterNotConnected",          Status::PrinterNotConnected)
        .value("ColumnOutsidePrinterPosition", Status::ColumnOutsidePrinterPosition)
        .value("PrinterNotDefined",            Status::PrinterNotDefined)
        .value("EmptyData",                    Status::EmptyData)
        .value("MissingSerialBusStatusCodeImplemenation", Status::MissingSerialBusStatusCodeImplemenation)
        .value("SerialBus_Timeout",            Status::SerialBus_Timeout)
        .value("SerialBus_FrameError",         Status::SerialBus_FrameError)
        .value("SerialBus_AtnNotAcknowledged", Status::SerialBus_AtnNotAcknowledged);

    py::enum_<CharSet>(m, "CharSet")
        .value("ASCII",    CharSet::ASCII)
        .value("french",   CharSet::french)
        .value("german",   CharSet::german)
        .value("UK_ASCII", CharSet::UK_ASCII)
        .value("ASCII_CC", CharSet::ASCII_CC);

    // Helper for the many "one control code" methods:
    // creates a Python method  name(buffer=False)  that calls fn and checks the status.
    using ControlFn = Status (CommodorePrinterInterface::*)(bool);
    auto control = [](ControlFn fn) {
        return [fn](Printer& self, bool buffer) { check((self.commodoreInterface().*fn)(buffer)); };
    };

    py::class_<Printer>(m, "Printer")
        .def(py::init<uint8_t, uint8_t, uint8_t, uint8_t, uint8_t>(),
             py::arg("device_id"), py::arg("pin_atn"), py::arg("pin_clk"),
             py::arg("pin_data"), py::arg("pin_reset"))

        /* connection */
        .def("connect",    [](Printer& s) { check(s.commodoreInterface().connect()); })
        .def("connect",    [](Printer& s, uint8_t sa) { check(s.commodoreInterface().connect(sa)); }, py::arg("sa"))
        .def("disconnect", [](Printer& s) { check(s.commodoreInterface().disconnect()); })
        .def_property_readonly("connected", [](Printer& s) { return s.commodoreInterface().isConnected(); })

        /* printing.  Accepts bytes or str; pass bytes for codes above 127. */
        .def("print_text", [](Printer& s, const std::string& text) { check(s.commodoreInterface().printText(text)); },
             py::arg("text"))
        .def("print_buffer", [](Printer& s) { check(s.commodoreInterface().printBuffer()); })
        .def("clear_buffer", [](Printer& s) { s.commodoreInterface().clearBuffer(); })

        .def("print_bit_mode", [](Printer& s, std::string data) {
                 check(s.commodoreInterface().printBitMode(reinterpret_cast<uint8_t*>(data.data()),
                                             static_cast<uint32_t>(data.size())));
             }, py::arg("data"))

        /* single control codes */
        .def("line_feed",         control(&CommodorePrinterInterface::lineFeed),        py::arg("buffer") = false)
        .def("form_feed",         control(&CommodorePrinterInterface::formfeed),        py::arg("buffer") = false)
        .def("carriage_return",   control(&CommodorePrinterInterface::carriageReturn),  py::arg("buffer") = false)
        .def("spaced_type_on",    control(&CommodorePrinterInterface::spacedTypeOn),    py::arg("buffer") = false)
        .def("spaced_type_off",   control(&CommodorePrinterInterface::spacedTypeOff),   py::arg("buffer") = false)
        .def("text_mode",         control(&CommodorePrinterInterface::textMode),        py::arg("buffer") = false)
        .def("graphic_mode",      control(&CommodorePrinterInterface::graphicMode),     py::arg("buffer") = false)
        .def("reverse_on",        control(&CommodorePrinterInterface::reversePrintOn),  py::arg("buffer") = false)
        .def("reverse_off",       control(&CommodorePrinterInterface::reversePrintOff), py::arg("buffer") = false)
        .def("page_layout_on",    control(&CommodorePrinterInterface::pageLayoutOn),    py::arg("buffer") = false)
        .def("page_layout_off",   control(&CommodorePrinterInterface::pageLayoutOff),   py::arg("buffer") = false)
        .def("bit_pattern_on",    control(&CommodorePrinterInterface::bitPatterOn),     py::arg("buffer") = false)
        .def("nlq_on",            control(&CommodorePrinterInterface::activateNLQ),     py::arg("buffer") = false)
        .def("nlq_off",           control(&CommodorePrinterInterface::deactivateNLQ),   py::arg("buffer") = false)

        /* control codes with arguments */
        .def("tab", [](Printer& s, uint8_t column, bool buffer) {
                 check(s.commodoreInterface().tabulator(column, buffer));
             }, py::arg("column"), py::arg("buffer") = false)
        .def("tab_dots", [](Printer& s, uint16_t column, bool buffer) {
                 check(s.commodoreInterface().printerColumnTabulator(column, buffer));
             }, py::arg("column"), py::arg("buffer") = false)
        .def("bit_pattern_repeat", [](Printer& s, uint8_t reps, uint8_t data, bool buffer) {
                 check(s.commodoreInterface().bitPatternRepeat(reps, data, buffer));
             }, py::arg("reps"), py::arg("data"), py::arg("buffer") = false)

#ifdef DEBUG
        .def("run_debug", [](Printer& s, uint32_t duration, uint32_t halfPeriod) {
                 s.commodoreInterface().runDebug(duration, halfPeriod);
             }, py::arg("duration"), py::arg("halfPeriod"))
#endif
        ;
}

#endif // GPIO_BACKEND_RPI_GPIOD || GPIO_BACKEND_RPI_LGPIO
