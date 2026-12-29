#include "admin.h"

namespace smartcar {

OpResult AdminService::listAppointments(const std::string& token,
                                        std::optional<BookingStatus> filter,
                                        std::vector<Appointment>& out) {
    out.clear();
    User admin;
    OpResult allowed = auth_.requireAdmin(token, admin);
    if (!allowed.ok) return allowed;
    for (const Booking& booking : bookings_.listAll(filter)) {
        auto user = db_.findUserById(booking.userId);
        auto car = db_.findCarById(booking.carId);
        out.push_back({booking, user ? user->name : "?", car ? car->plateNumber : "?"});
    }
    return OpResult::success();
}

OpResult AdminService::updateStatus(const std::string& token, int bookingId, BookingStatus next) {
    User admin;
    OpResult allowed = auth_.requireAdmin(token, admin);
    if (!allowed.ok) return allowed;
    return bookings_.changeStatus(bookingId, next);
}

}  // namespace smartcar
