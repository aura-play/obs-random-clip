#include "core/aura_config.hpp"

#include <array>

std::string toString(ScenePlacement placement)
{
	switch (placement) {
	case ScenePlacement::AlwaysOnTop:
		return "AlwaysOnTop";
	case ScenePlacement::CustomPlacement:
		return "CustomPlacement";
	}

	return "AlwaysOnTop";
}

std::string toString(VideoScaling scaling)
{
	switch (scaling) {
	case VideoScaling::Cover:
		return "Cover";
	case VideoScaling::Contain:
		return "Contain";
	}

	return "Cover";
}

std::string toString(AfterPlayback afterPlayback)
{
	switch (afterPlayback) {
	case AfterPlayback::HideAuraSource:
		return "HideAuraSource";
	case AfterPlayback::KeepAuraSourceVisible:
		return "KeepAuraSourceVisible";
	}

	return "HideAuraSource";
}

ScenePlacement scenePlacementFromString(const std::string &value)
{
	if (value == "AlwaysOnTop")
		return ScenePlacement::AlwaysOnTop;
	if (value == "CustomPlacement")
		return ScenePlacement::CustomPlacement;

	return ScenePlacement::AlwaysOnTop;
}

VideoScaling videoScalingFromString(const std::string &value)
{
	if (value == "Contain")
		return VideoScaling::Contain;

	return VideoScaling::Cover;
}

AfterPlayback afterPlaybackFromString(const std::string &value)
{
	if (value == "KeepAuraSourceVisible")
		return AfterPlayback::KeepAuraSourceVisible;

	return AfterPlayback::HideAuraSource;
}

int normalizeRecentLimit(int value)
{
	constexpr std::array<int, 5> allowed = {1, 2, 3, 5, 10};
	for (int candidate : allowed) {
		if (value == candidate)
			return value;
	}

	return 3;
}
