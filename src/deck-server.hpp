#pragma once

namespace deck {

// Port the deck server + phone UI live on. Single source of truth.
constexpr int kPort = 4466;

// Start the deck web server on the given port (non-blocking; runs on a thread).
void server_start(int port);

// Stop the server and join its thread. Safe to call if not started.
void server_stop();

} // namespace deck
