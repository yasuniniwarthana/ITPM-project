// Demo and self-check for Sprint 1.
// Usage: car_booking [work_directory]   (default: demo_output)
// Exit code 0 means every check passed.

#include <filesystem>
#include <fstream>
#include <iostream>
#include <string>

#include "ai.h"
#include "auth.h"
#include "car.h"
#include "db.h"
#include "ui.h"

namespace fs = std::filesystem;
using namespace smartcar;

namespace {

int failures = 0;

void check(bool condition, const std::string& label) {
    std::cout << (condition ? "[PASS] " : "[FAIL] ") << label << '\n';
    if (!condition) ++failures;
}

bool writeFile(const fs::path& path, const std::string& content) {
    std::ofstream out(path, std::ios::trunc);
    out << content;
    return static_cast<bool>(out);
}

void testHelpers() {
    check(sha256Hex("abc") ==
              "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad",
          "SHA-256 known vector");
    check(pbkdf2Sha256Hex("password", "salt", 1) ==
              "120fb6cffcf8b32c43e7225256c4f837a86548c92ccc35480805987cb70be17b",
          "PBKDF2 known vector");
    check(isValidEmail("driver@example.com"), "valid email accepted");
    check(!isValidEmail("driver@@example.com") && !isValidEmail("driver@example") &&
              !isValidEmail("@example.com"),
          "invalid emails rejected");
    check(isValidTransition(BookingStatus::PENDING, BookingStatus::CONFIRMED) &&
              !isValidTransition(BookingStatus::PENDING, BookingStatus::COMPLETED),
          "status transitions enforced");
}

void runSampleFlow(const fs::path& root) {
    const fs::path dataDir = root / "data";
    // Start clean. Only the files this program creates are removed.
    for (const char* name : {"users.tsv", "cars.tsv", "bookings.tsv", "notifications.tsv"}) {
        fs::remove(dataDir / name);
    }

    Database db;
    check(db.open(dataDir).ok, "database opened");

    AuthService auth(db);
    CarService cars(db);
    RecommendationEngine engine;

    const OpResult user = auth.registerUser("Demo Driver", "driver@example.com", "DemoPass123");
    check(user.ok, "user registered");
    check(!auth.registerUser("Copy", "DRIVER@example.com", "DemoPass123").ok,
          "duplicate email rejected");
    check(auth.login("driver@example.com", "DemoPass123").has_value(), "login succeeds");
    check(!auth.login("driver@example.com", "wrong-password").has_value(),
          "wrong password rejected");

    const OpResult car = cars.addCar(user.id, "abc 1234", "Toyota", "Aqua", 2018, 31000,
                                     DrivingHabit::CITY);
    check(car.ok, "car added");
    check(cars.listCars(user.id).size() == 1, "car listed for owner");
    check(cars.updateMileage(user.id, car.id, 32000).ok, "mileage updated");
    check(!cars.updateMileage(user.id, car.id, 100).ok, "mileage decrease rejected");
    check(!cars.updateMileage(user.id + 1, car.id, 33000).ok, "non-owner update rejected");

    auto profile = db.findCarById(car.id);
    if (!profile) {
        check(false, "car profile found");
        return;
    }

    Recommendation first = engine.recommend(*profile, db.listBookingsByCar(car.id));
    check(first.servicePackage.find("Standard Service") == 0, "overdue car gets standard service");

    Booking request;
    request.userId = user.id;
    request.carId = car.id;
    request.servicePackage = first.servicePackage;
    request.date = "2027-01-15";
    request.mileageKm = profile->mileageKm;
    const OpResult booking = db.createBooking(request);
    check(booking.ok, "booking created");
    check(db.addNotification(user.id, "Booking received.").ok, "notification stored");
    check(!db.updateBookingStatus(booking.id, BookingStatus::COMPLETED).ok,
          "skipping statuses rejected");
    check(db.updateBookingStatus(booking.id, BookingStatus::CONFIRMED).ok &&
              db.updateBookingStatus(booking.id, BookingStatus::IN_SERVICE).ok &&
              db.updateBookingStatus(booking.id, BookingStatus::COMPLETED).ok,
          "booking completed");

    // Reopen to prove the data was persisted.
    db.close();
    check(db.open(dataDir).ok, "database reopened");
    auto saved = db.findBookingById(booking.id);
    check(saved && saved->status == BookingStatus::COMPLETED, "booking persisted");

    profile = db.findCarById(car.id);
    if (!profile) {
        check(false, "car persisted");
        return;
    }
    const Recommendation next = engine.recommend(*profile, db.listBookingsByCar(car.id));
    check(next.servicePackage == "Routine Health Check", "history changes the recommendation");

    check(writeFile(root / "login.html", ui::renderAuthPage()), "login page written");
    check(writeFile(root / "car_profile.html",
                    ui::renderCarProfilePage(cars.listCars(user.id))),
          "car profile page written");
    check(writeFile(root / "recommendation.html",
                    ui::renderRecommendationPage(*profile, first)),
          "recommendation page written");

    std::error_code ec;
    fs::copy_file("style.css", root / "style.css", fs::copy_options::overwrite_existing, ec);
    if (ec) std::cout << "[WARN] style.css not found; run from the project folder.\n";

    std::cout << "\nRecommended: " << first.servicePackage << "\nReason: " << first.reason
              << '\n';
}

}  // namespace

int main(int argc, char* argv[]) {
    const fs::path root = argc > 1 ? fs::path(argv[1]) : fs::path("demo_output");
    try {
        fs::create_directories(root);
        testHelpers();
        runSampleFlow(root);
    } catch (const std::exception& error) {
        std::cerr << "Fatal error: " << error.what() << '\n';
        return 2;
    }
    std::cout << '\n' << (failures == 0 ? "All checks passed." : "Some checks failed.") << '\n';
    return failures == 0 ? 0 : 1;
}
