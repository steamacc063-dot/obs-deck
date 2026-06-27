#include "obs-query.hpp"

#include <obs.h>
#include <obs-frontend-api.h>

#include <vector>
#include <string>

namespace deck {

// obs_enum_sources callback: collect input source names.
static bool collect_source(void *param, obs_source_t *src)
{
	auto *out = static_cast<std::vector<std::string> *>(param);
	const char *name = obs_source_get_name(src);
	if (name && *name)
		out->emplace_back(name);
	return true; // keep enumerating
}

nlohmann::json list_obs_targets()
{
	nlohmann::json j;
	j["scenes"] = nlohmann::json::array();
	j["sources"] = nlohmann::json::array();

	struct obs_frontend_source_list scenes = {};
	obs_frontend_get_scenes(&scenes);
	for (size_t i = 0; i < scenes.sources.num; i++) {
		const char *n = obs_source_get_name(scenes.sources.array[i]);
		if (n && *n)
			j["scenes"].push_back(n);
	}
	obs_frontend_source_list_free(&scenes);

	std::vector<std::string> sources;
	obs_enum_sources(collect_source, &sources);
	for (const auto &n : sources)
		j["sources"].push_back(n);

	return j;
}

} // namespace deck
