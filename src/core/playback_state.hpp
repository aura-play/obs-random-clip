#pragma once

#include "core/aura_error.hpp"

#include <string>

enum class PlaybackPhase {
	Idle,
	ValidatingConfig,
	ResolvingScene,
	SelectingClip,
	StartingPlayback,
	Playing,
	Completed,
	Warning,
	Error,
};

struct PlaybackStatus {
	PlaybackPhase phase = PlaybackPhase::Idle;
	std::string message = "Ready";
	std::string currentClip;
	std::string lastClip;
	AuraError error;
};

enum class TriggerSource {
	TestButton,
	ObsHotkey,
};
