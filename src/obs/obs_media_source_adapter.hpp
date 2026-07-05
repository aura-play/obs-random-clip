#pragma once

#include "core/aura_error.hpp"

#include <obs.h>

#include <string>

class ObsMediaSourceAdapter {
public:
	bool setLocalFile(obs_source_t *source, const std::string &absolutePath);
	bool restart(obs_source_t *source);
	void stop(obs_source_t *source);
	obs_media_state getMediaState(obs_source_t *source) const;
};
