#pragma once

#include <string>
#include <vector>

#include "ai.h"
#include "db.h"

namespace smartcar::ui {

std::string escapeHtml(const std::string& text);

// An empty message shows no notice. Pages link to "style.css" in the same folder.
std::string renderAuthPage(const std::string& message = "");
std::string renderCarProfilePage(const std::vector<CarProfile>& cars,
                                 const std::string& message = "");
std::string renderRecommendationPage(const CarProfile& car,
                                     const Recommendation& recommendation);

}  // namespace smartcar::ui
