#pragma once

#include <optional>
#include <string>
#include <vector>

#include "db.h"

namespace smartcar {

struct Recommendation {
    std::string servicePackage;
    std::string reason;
};

// Extension point for a future AI model. Return std::nullopt to fall back to the rules.
class RecommendationProvider {
public:
    virtual ~RecommendationProvider() = default;
    virtual std::optional<Recommendation> recommend(const CarProfile& car,
                                                    const std::vector<Booking>& history) = 0;
};

class RecommendationEngine {
public:
    // The provider is optional and must outlive the engine.
    explicit RecommendationEngine(RecommendationProvider* provider = nullptr)
        : provider_(provider) {}

    // Only COMPLETED bookings in 'history' count as past services.
    Recommendation recommend(const CarProfile& car, const std::vector<Booking>& history) const;

private:
    RecommendationProvider* provider_;
};

}  // namespace smartcar
