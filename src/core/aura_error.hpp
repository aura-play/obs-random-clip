#pragma once

#include <string>

enum class AuraErrorCode {
	None,
	NoFolderSelected,
	NoVideoFilesFound,
	FolderNotReadable,
	NoActiveScene,
	AuraSourceCreateFailed,
	CustomSceneSourceMissing,
	HotkeyNotConfigured,
	VideoFileUnavailable,
	MediaPlaybackFailed,
	PlaybackTimeout,
};

struct AuraError {
	AuraErrorCode code = AuraErrorCode::None;
	std::string userMessage;
	std::string debugMessage;
	bool retryable = false;

	bool hasError() const { return code != AuraErrorCode::None; }
};

AuraError makeAuraError(AuraErrorCode code, std::string debugMessage = {});
std::string auraErrorCodeString(AuraErrorCode code);
