#include <obs-module.h>

#include "deck-server.hpp"
#include "config.hpp"
#include "menu.hpp"

OBS_DECLARE_MODULE()
OBS_MODULE_USE_DEFAULT_LOCALE("obs-deck", "en-US")

bool obs_module_load(void)
{
	deck::ensure_config_file(); // create buttons.json from default if needed
	deck::server_start(deck::kPort);
	deck::menu_register(); // adds entries under OBS's Tools menu
	blog(LOG_INFO, "[obs-deck] loaded");
	return true;
}

void obs_module_unload(void)
{
	deck::server_stop();
	blog(LOG_INFO, "[obs-deck] unloaded");
}

const char *obs_module_description(void)
{
	return "Phone stream-deck: control OBS, run commands, fire webhooks";
}
