#include "core/aura_error.hpp"

#include <utility>

std::string auraErrorCodeString(AuraErrorCode code)
{
	switch (code) {
	case AuraErrorCode::None:
		return "NONE";
	case AuraErrorCode::NoFolderSelected:
		return "NO_FOLDER_SELECTED";
	case AuraErrorCode::NoVideoFilesFound:
		return "NO_VIDEO_FILES_FOUND";
	case AuraErrorCode::FolderNotReadable:
		return "FOLDER_NOT_READABLE";
	case AuraErrorCode::NoActiveScene:
		return "NO_ACTIVE_SCENE";
	case AuraErrorCode::AuraSourceCreateFailed:
		return "AURA_SOURCE_CREATE_FAILED";
	case AuraErrorCode::CustomSceneSourceMissing:
		return "CUSTOM_SCENE_SOURCE_MISSING";
	case AuraErrorCode::HotkeyNotConfigured:
		return "HOTKEY_NOT_CONFIGURED";
	case AuraErrorCode::VideoFileUnavailable:
		return "VIDEO_FILE_UNAVAILABLE";
	case AuraErrorCode::MediaPlaybackFailed:
		return "MEDIA_PLAYBACK_FAILED";
	case AuraErrorCode::PlaybackTimeout:
		return "PLAYBACK_TIMEOUT";
	}

	return "UNKNOWN";
}

AuraError makeAuraError(AuraErrorCode code, std::string debugMessage)
{
	AuraError error;
	error.code = code;
	error.debugMessage = std::move(debugMessage);

	switch (code) {
	case AuraErrorCode::None:
		error.userMessage = "Ready";
		break;
	case AuraErrorCode::NoFolderSelected:
		error.userMessage = "Choose a clip folder before testing.";
		error.retryable = true;
		break;
	case AuraErrorCode::NoVideoFilesFound:
		error.userMessage = "No supported video files found in this folder.";
		error.retryable = true;
		break;
	case AuraErrorCode::FolderNotReadable:
		error.userMessage = "Aura cannot read this folder.";
		error.retryable = true;
		break;
	case AuraErrorCode::NoActiveScene:
		error.userMessage = "No active OBS scene is available.";
		error.retryable = true;
		break;
	case AuraErrorCode::AuraSourceCreateFailed:
		error.userMessage = "Cannot create Aura source in the current scene.";
		error.retryable = true;
		break;
	case AuraErrorCode::CustomSceneSourceMissing:
		error.userMessage = "Create an Aura source in this scene, or enable Always on top fallback.";
		error.retryable = true;
		break;
	case AuraErrorCode::HotkeyNotConfigured:
		error.userMessage = "Set a hotkey in OBS Settings -> Hotkeys.";
		error.retryable = true;
		break;
	case AuraErrorCode::VideoFileUnavailable:
		error.userMessage = "The selected clip is no longer available.";
		error.retryable = true;
		break;
	case AuraErrorCode::MediaPlaybackFailed:
		error.userMessage = "Could not play a clip from this folder.";
		error.retryable = true;
		break;
	case AuraErrorCode::PlaybackTimeout:
		error.userMessage = "Playback did not start in time.";
		error.retryable = true;
		break;
	}

	return error;
}
