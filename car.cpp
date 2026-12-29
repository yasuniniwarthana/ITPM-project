#include "car.h"

#include <cctype>

namespace smartcar {
namespace {

constexpr int kMinYear = 1950;
constexpr int kMaxYear = 2100;
constexpr int kMaxMileageKm = 2000000;

bool isBlank(const std::string& text) {
    return text.find_first_not_of(" \t\r\n") == std::string::npos;
}

// Upper-cases and removes spaces so "abc 1234" and "ABC1234" are the same plate.
std::string normalizePlate(const std::string& plate) {
    std::string out;
    for (char c : plate) {
        const auto u = static_cast<unsigned char>(c);
        if (!std::isspace(u)) out += static_cast<char>(std::toupper(u));
    }
    return out;
}

}  // namespace

OpResult CarService::addCar(int userId, const std::string& plateNumber, const std::string& make,
                            const std::string& model, int year, int mileageKm,
                            DrivingHabit habit) {
    const std::string plate = normalizePlate(plateNumber);
    if (plate.empty() || isBlank(make) || isBlank(model)) {
        return OpResult::failure("Plate number, make and model are required.");
    }
    if (year < kMinYear || year > kMaxYear) return OpResult::failure("Invalid manufacture year.");
    if (mileageKm < 0 || mileageKm > kMaxMileageKm) return OpResult::failure("Invalid mileage.");

    CarProfile car;
    car.userId = userId;
    car.plateNumber = plate;
    car.make = make;
    car.model = model;
    car.year = year;
    car.mileageKm = mileageKm;
    car.habit = habit;
    return db_.createCar(car);
}

std::vector<CarProfile> CarService::listCars(int userId) const {
    return db_.listCarsByUser(userId);
}

OpResult CarService::updateMileage(int userId, int carId, int mileageKm) {
    auto car = db_.findCarById(carId);
    if (!car || car->userId != userId) return OpResult::failure("Car not found for this user.");
    if (mileageKm < 0 || mileageKm > kMaxMileageKm) return OpResult::failure("Invalid mileage.");
    return db_.updateMileage(carId, mileageKm);
}

}  // namespace smartcar
