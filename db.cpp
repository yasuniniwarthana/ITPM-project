#include "db.h"

#include <algorithm>
#include <charconv>
#include <fstream>
#include <system_error>

namespace smartcar {
namespace {

using Row = std::vector<std::string>;
namespace fs = std::filesystem;

std::string escapeField(const std::string& value) {
    std::string out;
    for (char c : value) {
        if (c == '\\') out += "\\\\";
        else if (c == '\t') out += "\\t";
        else if (c == '\n') out += "\\n";
        else if (c == '\r') out += "\\r";
        else out += c;
    }
    return out;
}

Row splitLine(const std::string& line) {
    Row row(1);
    for (std::size_t i = 0; i < line.size(); ++i) {
        char c = line[i];
        if (c == '\t') {
            row.emplace_back();
        } else if (c == '\\' && i + 1 < line.size()) {
            char next = line[++i];
            row.back() += next == 't' ? '\t' : next == 'n' ? '\n' : next == 'r' ? '\r' : next;
        } else {
            row.back() += c;
        }
    }
    return row;
}

bool toInt(const std::string& text, int& out) {
    const char* end = text.data() + text.size();
    auto result = std::from_chars(text.data(), end, out);
    return result.ec == std::errc() && result.ptr == end;
}

// A missing file is an empty table. Returns false if the file is unreadable or corrupt.
template <typename Parse>
bool readTable(const fs::path& path, std::size_t columns, Parse parse) {
    std::error_code ec;
    if (!fs::exists(path, ec)) return !ec;
    std::ifstream in(path);
    if (!in) return false;
    std::string line;
    while (std::getline(in, line)) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        Row row = splitLine(line);
        if (row.size() != columns || !parse(row)) return false;
    }
    return !in.bad();
}

// Writes to a temporary file first so a failed write keeps the old table.
bool writeTable(const fs::path& path, const std::vector<Row>& rows) {
    fs::path temp = path;
    temp += ".tmp";
    {
        std::ofstream out(temp, std::ios::trunc);
        for (const Row& row : rows) {
            for (std::size_t i = 0; i < row.size(); ++i) {
                if (i > 0) out << '\t';
                out << escapeField(row[i]);
            }
            out << '\n';
        }
        out.flush();
        if (!out) return false;
    }
    std::error_code ec;
    fs::rename(temp, path, ec);
    if (ec) {  // some toolchains cannot rename over an existing file
        fs::remove(path, ec);
        fs::rename(temp, path, ec);
    }
    return !ec;
}

template <typename T>
int nextId(const std::vector<T>& items) {
    int highest = 0;
    for (const T& item : items) highest = std::max(highest, item.id);
    return highest + 1;
}

template <typename T>
auto findById(T& items, int id) {
    return std::find_if(items.begin(), items.end(), [id](const auto& x) { return x.id == id; });
}

template <typename T, typename Predicate>
void eraseIf(std::vector<T>& items, Predicate predicate) {
    items.erase(std::remove_if(items.begin(), items.end(), predicate), items.end());
}

}  // namespace

std::string toString(DrivingHabit habit) {
    switch (habit) {
        case DrivingHabit::NORMAL: return "NORMAL";
        case DrivingHabit::CITY: return "CITY";
        case DrivingHabit::HIGHWAY: return "HIGHWAY";
        case DrivingHabit::OFF_ROAD: return "OFF_ROAD";
        case DrivingHabit::AGGRESSIVE: return "AGGRESSIVE";
    }
    return "NORMAL";
}

std::optional<DrivingHabit> parseDrivingHabit(const std::string& text) {
    for (auto habit : {DrivingHabit::NORMAL, DrivingHabit::CITY, DrivingHabit::HIGHWAY,
                       DrivingHabit::OFF_ROAD, DrivingHabit::AGGRESSIVE}) {
        if (toString(habit) == text) return habit;
    }
    return std::nullopt;
}

Database::~Database() { close(); }

OpResult Database::open(const fs::path& directory) {
    if (open_) return OpResult::failure("Database is already open.");
    std::error_code ec;
    fs::create_directories(directory, ec);
    if (ec) return OpResult::failure("Cannot create database directory.");
    directory_ = directory;
    std::string error;
    if (!load(error)) {
        close();
        return OpResult::failure(error);
    }
    open_ = true;
    return OpResult::success();
}

// Every change is saved immediately, so closing only releases memory.
void Database::close() {
    open_ = false;
    users_.clear();
    cars_.clear();
    bookings_.clear();
    notifications_.clear();
}

bool Database::load(std::string& error) {
    bool usersOk = readTable(directory_ / "users.tsv", 4, [this](const Row& r) {
        User u;
        if (!toInt(r[0], u.id)) return false;
        u.name = r[1];
        u.email = r[2];
        u.passwordHash = r[3];
        users_.push_back(u);
        return true;
    });
    bool carsOk = readTable(directory_ / "cars.tsv", 8, [this](const Row& r) {
        CarProfile c;
        auto habit = parseDrivingHabit(r[7]);
        if (!toInt(r[0], c.id) || !toInt(r[1], c.userId) || !toInt(r[5], c.year) ||
            !toInt(r[6], c.mileageKm) || !habit) {
            return false;
        }
        c.plateNumber = r[2];
        c.make = r[3];
        c.model = r[4];
        c.habit = *habit;
        cars_.push_back(c);
        return true;
    });
    bool bookingsOk = readTable(directory_ / "bookings.tsv", 7, [this](const Row& r) {
        Booking b;
        auto status = parseBookingStatus(r[6]);
        if (!toInt(r[0], b.id) || !toInt(r[1], b.userId) || !toInt(r[2], b.carId) ||
            !toInt(r[5], b.mileageKm) || !status) {
            return false;
        }
        b.servicePackage = r[3];
        b.date = r[4];
        b.status = *status;
        bookings_.push_back(b);
        return true;
    });
    bool notesOk = readTable(directory_ / "notifications.tsv", 4, [this](const Row& r) {
        Notification n;
        if (!toInt(r[0], n.id) || !toInt(r[1], n.userId)) return false;
        n.message = r[2];
        n.read = r[3] == "1";
        notifications_.push_back(n);
        return true;
    });
    if (usersOk && carsOk && bookingsOk && notesOk) return true;
    error = "Database files are unreadable or corrupt.";
    return false;
}

bool Database::save() const {
    std::vector<Row> users, cars, bookings, notes;
    for (const User& u : users_) {
        users.push_back({std::to_string(u.id), u.name, u.email, u.passwordHash});
    }
    for (const CarProfile& c : cars_) {
        cars.push_back({std::to_string(c.id), std::to_string(c.userId), c.plateNumber, c.make,
                        c.model, std::to_string(c.year), std::to_string(c.mileageKm),
                        toString(c.habit)});
    }
    for (const Booking& b : bookings_) {
        bookings.push_back({std::to_string(b.id), std::to_string(b.userId),
                            std::to_string(b.carId), b.servicePackage, b.date,
                            std::to_string(b.mileageKm), toString(b.status)});
    }
    for (const Notification& n : notifications_) {
        notes.push_back({std::to_string(n.id), std::to_string(n.userId), n.message,
                         n.read ? "1" : "0"});
    }
    return writeTable(directory_ / "users.tsv", users) &&
           writeTable(directory_ / "cars.tsv", cars) &&
           writeTable(directory_ / "bookings.tsv", bookings) &&
           writeTable(directory_ / "notifications.tsv", notes);
}

// Applies a change, saves it, and restores the in-memory state if saving fails.
template <typename Change>
OpResult Database::commit(Change change, int newId) {
    auto users = users_;
    auto cars = cars_;
    auto bookings = bookings_;
    auto notifications = notifications_;
    change();
    if (save()) return OpResult::success(newId);
    users_ = std::move(users);
    cars_ = std::move(cars);
    bookings_ = std::move(bookings);
    notifications_ = std::move(notifications);
    return OpResult::failure("Failed to write database files.");
}

OpResult Database::createUser(const User& user) {
    if (!open_) return OpResult::failure("Database is not open.");
    if (findUserByEmail(user.email)) return OpResult::failure("Email is already registered.");
    User copy = user;
    copy.id = nextId(users_);
    return commit([&] { users_.push_back(copy); }, copy.id);
}

std::optional<User> Database::findUserById(int id) const {
    auto it = findById(users_, id);
    if (it == users_.end()) return std::nullopt;
    return *it;
}

std::optional<User> Database::findUserByEmail(const std::string& email) const {
    for (const User& u : users_) {
        if (u.email == email) return u;
    }
    return std::nullopt;
}

OpResult Database::updateUser(const User& user) {
    if (!open_) return OpResult::failure("Database is not open.");
    auto it = findById(users_, user.id);
    if (it == users_.end()) return OpResult::failure("User not found.");
    auto other = findUserByEmail(user.email);
    if (other && other->id != user.id) return OpResult::failure("Email is already registered.");
    return commit([&] { *it = user; });
}

OpResult Database::deleteUser(int id) {
    if (!open_) return OpResult::failure("Database is not open.");
    if (!findUserById(id)) return OpResult::failure("User not found.");
    return commit([&] {
        eraseIf(users_, [id](const User& u) { return u.id == id; });
        eraseIf(cars_, [id](const CarProfile& c) { return c.userId == id; });
        eraseIf(bookings_, [id](const Booking& b) { return b.userId == id; });
        eraseIf(notifications_, [id](const Notification& n) { return n.userId == id; });
    });
}

OpResult Database::createCar(const CarProfile& car) {
    if (!open_) return OpResult::failure("Database is not open.");
    if (!findUserById(car.userId)) return OpResult::failure("User not found.");
    for (const CarProfile& c : cars_) {
        if (c.plateNumber == car.plateNumber) {
            return OpResult::failure("Plate number is already registered.");
        }
    }
    CarProfile copy = car;
    copy.id = nextId(cars_);
    return commit([&] { cars_.push_back(copy); }, copy.id);
}

std::optional<CarProfile> Database::findCarById(int id) const {
    auto it = findById(cars_, id);
    if (it == cars_.end()) return std::nullopt;
    return *it;
}

std::vector<CarProfile> Database::listCarsByUser(int userId) const {
    std::vector<CarProfile> result;
    for (const CarProfile& c : cars_) {
        if (c.userId == userId) result.push_back(c);
    }
    return result;
}

OpResult Database::updateCar(const CarProfile& car) {
    if (!open_) return OpResult::failure("Database is not open.");
    auto it = findById(cars_, car.id);
    if (it == cars_.end()) return OpResult::failure("Car not found.");
    if (car.userId != it->userId) return OpResult::failure("Car owner cannot be changed.");
    if (car.mileageKm < it->mileageKm) return OpResult::failure("Mileage cannot decrease.");
    for (const CarProfile& c : cars_) {
        if (c.id != car.id && c.plateNumber == car.plateNumber) {
            return OpResult::failure("Plate number is already registered.");
        }
    }
    return commit([&] { *it = car; });
}

OpResult Database::updateMileage(int carId, int mileageKm) {
    auto car = findCarById(carId);
    if (!car) return OpResult::failure("Car not found.");
    car->mileageKm = mileageKm;
    return updateCar(*car);
}

OpResult Database::deleteCar(int id) {
    if (!open_) return OpResult::failure("Database is not open.");
    if (!findCarById(id)) return OpResult::failure("Car not found.");
    return commit([&] {
        eraseIf(cars_, [id](const CarProfile& c) { return c.id == id; });
        eraseIf(bookings_, [id](const Booking& b) { return b.carId == id; });
    });
}

OpResult Database::createBooking(const Booking& booking) {
    if (!open_) return OpResult::failure("Database is not open.");
    auto car = findCarById(booking.carId);
    if (!car || car->userId != booking.userId) {
        return OpResult::failure("Car not found for this user.");
    }
    if (booking.servicePackage.empty() || booking.date.empty()) {
        return OpResult::failure("Service package and date are required.");
    }
    Booking copy = booking;
    copy.id = nextId(bookings_);
    copy.status = BookingStatus::PENDING;
    return commit([&] { bookings_.push_back(copy); }, copy.id);
}

std::optional<Booking> Database::findBookingById(int id) const {
    auto it = findById(bookings_, id);
    if (it == bookings_.end()) return std::nullopt;
    return *it;
}

std::vector<Booking> Database::listBookingsByCar(int carId) const {
    std::vector<Booking> result;
    for (const Booking& b : bookings_) {
        if (b.carId == carId) result.push_back(b);
    }
    return result;
}

OpResult Database::updateBookingStatus(int bookingId, BookingStatus next) {
    if (!open_) return OpResult::failure("Database is not open.");
    auto it = findById(bookings_, bookingId);
    if (it == bookings_.end()) return OpResult::failure("Booking not found.");
    if (!isValidTransition(it->status, next)) {
        return OpResult::failure("Invalid status change: " + toString(it->status) + " to " +
                                 toString(next) + ".");
    }
    return commit([&] { it->status = next; });
}

OpResult Database::addNotification(int userId, const std::string& message) {
    if (!open_) return OpResult::failure("Database is not open.");
    if (!findUserById(userId)) return OpResult::failure("User not found.");
    Notification note{nextId(notifications_), userId, message, false};
    return commit([&] { notifications_.push_back(note); }, note.id);
}

std::vector<Notification> Database::listNotifications(int userId) const {
    std::vector<Notification> result;
    for (const Notification& n : notifications_) {
        if (n.userId == userId) result.push_back(n);
    }
    return result;
}

}  // namespace smartcar
