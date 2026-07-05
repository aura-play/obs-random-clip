#pragma once

#include "core/aura_config.hpp"
#include "core/clip_scanner.hpp"
#include "core/playback_state.hpp"
#include "ui/status_presenter.hpp"

#include <QDialog>

#include <functional>

class QCheckBox;
class QComboBox;
class QLabel;
class QLineEdit;
class QPushButton;
class QRadioButton;

class AuraDialog : public QDialog {
	Q_OBJECT

public:
	using SaveCallback = std::function<void(const AuraConfig &)>;
	using TestCallback = std::function<void(const AuraConfig &)>;
	using CreateAuraSourceCallback = std::function<void(const AuraConfig &)>;
	using OpenHotkeysCallback = std::function<void()>;
	using ScanCallback = std::function<ClipScanResult(const std::string &)>;

	explicit AuraDialog(QWidget *parent = nullptr);

	void setConfig(const AuraConfig &config);
	AuraConfig config() const;
	void setStatus(const PlaybackStatus &status);
	void setHotkeyConfigured(bool configured);
	void setSaveCallback(SaveCallback callback);
	void setTestCallback(TestCallback callback);
	void setCreateAuraSourceCallback(CreateAuraSourceCallback callback);
	void setOpenHotkeysCallback(OpenHotkeysCallback callback);
	void setScanCallback(ScanCallback callback);

private:
	void browseFolder();
	void saveSettings();
	void testRandomClip();
	void createAuraSource();
	void openHotkeys();
	void updateClipCount();
	void syncRecentLimitEnabled();
	void syncScenePlacementControls();

	QLineEdit *folderEdit_ = nullptr;
	QPushButton *browseButton_ = nullptr;
	QLabel *clipCountLabel_ = nullptr;
	QComboBox *scenePlacementCombo_ = nullptr;
	QLabel *scenePlacementHelpLabel_ = nullptr;
	QWidget *customPlacementWidget_ = nullptr;
	QCheckBox *customPlacementFallbackCheck_ = nullptr;
	QPushButton *createAuraSourceButton_ = nullptr;
	QComboBox *videoScalingCombo_ = nullptr;
	QCheckBox *avoidRecentRepeatsCheck_ = nullptr;
	QComboBox *recentLimitCombo_ = nullptr;
	QRadioButton *hideAfterPlaybackRadio_ = nullptr;
	QRadioButton *keepAfterPlaybackRadio_ = nullptr;
	QCheckBox *restartOnTriggerCheck_ = nullptr;
	QLabel *hotkeyStatusLabel_ = nullptr;
	QPushButton *openHotkeysButton_ = nullptr;
	QLabel *statusStateLabel_ = nullptr;
	QLabel *statusDetailLabel_ = nullptr;
	QPushButton *testButton_ = nullptr;
	QPushButton *saveButton_ = nullptr;

	SaveCallback saveCallback_;
	TestCallback testCallback_;
	CreateAuraSourceCallback createAuraSourceCallback_;
	OpenHotkeysCallback openHotkeysCallback_;
	ScanCallback scanCallback_;
	StatusPresenter statusPresenter_;
};
