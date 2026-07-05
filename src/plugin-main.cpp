#include <obs-module.h>
#include <plugin-support.h>

#include "aura_app.hpp"

#include <memory>

OBS_DECLARE_MODULE()
OBS_MODULE_USE_DEFAULT_LOCALE(PLUGIN_NAME, "en-US")

namespace {
std::unique_ptr<AuraApp> app;
}

bool obs_module_load(void)
{
	app = std::make_unique<AuraApp>();
	if (!app->load()) {
		app.reset();
		obs_log(LOG_ERROR, "failed to load plugin");
		return false;
	}

	obs_log(LOG_INFO, "plugin loaded successfully (version %s)", PLUGIN_VERSION);
	return true;
}

void obs_module_unload(void)
{
	app.reset();
	obs_log(LOG_INFO, "plugin unloaded");
}
