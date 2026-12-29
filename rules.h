#pragma once

#include "db.h"

namespace smartcar::rules {

// Demo values for the assignment, not manufacturer specifications.
constexpr int kMajorServiceEveryKm = 40000;
constexpr int kDueSoonWindowKm = 1000;

constexpr int serviceIntervalKm(DrivingHabit habit) {
    switch (habit) {
        case DrivingHabit::CITY: return 7500;
        case DrivingHabit::OFF_ROAD: return 5000;
        case DrivingHabit::AGGRESSIVE: return 7000;
        case DrivingHabit::NORMAL:
        case DrivingHabit::HIGHWAY: return 10000;
    }
    return 10000;
}

constexpr const char* habitAddOn(DrivingHabit habit) {
    switch (habit) {
        case DrivingHabit::CITY: return " + Brake Inspection";
        case DrivingHabit::HIGHWAY: return " + Tyre and Wheel Alignment Check";
        case DrivingHabit::OFF_ROAD: return " + Suspension and Underbody Check";
        case DrivingHabit::AGGRESSIVE: return " + Brake and Tyre Check";
        case DrivingHabit::NORMAL: return "";
    }
    return "";
}

}  // namespace smartcar::rules
