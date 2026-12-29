#pragma once

#include <string>
#include <vector>

#include "db.h"

namespace smartcar {

class CarService {
public:
    explicit CarService(Database& db) : db_(db) {}

    OpResult addCar(int userId, const std::string& plateNumber, const std::string& make,
                    const std::string& model, int year, int mileageKm, DrivingHabit habit);

    std::vector<CarProfile> listCars(int userId) const;

    // Only the owner may update. Mileage cannot decrease.
    OpResult updateMileage(int userId, int carId, int mileageKm);

private:
    Database& db_;
};

}  // namespace smartcar
