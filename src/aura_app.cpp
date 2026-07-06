#include "aura_app.hpp"

#include <obs-frontend-api.h>
#include <obs.h>
#include <plugin-support.h>

#include <QMessageBox>
#include <QWidget>

namespace {
struct QueuedPlaybackStatus {
	AuraApp *app = nullptr;
	PlaybackStatus status;
};
}

AuraApp::AuraApp()
	: playbackController_(configStore_,
			      recentHistoryStore_,
			      clipScanner_,
			      randomSelector_,
			      sceneAdapter_,
			      mediaSourceAdapter_)
{
}

AuraApp::~AuraApp()
{
	if (dialog_) {
		delete dialog_.data();
		dialog_.clear();
	}
}

bool AuraApp::load()
{
	obs_frontend_add_tools_menu_item("Aura Clip Trigger", &AuraApp::openDialogCallback, this);
	hotkeyAdapter_.registerHotkey([this]() {
		obs_queue_task(
			OBS_TASK_UI, [](void *data) { static_cast<AuraApp *>(data)->handleObsHotkey(); }, this, false);
	});
	playbackController_.setStatusCallback([this](const PlaybackStatus &status) { handlePlaybackStatus(status); });
	return true;
}

void AuraApp::openDialogCallback(void *data)
{
	auto *app = static_cast<AuraApp *>(data);
	if (app)
		app->openDialog();
}

void AuraApp::openDialog()
{
	if (!dialog_) {
		dialog_ = new AuraDialog(static_cast<QWidget *>(obs_frontend_get_main_window()));
		dialog_->setSaveCallback([this](const AuraConfig &config) { handleSaveSettings(config); });
		dialog_->setTestCallback([this](const AuraConfig &config) { handleTestRandomClip(config); });
		dialog_->setCreateAuraSourceCallback([this](const AuraConfig &config) { handleCreateAuraSource(config); });
		dialog_->setOpenHotkeysCallback([this]() { handleOpenHotkeys(); });
		dialog_->setHotkeyRecordCallback([this](obs_key_combination_t binding) { handleSetHotkey(binding); });
		dialog_->setClearHotkeyCallback([this]() { handleClearHotkey(); });
		dialog_->setScanCallback([this](const std::string &folder) { return clipScanner_.scan(folder); });
		dialog_->setStatus(playbackController_.currentStatus());
	}

	dialog_->setConfig(configStore_.load());
	refreshDialogHotkeyStatus();
	dialog_->show();
	dialog_->raise();
	dialog_->activateWindow();
}

void AuraApp::handleSaveSettings(const AuraConfig &config)
{
	auto existing = configStore_.load();
	auto next = config;
	next.installationId = existing.installationId;
	next.diagnosticsEnabled = existing.diagnosticsEnabled;
	configStore_.save(next);
	hotkeyAdapter_.save();

	PlaybackStatus saved;
	saved.phase = PlaybackPhase::Completed;
	saved.message = "Settings saved.";
	saved.lastClip = playbackController_.currentStatus().lastClip;
	handlePlaybackStatus(saved);
	refreshDialogHotkeyStatus();
}

void AuraApp::handleTestRandomClip(const AuraConfig &config)
{
	handleSaveSettings(config);
	playbackController_.trigger(TriggerSource::TestButton);
}

void AuraApp::handleCreateAuraSource(const AuraConfig &config)
{
	handleSaveSettings(config);

	auto prepared = sceneAdapter_.createAuraSourceInCurrentScene(config.videoScaling);
	if (!prepared.ok()) {
		PlaybackStatus failed;
		failed.phase = PlaybackPhase::Error;
		failed.message = prepared.error.userMessage;
		failed.error = prepared.error;
		failed.lastClip = playbackController_.currentStatus().lastClip;
		handlePlaybackStatus(failed);
		sceneAdapter_.releasePrepared(prepared);
		return;
	}

	sceneAdapter_.releasePrepared(prepared);

	PlaybackStatus created;
	created.phase = PlaybackPhase::Completed;
	created.message = "Aura source is ready in this scene.";
	created.lastClip = playbackController_.currentStatus().lastClip;
	handlePlaybackStatus(created);
}

void AuraApp::handleOpenHotkeys()
{
	QMessageBox::information(static_cast<QWidget *>(obs_frontend_get_main_window()),
				 "Open OBS Hotkeys",
				 "Open OBS Settings -> Hotkeys, then search for:\n\n"
				 "Aura Clip Trigger: Play random clip");
	refreshDialogHotkeyStatus();
}

void AuraApp::handleObsHotkey()
{
	playbackController_.trigger(TriggerSource::ObsHotkey);
}

void AuraApp::handleSetHotkey(obs_key_combination_t binding)
{
	if (hotkeyAdapter_.setBinding(binding))
		refreshDialogHotkeyStatus();
}

void AuraApp::handleClearHotkey()
{
	hotkeyAdapter_.clearBinding();
	refreshDialogHotkeyStatus();
}

void AuraApp::handlePlaybackStatus(const PlaybackStatus &status)
{
	if (!dialog_)
		return;

	if (!obs_in_task_thread(OBS_TASK_UI)) {
		auto *queued = new QueuedPlaybackStatus{this, status};
		obs_queue_task(
			OBS_TASK_UI,
			[](void *data) {
				auto *queued = static_cast<QueuedPlaybackStatus *>(data);
				queued->app->handlePlaybackStatus(queued->status);
				delete queued;
			},
			queued, false);
		return;
	}

	dialog_->setStatus(status);
	refreshDialogHotkeyStatus();
}

void AuraApp::refreshDialogHotkeyStatus()
{
	if (!dialog_)
		return;

	dialog_->setHotkeyText(QString::fromStdString(hotkeyAdapter_.displayText()));
}
