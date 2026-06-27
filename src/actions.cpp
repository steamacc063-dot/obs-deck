#include "actions.hpp"

#include <obs.h>
#include <obs-frontend-api.h>

#include <functional>
#include <thread>
#include <cstdlib>

#include <httplib.h>

namespace deck {

// Run a callable on OBS's UI thread and wait for it (frontend calls want this).
static void run_on_ui(std::function<void()> fn)
{
	obs_queue_task(
		OBS_TASK_UI,
		[](void *p) { (*static_cast<std::function<void()> *>(p))(); },
		&fn, true);
}

static bool wants(const std::string &value, bool active)
{
	if (value == "start")
		return true;
	if (value == "stop")
		return false;
	return !active; // "toggle" or anything else
}

// --- OBS actions -----------------------------------------------------------

static std::string do_scene(const std::string &name)
{
	run_on_ui([&] {
		obs_source_t *scene = obs_get_source_by_name(name.c_str());
		if (scene) {
			obs_frontend_set_current_scene(scene);
			obs_source_release(scene);
		}
	});
	return "scene -> " + name;
}

static std::string do_toggle_source(const std::string &name)
{
	run_on_ui([&] {
		obs_source_t *cur = obs_frontend_get_current_scene();
		obs_scene_t *scene = obs_scene_from_source(cur);
		obs_sceneitem_t *item =
			obs_scene_find_source(scene, name.c_str());
		if (item)
			obs_sceneitem_set_visible(item,
						  !obs_sceneitem_visible(item));
		obs_source_release(cur);
	});
	return "toggled source " + name;
}

static std::string do_mute(const std::string &name)
{
	run_on_ui([&] {
		obs_source_t *s = obs_get_source_by_name(name.c_str());
		if (s) {
			obs_source_set_muted(s, !obs_source_muted(s));
			obs_source_release(s);
		}
	});
	return "toggled mute " + name;
}

static std::string do_stream(const std::string &value)
{
	run_on_ui([&] {
		if (wants(value, obs_frontend_streaming_active()))
			obs_frontend_streaming_start();
		else
			obs_frontend_streaming_stop();
	});
	return "stream " + value;
}

static std::string do_record(const std::string &value)
{
	run_on_ui([&] {
		if (wants(value, obs_frontend_recording_active()))
			obs_frontend_recording_start();
		else
			obs_frontend_recording_stop();
	});
	return "record " + value;
}

// --- Generic actions -------------------------------------------------------

static std::string do_shell(const std::string &command)
{
	// Detach so a slow command never blocks the HTTP response / OBS.
	std::thread([command] { std::system(command.c_str()); }).detach();
	return "ran shell command";
}

static std::string do_http(const nlohmann::json &a)
{
	std::string url = a.value("url", "");
	std::string method = a.value("method", "GET");
	std::string body = a.value("body", "");
	std::string ctype = a.value("content_type", "application/json");
	if (url.empty())
		return "http: missing url";

	// Split "scheme://host[:port]" from the path.
	auto scheme_end = url.find("://");
	auto path_start = url.find('/', scheme_end == std::string::npos
						 ? 0
						 : scheme_end + 3);
	std::string base = (path_start == std::string::npos)
				   ? url
				   : url.substr(0, path_start);
	std::string path = (path_start == std::string::npos)
				   ? "/"
				   : url.substr(path_start);

	std::thread([base, path, method, body, ctype] {
		httplib::Client cli(base);
		cli.set_follow_location(true);
		if (method == "POST")
			cli.Post(path, body, ctype);
		else
			cli.Get(path);
	}).detach();
	return "fired webhook " + base;
}

// --- Dispatch --------------------------------------------------------------

std::string run_action(const nlohmann::json &action)
{
	std::string type = action.value("type", "");
	if (type == "scene")
		return do_scene(action.value("name", ""));
	if (type == "toggle_source")
		return do_toggle_source(action.value("name", ""));
	if (type == "mute")
		return do_mute(action.value("name", ""));
	if (type == "stream")
		return do_stream(action.value("value", "toggle"));
	if (type == "record")
		return do_record(action.value("value", "toggle"));
	if (type == "shell")
		return do_shell(action.value("command", ""));
	if (type == "http")
		return do_http(action);
	return "unknown action type: " + type;
}

} // namespace deck
