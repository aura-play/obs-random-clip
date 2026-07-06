#include "core/playback_controller.hpp"

#include <filesystem>
#include <utility>

PlaybackController::PlaybackController(ConfigStore &configStore,
				       RecentHistoryStore &recentHistoryStore,
				       ClipScanner &clipScanner,
				       RandomSelector &randomSelector,
				       ObsSceneAdapter &sceneAdapter,
				       ObsMediaSourceAdapter &mediaSourceAdapter)
	: configStore_(configStore),
	  recentHistoryStore_(recentHistoryStore),
	  clipScanner_(clipScanner),
	  randomSelector_(randomSelector),
	  sceneAdapter_(sceneAdapter),
	  mediaSourceAdapter_(mediaSourceAdapter)
{
	status_.phase = PlaybackPhase::Idle;
	status_.message = "Ready";
}

PlaybackController::~PlaybackController()
{
	disconnectMediaSignals();
	releaseCurrentPlayback();
}

void PlaybackController::setStatusCallback(StatusCallback callback)
{
	statusCallback_ = std::move(callback);
	if (statusCallback_)
		statusCallback_(status_);
}

PlaybackStatus PlaybackController::currentStatus() const
{
	return status_;
}

void PlaybackController::trigger(TriggerSource source)
{
	(void)source;

	if (playing_) {
		PlaybackStatus warning = status_;
		warning.phase = PlaybackPhase::Warning;
		warning.message = "A clip is already playing.";
		publish(std::move(warning));
		return;
	}

	currentConfig_ = configStore_.load();

	PlaybackStatus validating;
	validating.phase = PlaybackPhase::ValidatingConfig;
	validating.message = "Checking clips...";
	publish(std::move(validating));

	const auto scanResult = clipScanner_.scan(currentConfig_.clipFolder);
	if (!scanResult.ok()) {
		fail(scanResult.error);
		return;
	}

	auto recentHashes = recentHistoryStore_.loadRecentHashes();
	std::vector<std::string> failedHashes;
	constexpr int kMaxAttempts = 3;

	for (int attempt = 0; attempt < kMaxAttempts; ++attempt) {
		const ClipCandidate *candidate =
			randomSelector_.select(scanResult.clips, recentHashes, currentConfig_.avoidRecentRepeats,
					       normalizeRecentLimit(currentConfig_.recentLimit), failedHashes);
		if (!candidate) {
			fail(makeAuraError(AuraErrorCode::MediaPlaybackFailed));
			return;
		}

		if (!std::filesystem::exists(candidate->absolutePath)) {
			failedHashes.push_back(candidate->identityHash);
			continue;
		}

		PlaybackStatus resolving;
		resolving.phase = PlaybackPhase::ResolvingScene;
		resolving.message = "Preparing Aura source...";
		resolving.currentClip = candidate->displayName;
		publish(std::move(resolving));

		auto prepared = currentConfig_.scenePlacement == ScenePlacement::CustomPlacement
					? sceneAdapter_.prepareCustomPlacement(currentConfig_.videoScaling,
									    currentConfig_.customPlacementFallback)
					: sceneAdapter_.prepareAlwaysOnTop(currentConfig_.videoScaling);
		if (!prepared.ok()) {
			fail(prepared.error);
			return;
		}

		if (!mediaSourceAdapter_.setLocalFile(prepared.source, candidate->absolutePath)) {
			failedHashes.push_back(candidate->identityHash);
			sceneAdapter_.releasePrepared(prepared);
			continue;
		}

		releaseCurrentPlayback();
		currentSource_ = prepared.source;
		currentItem_ = prepared.item;
		prepared.source = nullptr;
		prepared.item = nullptr;
		currentClipHash_ = candidate->identityHash;

		connectMediaSignals(currentSource_);

		playing_ = true;
		if (!mediaSourceAdapter_.restart(currentSource_)) {
			playing_ = false;
			failedHashes.push_back(candidate->identityHash);
			releaseCurrentPlayback();
			continue;
		}

		PlaybackStatus playing;
		playing.phase = PlaybackPhase::Playing;
		playing.message = "Playing";
		playing.currentClip = candidate->displayName;
		playing.lastClip = status_.lastClip;
		publish(std::move(playing));
		return;
	}

	fail(makeAuraError(AuraErrorCode::MediaPlaybackFailed));
}

void PlaybackController::onMediaEnded(void *data, calldata_t *params)
{
	(void)params;
	auto *controller = static_cast<PlaybackController *>(data);
	if (!controller)
		return;

	if (!obs_in_task_thread(OBS_TASK_UI)) {
		obs_queue_task(
			OBS_TASK_UI, [](void *param) { static_cast<PlaybackController *>(param)->completePlayback(); }, controller,
			false);
		return;
	}

	controller->completePlayback();
}

void PlaybackController::publish(PlaybackStatus status)
{
	if (status.lastClip.empty())
		status.lastClip = status_.lastClip;

	status_ = std::move(status);
	if (statusCallback_)
		statusCallback_(status_);
}

void PlaybackController::completePlayback()
{
	if (!playing_)
		return;

	if (currentConfig_.afterPlayback == AfterPlayback::HideAuraSource)
		sceneAdapter_.hide(currentItem_);

	recentHistoryStore_.appendPlayedHash(currentClipHash_, normalizeRecentLimit(currentConfig_.recentLimit));

	PlaybackStatus completed;
	completed.phase = PlaybackPhase::Completed;
	completed.message = "Playback completed successfully.";
	completed.lastClip = status_.currentClip.empty() ? status_.lastClip : status_.currentClip;
	publish(std::move(completed));

	playing_ = false;
	releaseCurrentPlayback();
}

void PlaybackController::fail(AuraError error)
{
	PlaybackStatus failed;
	failed.phase = PlaybackPhase::Error;
	failed.message = error.userMessage;
	failed.error = std::move(error);
	failed.lastClip = status_.lastClip;
	publish(std::move(failed));

	playing_ = false;
	releaseCurrentPlayback();
}

void PlaybackController::releaseCurrentPlayback()
{
	disconnectMediaSignals();

	PreparedAuraSceneItem prepared;
	prepared.source = currentSource_;
	prepared.item = currentItem_;
	sceneAdapter_.releasePrepared(prepared);
	currentSource_ = nullptr;
	currentItem_ = nullptr;
	currentClipHash_.clear();
}

bool PlaybackController::connectMediaSignals(obs_source_t *source)
{
	if (!source)
		return false;

	disconnectMediaSignals();
	signal_handler_t *handler = obs_source_get_signal_handler(source);
	if (!handler)
		return false;

	signal_handler_connect(handler, "media_ended", &PlaybackController::onMediaEnded, this);
	mediaSignalsConnected_ = true;
	return true;
}

void PlaybackController::disconnectMediaSignals()
{
	if (!mediaSignalsConnected_ || !currentSource_)
		return;

	signal_handler_t *handler = obs_source_get_signal_handler(currentSource_);
	if (handler)
		signal_handler_disconnect(handler, "media_ended", &PlaybackController::onMediaEnded, this);

	mediaSignalsConnected_ = false;
}
