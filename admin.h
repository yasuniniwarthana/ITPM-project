#pragma once

#include <optional>
#include <string>
#include <vector>

#include "auth.h"
#include "booking.h"

namespace smartcar {

struct Appointment {
    Booking booking;
    std::string customerName;
    std::string plateNumber;
};

// Every method checks that the session belongs to an administrator.
class AdminService {
public:
    AdminService(Database& db, AuthService& auth, BookingService& bookings)
        : db_(db), auth_(auth), bookings_(bookings) {}

    // 'out' is replaced on success and left empty on failure.
    OpResult listAppointments(const std::string& token, std::optional<BookingStatus> filter,
                              std::vector<Appointment>& out);

    OpResult updateStatus(const std::string& token, int bookingId, BookingStatus next);

private:
    Database& db_;
    AuthService& auth_;
    BookingService& bookings_;
};

}  // namespace smartcar
