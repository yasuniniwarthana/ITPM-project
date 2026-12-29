#include "ai.h"

#include <algorithm>

#include "rules.h"

namespace smartcar {
namespace {

Recommendation ruleBased(const CarProfile& car, const std::vector<Booking>& history) {
    int lastServiceKm = 0;
    bool hasHistory = false;
    for (const Booking& b : history) {
        if (b.carId == car.id && b.status == BookingStatus::COMPLETED) {
            lastServiceKm = std::max(lastServiceKm, b.mileageKm);
            hasHistory = true;
        }
    }

    const int interval = rules::serviceIntervalKm(car.habit);
    const int sinceKm = std::max(0, car.mileageKm - lastServiceKm);
    const std::string since =
        std::to_string(sinceKm) + " km " +
        (hasHistory ? "since the last completed service" : "with no recorded service") +
        "; interval for " + toString(car.habit) + " driving is " + std::to_string(interval) +
        " km.";

    const bool passedMajor = car.mileageKm / rules::kMajorServiceEveryKm >
                             lastServiceKm / rules::kMajorServiceEveryKm;
    if (passedMajor) {
        return {std::string("Major Service Package") + rules::habitAddOn(car.habit),
                "A " + std::to_string(rules::kMajorServiceEveryKm) +
                    " km milestone has been passed. " + since};
    }
    if (sinceKm >= interval) {
        return {std::string("Standard Service Package") + rules::habitAddOn(car.habit),
                "Service is due. " + since};
    }
    if (sinceKm >= interval - rules::kDueSoonWindowKm) {
        return {"Basic Service Package", "Service is due soon. " + since};
    }
    return {"Routine Health Check", "No scheduled service is due yet. " + since};
}

}  // namespace

Recommendation RecommendationEngine::recommend(const CarProfile& car,
                                               const std::vector<Booking>& history) const {
    if (provider_ != nullptr) {
        auto result = provider_->recommend(car, history);
        if (result && !result->servicePackage.empty()) return *result;
    }
    return ruleBased(car, history);
}

}  // namespace smartcar
