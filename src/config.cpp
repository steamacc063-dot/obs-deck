#include "config.hpp"

#include <obs-module.h>
#include <util/platform.h>

#include <fstream>
#include <sstream>

namespace deck {

static std::string read_file(const std::string &path)
{
	std::ifstream f(path, std::ios::binary);
	std::stringstream ss;
	ss << f.rdbuf();
	return ss.str();
}

std::string ensure_config_file()
{
	// e.g. ~/Library/Application Support/obs-studio/plugin_config/obs-deck/buttons.json
	char *cfg = obs_module_config_path("buttons.json");
	std::string path = cfg ? cfg : "";
	bfree(cfg);

	if (path.empty())
		return path;

	if (os_file_exists(path.c_str()))
		return path;

	// Make sure the config directory exists.
	char *dir = obs_module_config_path("");
	if (dir) {
		os_mkdirs(dir);
		bfree(dir);
	}

	// Copy the bundled default shipped in the plugin's data dir.
	char *def = obs_module_file("buttons.json");
	if (def) {
		std::string contents = read_file(def);
		bfree(def);
		std::ofstream out(path, std::ios::binary);
		out << contents;
	}
	return path;
}

nlohmann::json load_config()
{
	std::string path = ensure_config_file();
	std::string raw = read_file(path);
	if (raw.empty())
		return nlohmann::json::object();
	return nlohmann::json::parse(raw);
}

bool save_config(const nlohmann::json &cfg)
{
	std::string path = ensure_config_file();
	if (path.empty())
		return false;
	std::ofstream out(path, std::ios::binary);
	if (!out)
		return false;
	out << cfg.dump(2);
	return out.good();
}

} // namespace deck
