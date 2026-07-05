#include "ui/status_presenter.hpp"

PresentedStatus StatusPresenter::present(const PlaybackStatus &status) const
{
	PresentedStatus presented;

	switch (status.phase) {
	case PlaybackPhase::Idle:
		presented.stateLabel = "Ready";
		break;
	case PlaybackPhase::ValidatingConfig:
	case PlaybackPhase::ResolvingScene:
	case PlaybackPhase::SelectingClip:
	case PlaybackPhase::StartingPlayback:
		presented.stateLabel = "Working";
		break;
	case PlaybackPhase::Playing:
		presented.stateLabel = "Playing";
		break;
	case PlaybackPhase::Completed:
		presented.stateLabel = "Ready";
		break;
	case PlaybackPhase::Warning:
		presented.stateLabel = "Warning";
		presented.isWarning = true;
		break;
	case PlaybackPhase::Error:
		presented.stateLabel = "Cannot play clips";
		presented.isError = true;
		break;
	}

	presented.detail = QString::fromStdString(status.message);
	if (!status.currentClip.empty())
		presented.detail += "\nCurrent clip: " + QString::fromStdString(status.currentClip);
	else if (!status.lastClip.empty())
		presented.detail += "\nLast clip: " + QString::fromStdString(status.lastClip);

	return presented;
}
