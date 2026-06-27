#pragma once
#include <string>

namespace deck {

// Add OBS Deck entries to OBS's Tools menu. Call once during module load.
void menu_register();

// Best-effort LAN IPv4 of this machine (for the phone URL). Falls back to
// 127.0.0.1 if none found.
std::string lan_ip();

} // namespace deck
