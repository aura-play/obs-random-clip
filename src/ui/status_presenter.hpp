#pragma once

#include "core/playback_state.hpp"

#include <QString>

struct PresentedStatus {
	QString stateLabel;
	QString detail;
	bool isError = false;
	bool isWarning = false;
};

class StatusPresenter {
public:
	PresentedStatus present(const PlaybackStatus &status) const;
};
