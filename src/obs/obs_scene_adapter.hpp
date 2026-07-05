#pragma once

#include "core/aura_config.hpp"
#include "core/aura_error.hpp"

#include <obs.h>

struct PreparedAuraSceneItem {
	obs_source_t *source = nullptr;
	obs_sceneitem_t *item = nullptr;
	AuraError error;

	bool ok() const { return source && item && !error.hasError(); }
};

class ObsSceneAdapter {
public:
	~ObsSceneAdapter();

	PreparedAuraSceneItem prepareAlwaysOnTop(VideoScaling scaling);
	PreparedAuraSceneItem prepareCustomPlacement(VideoScaling scaling, bool fallbackToAlwaysOnTop);
	PreparedAuraSceneItem createAuraSourceInCurrentScene(VideoScaling scaling);
	void hide(obs_sceneitem_t *item);
	void releasePrepared(PreparedAuraSceneItem &prepared);

private:
	static obs_scene_t *currentProgramScene(obs_source_t **sceneSourceOut, AuraError &error);
	static obs_source_t *findOrCreateAuraSource();
	static obs_sceneitem_t *findOrAddAuraItem(obs_scene_t *scene, obs_source_t *source);
	static obs_sceneitem_t *findAuraItem(obs_scene_t *scene);
	static void markAuraSource(obs_source_t *source);
	static bool isAuraSource(obs_source_t *source);
	static void applyFullscreenTransform(obs_sceneitem_t *item, VideoScaling scaling);
};
