#include "obs/obs_scene_adapter.hpp"

#include <obs-frontend-api.h>
#include <plugin-support.h>

namespace {
constexpr const char *kAuraSourceName = "Aura Random Clip";
constexpr const char *kAuraMarkerKey = "aura.clip_trigger.managed";
}

ObsSceneAdapter::~ObsSceneAdapter() = default;

PreparedAuraSceneItem ObsSceneAdapter::prepareAlwaysOnTop(VideoScaling scaling)
{
	PreparedAuraSceneItem prepared;

	obs_source_t *sceneSource = nullptr;
	obs_scene_t *scene = currentProgramScene(&sceneSource, prepared.error);
	if (!scene)
		return prepared;

	prepared.source = findOrCreateAuraSource();
	if (!prepared.source) {
		obs_source_release(sceneSource);
		prepared.error = makeAuraError(AuraErrorCode::AuraSourceCreateFailed);
		return prepared;
	}

	prepared.item = findOrAddAuraItem(scene, prepared.source);
	if (!prepared.item) {
		obs_source_release(prepared.source);
		prepared.source = nullptr;
		obs_source_release(sceneSource);
		prepared.error = makeAuraError(AuraErrorCode::AuraSourceCreateFailed);
		return prepared;
	}

	applyFullscreenTransform(prepared.item, scaling);
	obs_sceneitem_set_visible(prepared.item, true);
	obs_sceneitem_set_order(prepared.item, OBS_ORDER_MOVE_TOP);

	obs_source_release(sceneSource);
	return prepared;
}

PreparedAuraSceneItem ObsSceneAdapter::prepareCustomPlacement(VideoScaling scaling, bool fallbackToAlwaysOnTop)
{
	PreparedAuraSceneItem prepared;

	obs_source_t *sceneSource = nullptr;
	obs_scene_t *scene = currentProgramScene(&sceneSource, prepared.error);
	if (!scene)
		return prepared;

	prepared.item = findAuraItem(scene);
	if (!prepared.item) {
		obs_source_release(sceneSource);
		if (fallbackToAlwaysOnTop)
			return prepareAlwaysOnTop(scaling);

		prepared.error = makeAuraError(AuraErrorCode::CustomSceneSourceMissing);
		return prepared;
	}

	prepared.source = obs_sceneitem_get_source(prepared.item);
	if (prepared.source)
		prepared.source = obs_source_get_ref(prepared.source);

	if (!prepared.source) {
		obs_sceneitem_release(prepared.item);
		prepared.item = nullptr;
		prepared.error = makeAuraError(AuraErrorCode::AuraSourceCreateFailed);
		obs_source_release(sceneSource);
		return prepared;
	}

	obs_sceneitem_set_visible(prepared.item, true);
	obs_source_release(sceneSource);
	return prepared;
}

PreparedAuraSceneItem ObsSceneAdapter::createAuraSourceInCurrentScene(VideoScaling scaling)
{
	PreparedAuraSceneItem prepared;

	obs_source_t *sceneSource = nullptr;
	obs_scene_t *scene = currentProgramScene(&sceneSource, prepared.error);
	if (!scene)
		return prepared;

	prepared.source = findOrCreateAuraSource();
	if (!prepared.source) {
		obs_source_release(sceneSource);
		prepared.error = makeAuraError(AuraErrorCode::AuraSourceCreateFailed);
		return prepared;
	}

	prepared.item = findOrAddAuraItem(scene, prepared.source);
	if (!prepared.item) {
		obs_source_release(prepared.source);
		prepared.source = nullptr;
		obs_source_release(sceneSource);
		prepared.error = makeAuraError(AuraErrorCode::AuraSourceCreateFailed);
		return prepared;
	}

	applyFullscreenTransform(prepared.item, scaling);
	obs_sceneitem_set_visible(prepared.item, true);
	obs_sceneitem_set_order(prepared.item, OBS_ORDER_MOVE_TOP);

	obs_source_release(sceneSource);
	return prepared;
}

void ObsSceneAdapter::hide(obs_sceneitem_t *item)
{
	if (item)
		obs_sceneitem_set_visible(item, false);
}

void ObsSceneAdapter::releasePrepared(PreparedAuraSceneItem &prepared)
{
	if (prepared.item) {
		obs_sceneitem_release(prepared.item);
		prepared.item = nullptr;
	}
	if (prepared.source) {
		obs_source_release(prepared.source);
		prepared.source = nullptr;
	}
}

obs_scene_t *ObsSceneAdapter::currentProgramScene(obs_source_t **sceneSourceOut, AuraError &error)
{
	obs_source_t *sceneSource = obs_frontend_get_current_scene();
	if (!sceneSource) {
		error = makeAuraError(AuraErrorCode::NoActiveScene);
		return nullptr;
	}

	obs_scene_t *scene = obs_scene_from_source(sceneSource);
	if (!scene) {
		obs_source_release(sceneSource);
		error = makeAuraError(AuraErrorCode::NoActiveScene);
		return nullptr;
	}

	*sceneSourceOut = sceneSource;
	return scene;
}

obs_source_t *ObsSceneAdapter::findOrCreateAuraSource()
{
	obs_source_t *source = obs_get_source_by_name(kAuraSourceName);
	if (source) {
		markAuraSource(source);
		return source;
	}

	obs_data_t *settings = obs_data_create();
	obs_data_set_bool(settings, "is_local_file", true);
	obs_data_set_bool(settings, "looping", false);
	obs_data_set_bool(settings, "restart_on_activate", false);
	obs_data_set_bool(settings, "close_when_inactive", false);
	obs_data_set_bool(settings, "clear_on_media_end", true);

	source = obs_source_create("ffmpeg_source", kAuraSourceName, settings, nullptr);
	obs_data_release(settings);

	if (source)
		markAuraSource(source);

	return source;
}

obs_sceneitem_t *ObsSceneAdapter::findAuraItem(obs_scene_t *scene)
{
	obs_sceneitem_t *item = obs_scene_find_source(scene, kAuraSourceName);
	if (item)
		obs_sceneitem_addref(item);

	return item;
}

obs_sceneitem_t *ObsSceneAdapter::findOrAddAuraItem(obs_scene_t *scene, obs_source_t *source)
{
	obs_sceneitem_t *item = findAuraItem(scene);
	if (item) {
		return item;
	}

	item = obs_scene_add(scene, source);
	if (item)
		obs_sceneitem_addref(item);

	return item;
}

void ObsSceneAdapter::markAuraSource(obs_source_t *source)
{
	if (!source)
		return;

	obs_data_t *privateSettings = obs_source_get_private_settings(source);
	if (!privateSettings)
		return;

	obs_data_set_bool(privateSettings, kAuraMarkerKey, true);
	obs_data_release(privateSettings);
}

bool ObsSceneAdapter::isAuraSource(obs_source_t *source)
{
	if (!source)
		return false;

	obs_data_t *privateSettings = obs_source_get_private_settings(source);
	if (!privateSettings)
		return false;

	const bool isManaged = obs_data_get_bool(privateSettings, kAuraMarkerKey);
	obs_data_release(privateSettings);
	return isManaged;
}

void ObsSceneAdapter::applyFullscreenTransform(obs_sceneitem_t *item, VideoScaling scaling)
{
	if (!item)
		return;

	obs_video_info videoInfo = {};
	if (!obs_get_video_info(&videoInfo))
		return;

	vec2 position = {};
	position.x = 0.0f;
	position.y = 0.0f;
	obs_sceneitem_set_pos(item, &position);

	vec2 bounds = {};
	bounds.x = static_cast<float>(videoInfo.base_width);
	bounds.y = static_cast<float>(videoInfo.base_height);
	obs_sceneitem_set_bounds(item, &bounds);
	obs_sceneitem_set_bounds_alignment(item, OBS_ALIGN_CENTER);
	obs_sceneitem_set_bounds_type(item, scaling == VideoScaling::Contain ? OBS_BOUNDS_SCALE_INNER
									      : OBS_BOUNDS_SCALE_OUTER);
}
