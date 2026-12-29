#include "status.h"

namespace smartcar {

std::string toString(BookingStatus status) {
    switch (status) {
        case BookingStatus::PENDING: return "PENDING";
        case BookingStatus::CONFIRMED: return "CONFIRMED";
        case BookingStatus::IN_SERVICE: return "IN_SERVICE";
        case BookingStatus::COMPLETED: return "COMPLETED";
        case BookingStatus::CANCELLED: return "CANCELLED";
    }
    return "UNKNOWN";
}

std::optional<BookingStatus> parseBookingStatus(std::string_view text) {
    if (text == "PENDING") return BookingStatus::PENDING;
    if (text == "CONFIRMED") return BookingStatus::CONFIRMED;
    if (text == "IN_SERVICE") return BookingStatus::IN_SERVICE;
    if (text == "COMPLETED") return BookingStatus::COMPLETED;
    if (text == "CANCELLED") return BookingStatus::CANCELLED;
    return std::nullopt;
}

bool isValidTransition(BookingStatus from, BookingStatus to) {
    switch (from) {
        case BookingStatus::PENDING:
            return to == BookingStatus::CONFIRMED || to == BookingStatus::CANCELLED;
        case BookingStatus::CONFIRMED:
            return to == BookingStatus::IN_SERVICE || to == BookingStatus::CANCELLED;
        case BookingStatus::IN_SERVICE:
            return to == BookingStatus::COMPLETED;
        case BookingStatus::COMPLETED:
        case BookingStatus::CANCELLED:
            return false;
    }
    return false;
}

bool isFinalStatus(BookingStatus status) {
    return status == BookingStatus::COMPLETED || status == BookingStatus::CANCELLED;
}

}  // namespace smartcar
