#pragma once

#include "core/clip_scanner.hpp"
#include "core/playback_state.hpp"
#include "core/random_selector.hpp"
#include "obs/obs_media_source_adapter.hpp"
#include "obs/obs_scene_adapter.hpp"
#include "storage/config_store.hpp"
#include "storage/recent_history_store.hpp"

#include <functional>
#include <string>
#include <vector>

class PlaybackController {
public:
	using StatusCallback = std::function<void(const PlaybackStatus &)>;

	PlaybackController(ConfigStore &configStore,
			   RecentHistoryStore &recentHistoryStore,
			   ClipScanner &clipScanner,
			   RandomSelector &randomSelector,
			   ObsSceneAdapter &sceneAdapter,
			   ObsMediaSourceAdapter &mediaSourceAdapter);
	~PlaybackController();

	void setStatusCallback(StatusCallback callback);
	PlaybackStatus currentStatus() const;
	void trigger(TriggerSource source);

private:
	static void onMediaEnded(void *data, calldata_t *params);

	void publish(PlaybackStatus status);
	void completePlayback();
	void fail(AuraError error);
	void releaseCurrentPlayback();
	bool connectMediaSignals(obs_source_t *source);
	void disconnectMediaSignals();

	ConfigStore &configStore_;
	RecentHistoryStore &recentHistoryStore_;
	ClipScanner &clipScanner_;
	RandomSelector &randomSelector_;
	ObsSceneAdapter &sceneAdapter_;
	ObsMediaSourceAdapter &mediaSourceAdapter_;

	StatusCallback statusCallback_;
	PlaybackStatus status_;
	bool playing_ = false;
	bool mediaSignalsConnected_ = false;
	obs_source_t *currentSource_ = nullptr;
	obs_sceneitem_t *currentItem_ = nullptr;
	std::string currentClipHash_;
	AuraConfig currentConfig_;
};
