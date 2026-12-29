#pragma once

#include <filesystem>
#include <optional>
#include <string>
#include <vector>

#include "status.h"

namespace smartcar {

enum class DrivingHabit { NORMAL, CITY, HIGHWAY, OFF_ROAD, AGGRESSIVE };

std::string toString(DrivingHabit habit);
std::optional<DrivingHabit> parseDrivingHabit(const std::string& text);

struct User {
    int id = 0;
    std::string name;
    std::string email;
    std::string passwordHash;
};

struct CarProfile {
    int id = 0;
    int userId = 0;
    std::string plateNumber;
    std::string make;
    std::string model;
    int year = 0;
    int mileageKm = 0;
    DrivingHabit habit = DrivingHabit::NORMAL;
};

struct Booking {
    int id = 0;
    int userId = 0;
    int carId = 0;
    std::string servicePackage;
    std::string date;  // YYYY-MM-DD
    int mileageKm = 0;
    BookingStatus status = BookingStatus::PENDING;
};

struct Notification {
    int id = 0;
    int userId = 0;
    std::string message;
    bool read = false;
};

// Outcome of a write operation. 'id' is set when a record is created.
struct OpResult {
    bool ok = false;
    int id = 0;
    std::string error;

    static OpResult success(int newId = 0) { return {true, newId, ""}; }
    static OpResult failure(std::string message) { return {false, 0, std::move(message)}; }
};

// File-backed store (one tab-separated file per table). Single process only.
class Database {
public:
    Database() = default;
    ~Database();
    Database(const Database&) = delete;
    Database& operator=(const Database&) = delete;

    OpResult open(const std::filesystem::path& directory);
    void close();
    bool isOpen() const { return open_; }

    // Users. Email must be unique.
    OpResult createUser(const User& user);
    std::optional<User> findUserById(int id) const;
    std::optional<User> findUserByEmail(const std::string& email) const;
    OpResult updateUser(const User& user);
    OpResult deleteUser(int id);  // also removes cars, bookings, notifications

    // Cars. Plate number must be unique.
    OpResult createCar(const CarProfile& car);
    std::optional<CarProfile> findCarById(int id) const;
    std::vector<CarProfile> listCarsByUser(int userId) const;
    OpResult updateCar(const CarProfile& car);
    OpResult updateMileage(int carId, int mileageKm);  // cannot decrease
    OpResult deleteCar(int id);                        // also removes bookings

    // Bookings. New bookings always start as PENDING.
    OpResult createBooking(const Booking& booking);
    std::optional<Booking> findBookingById(int id) const;
    std::vector<Booking> listBookingsByCar(int carId) const;
    OpResult updateBookingStatus(int bookingId, BookingStatus next);

    // Notifications.
    OpResult addNotification(int userId, const std::string& message);
    std::vector<Notification> listNotifications(int userId) const;

private:
    bool load(std::string& error);
    bool save() const;

    template <typename Change>
    OpResult commit(Change change, int newId = 0);

    bool open_ = false;
    std::filesystem::path directory_;
    std::vector<User> users_;
    std::vector<CarProfile> cars_;
    std::vector<Booking> bookings_;
    std::vector<Notification> notifications_;
};

}  // namespace smartcar
