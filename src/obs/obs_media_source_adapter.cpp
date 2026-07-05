#include "obs/obs_media_source_adapter.hpp"

bool ObsMediaSourceAdapter::setLocalFile(obs_source_t *source, const std::string &absolutePath)
{
	if (!source || absolutePath.empty())
		return false;

	obs_data_t *settings = obs_source_get_settings(source);
	if (!settings)
		return false;

	obs_data_set_bool(settings, "is_local_file", true);
	obs_data_set_string(settings, "local_file", absolutePath.c_str());
	obs_data_set_bool(settings, "looping", false);
	obs_data_set_bool(settings, "restart_on_activate", false);
	obs_data_set_bool(settings, "close_when_inactive", false);
	obs_data_set_bool(settings, "clear_on_media_end", true);
	obs_source_update(source, settings);
	obs_data_release(settings);
	return true;
}

bool ObsMediaSourceAdapter::restart(obs_source_t *source)
{
	if (!source)
		return false;

	obs_source_media_restart(source);
	const auto state = obs_source_media_get_state(source);
	return state != OBS_MEDIA_STATE_ERROR;
}

void ObsMediaSourceAdapter::stop(obs_source_t *source)
{
	if (source)
		obs_source_media_stop(source);
}

obs_media_state ObsMediaSourceAdapter::getMediaState(obs_source_t *source) const
{
	if (!source)
		return OBS_MEDIA_STATE_STOPPED;

	return obs_source_media_get_state(source);
}
