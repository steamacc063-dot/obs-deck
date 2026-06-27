#pragma once
#include <string>
#include <nlohmann/json.hpp>

// Loads the user-editable buttons.json from the OBS plugin config dir.
// On first run, copies the bundled default from the plugin's data dir.
namespace deck {

// Ensure a buttons.json exists in the config dir (copy default if missing).
// Returns the absolute path to the config file.
std::string ensure_config_file();

// Read + parse buttons.json fresh from disk. Throws on parse error.
nlohmann::json load_config();

// Overwrite buttons.json with the given config (pretty-printed).
// Returns true on success.
bool save_config(const nlohmann::json &cfg);

} // namespace deck
