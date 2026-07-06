#pragma once

#include "core/clip_scanner.hpp"
#include "core/playback_controller.hpp"
#include "core/random_selector.hpp"
#include "obs/obs_media_source_adapter.hpp"
#include "obs/obs_hotkey_adapter.hpp"
#include "obs/obs_scene_adapter.hpp"
#include "storage/config_store.hpp"
#include "storage/recent_history_store.hpp"
#include "ui/aura_dialog.hpp"

#include <QPointer>

class AuraApp {
public:
	AuraApp();
	~AuraApp();

	bool load();

private:
	static void openDialogCallback(void *data);

	void openDialog();
	void handleSaveSettings(const AuraConfig &config);
	void handleTestRandomClip(const AuraConfig &config);
	void handleCreateAuraSource(const AuraConfig &config);
	void handleOpenHotkeys();
	void handleObsHotkey();
	void handleSetHotkey(obs_key_combination_t binding);
	void handleClearHotkey();
	void handlePlaybackStatus(const PlaybackStatus &status);
	void refreshDialogHotkeyStatus();

	ConfigStore configStore_;
	RecentHistoryStore recentHistoryStore_;
	ClipScanner clipScanner_;
	RandomSelector randomSelector_;
	ObsSceneAdapter sceneAdapter_;
	ObsMediaSourceAdapter mediaSourceAdapter_;
	ObsHotkeyAdapter hotkeyAdapter_;
	PlaybackController playbackController_;
	QPointer<AuraDialog> dialog_;
};
