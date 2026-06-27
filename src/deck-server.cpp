#include "deck-server.hpp"
#include "config.hpp"
#include "actions.hpp"
#include "obs-query.hpp"

#include <obs-module.h>

#include <atomic>
#include <thread>
#include <memory>

#include <httplib.h>

namespace deck {

static std::unique_ptr<httplib::Server> g_server;
static std::thread g_thread;
static std::atomic<bool> g_running{false};

// Find a button by id in the current config and run its action.
static std::string dispatch_by_id(const std::string &id)
{
	nlohmann::json cfg = load_config();
	if (!cfg.contains("buttons"))
		return "no buttons configured";
	for (const auto &btn : cfg["buttons"]) {
		if (btn.value("id", "") == id && btn.contains("action"))
			return run_action(btn["action"]);
	}
	return "no button with id: " + id;
}

void server_start(int port)
{
	if (g_running.exchange(true))
		return;

	g_server = std::make_unique<httplib::Server>();

	// Serve the mobile deck UI (index.html, app.js, style.css) from data/web.
	char *web = obs_module_file("web");
	if (web) {
		g_server->set_mount_point("/", web);
		bfree(web);
	}

	// Current deck layout for the phone to render.
	g_server->Get("/api/config",
		      [](const httplib::Request &, httplib::Response &res) {
			      try {
				      res.set_content(load_config().dump(),
						      "application/json");
			      } catch (const std::exception &e) {
				      res.status = 500;
				      res.set_content(std::string("{\"error\":\"") +
							      e.what() + "\"}",
						      "application/json");
			      }
		      });

	// Save the whole deck from the editor (writes buttons.json).
	g_server->Post("/api/config",
		       [](const httplib::Request &req, httplib::Response &res) {
			       try {
				       auto cfg = nlohmann::json::parse(req.body);
				       bool ok = save_config(cfg);
				       res.set_content(
					       nlohmann::json{{"ok", ok}}.dump(),
					       "application/json");
			       } catch (const std::exception &e) {
				       res.status = 400;
				       res.set_content(
					       nlohmann::json{{"ok", false},
							      {"error", e.what()}}
						       .dump(),
					       "application/json");
			       }
		       });

	// Real scenes/sources for the editor's dropdowns.
	g_server->Get("/api/obs/lists",
		      [](const httplib::Request &, httplib::Response &res) {
			      res.set_content(list_obs_targets().dump(),
					      "application/json");
		      });

	// Press a button: body is {"id":"..."}; server looks up + runs the action.
	g_server->Post("/api/action",
		       [](const httplib::Request &req, httplib::Response &res) {
			       std::string result;
			       try {
				       auto body = nlohmann::json::parse(req.body);
				       result = dispatch_by_id(
					       body.value("id", ""));
			       } catch (const std::exception &e) {
				       result = std::string("error: ") + e.what();
			       }
			       nlohmann::json out{{"ok", true},
						  {"result", result}};
			       res.set_content(out.dump(), "application/json");
		       });

	blog(LOG_INFO, "[obs-deck] listening on http://0.0.0.0:%d", port);
	g_thread = std::thread([port] {
		// 0.0.0.0 so your phone on the same wifi can reach it.
		g_server->listen("0.0.0.0", port);
	});
}

void server_stop()
{
	if (!g_running.exchange(false))
		return;
	if (g_server)
		g_server->stop();
	if (g_thread.joinable())
		g_thread.join();
	g_server.reset();
}

} // namespace deck
