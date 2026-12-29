#include "ui.h"

namespace smartcar::ui {
namespace {

std::string page(const std::string& title, const std::string& body) {
    return "<!DOCTYPE html>\n<html lang=\"en\">\n<head>\n"
           "  <meta charset=\"utf-8\">\n"
           "  <meta name=\"viewport\" content=\"width=device-width, initial-scale=1\">\n"
           "  <title>" + escapeHtml(title) + " - Smart Car Service</title>\n"
           "  <link rel=\"stylesheet\" href=\"style.css\">\n"
           "</head>\n<body>\n<main>\n<h1>" + escapeHtml(title) + "</h1>\n" + body +
           "</main>\n</body>\n</html>\n";
}

std::string notice(const std::string& message) {
    if (message.empty()) return "";
    return "<p class=\"notice\">" + escapeHtml(message) + "</p>\n";
}

std::string field(const std::string& label, const std::string& name, const std::string& type,
                  const std::string& extra = "") {
    return "  <label>" + label + "<input type=\"" + type + "\" name=\"" + name +
           "\" required " + extra + "></label>\n";
}

}  // namespace

std::string escapeHtml(const std::string& text) {
    std::string out;
    for (char c : text) {
        switch (c) {
            case '&': out += "&amp;"; break;
            case '<': out += "&lt;"; break;
            case '>': out += "&gt;"; break;
            case '"': out += "&quot;"; break;
            case '\'': out += "&#39;"; break;
            default: out += c;
        }
    }
    return out;
}

std::string renderAuthPage(const std::string& message) {
    std::string body = notice(message);
    body += "<section class=\"card\">\n<h2>Login</h2>\n"
            "<form method=\"post\" action=\"/login\">\n" +
            field("Email", "email", "email") + field("Password", "password", "password") +
            "  <button type=\"submit\">Login</button>\n</form>\n</section>\n";
    body += "<section class=\"card\">\n<h2>Register</h2>\n"
            "<form method=\"post\" action=\"/register\">\n" +
            field("Name", "name", "text") + field("Email", "email", "email") +
            field("Password", "password", "password", "minlength=\"8\" maxlength=\"128\"") +
            "  <button type=\"submit\">Create account</button>\n</form>\n</section>\n";
    return page("Welcome", body);
}

std::string renderCarProfilePage(const std::vector<CarProfile>& cars,
                                 const std::string& message) {
    std::string body = notice(message);
    body += "<section class=\"card\">\n<h2>Add a car</h2>\n"
            "<form method=\"post\" action=\"/cars\">\n" +
            field("Plate number", "plate", "text") + field("Make", "make", "text") +
            field("Model", "model", "text") +
            field("Year", "year", "number", "min=\"1950\" max=\"2100\"") +
            field("Mileage (km)", "mileage", "number", "min=\"0\" max=\"2000000\"") +
            "  <label>Driving habit<select name=\"habit\">\n";
    for (auto habit : {DrivingHabit::NORMAL, DrivingHabit::CITY, DrivingHabit::HIGHWAY,
                       DrivingHabit::OFF_ROAD, DrivingHabit::AGGRESSIVE}) {
        body += "    <option value=\"" + toString(habit) + "\">" + toString(habit) +
                "</option>\n";
    }
    body += "  </select></label>\n  <button type=\"submit\">Save car</button>\n"
            "</form>\n</section>\n";

    body += "<section class=\"card\">\n<h2>My cars</h2>\n";
    if (cars.empty()) {
        body += "<p>No cars added yet.</p>\n";
    } else {
        body += "<ul>\n";
        for (const CarProfile& c : cars) {
            body += "  <li><strong>" + escapeHtml(c.plateNumber) + "</strong> " +
                    escapeHtml(c.make) + " " + escapeHtml(c.model) + " (" +
                    std::to_string(c.year) + "), " + std::to_string(c.mileageKm) + " km</li>\n";
        }
        body += "</ul>\n";
    }
    body += "</section>\n";
    return page("Car Profile", body);
}

std::string renderRecommendationPage(const CarProfile& car,
                                     const Recommendation& recommendation) {
    std::string body = "<section class=\"card\">\n<p>" + escapeHtml(car.plateNumber) + " - " +
                       escapeHtml(car.make) + " " + escapeHtml(car.model) + "</p>\n"
                       "<h2>" + escapeHtml(recommendation.servicePackage) + "</h2>\n"
                       "<p>" + escapeHtml(recommendation.reason) + "</p>\n"
                       "<form method=\"post\" action=\"/bookings\">\n"
                       "  <input type=\"hidden\" name=\"car_id\" value=\"" +
                       std::to_string(car.id) + "\">\n" + field("Preferred date", "date", "date") +
                       "  <button type=\"submit\">Book this service</button>\n"
                       "</form>\n</section>\n";
    return page("Service Recommendation", body);
}

}  // namespace smartcar::ui
