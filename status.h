#pragma once

#include <optional>
#include <string>
#include <string_view>

namespace smartcar {

enum class BookingStatus { PENDING, CONFIRMED, IN_SERVICE, COMPLETED, CANCELLED };

std::string toString(BookingStatus status);

// Returns std::nullopt for unknown text. Matching is case-sensitive.
std::optional<BookingStatus> parseBookingStatus(std::string_view text);

// PENDING -> CONFIRMED -> IN_SERVICE -> COMPLETED.
// PENDING and CONFIRMED may also move to CANCELLED.
bool isValidTransition(BookingStatus from, BookingStatus to);

bool isFinalStatus(BookingStatus status);

}  // namespace smartcar
