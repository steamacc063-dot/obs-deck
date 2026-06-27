#pragma once
#include <string>
#include <nlohmann/json.hpp>

namespace deck {

// Execute one button action. `action` is the JSON object under a button's
// "action" key. Returns a short human-readable result string.
// Supported types:
//   {"type":"scene","name":"Scene Name"}
//   {"type":"toggle_source","name":"Source Name"}   // visibility in current scene
//   {"type":"mute","name":"Audio Source"}            // toggles mute
//   {"type":"stream","value":"start|stop|toggle"}
//   {"type":"record","value":"start|stop|toggle"}
//   {"type":"shell","command":"..."}                 // runs detached
//   {"type":"http","method":"GET|POST","url":"...","body":"...","content_type":"..."}
std::string run_action(const nlohmann::json &action);

} // namespace deck
