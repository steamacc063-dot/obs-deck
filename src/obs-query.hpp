#pragma once
#include <nlohmann/json.hpp>

namespace deck {

// Returns { "scenes": [names...], "sources": [names...] } from the running OBS,
// used to populate the editor's dropdowns with real targets.
nlohmann::json list_obs_targets();

} // namespace deck
