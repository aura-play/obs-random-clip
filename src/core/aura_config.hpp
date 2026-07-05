#pragma once

#include <string>

enum class ScenePlacement {
	AlwaysOnTop,
	CustomPlacement,
};

enum class VideoScaling {
	Cover,
	Contain,
};

enum class AfterPlayback {
	HideAuraSource,
	KeepAuraSourceVisible,
};

struct AuraConfig {
	int schemaVersion = 1;
	std::string clipFolder;
	ScenePlacement scenePlacement = ScenePlacement::AlwaysOnTop;
	VideoScaling videoScaling = VideoScaling::Cover;
	bool avoidRecentRepeats = true;
	int recentLimit = 3;
	bool customPlacementFallback = false;
	AfterPlayback afterPlayback = AfterPlayback::HideAuraSource;
	bool restartOnTrigger = true;
	bool diagnosticsEnabled = false;
	std::string installationId;
};

std::string toString(ScenePlacement placement);
std::string toString(VideoScaling scaling);
std::string toString(AfterPlayback afterPlayback);

ScenePlacement scenePlacementFromString(const std::string &value);
VideoScaling videoScalingFromString(const std::string &value);
AfterPlayback afterPlaybackFromString(const std::string &value);

int normalizeRecentLimit(int value);
