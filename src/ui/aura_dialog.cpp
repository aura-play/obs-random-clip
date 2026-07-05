#include "ui/aura_dialog.hpp"

#include <QCheckBox>
#include <QComboBox>
#include <QDialogButtonBox>
#include <QFileDialog>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QRadioButton>
#include <QVariant>
#include <QVBoxLayout>

#include <utility>

AuraDialog::AuraDialog(QWidget *parent) : QDialog(parent)
{
	setWindowTitle("Aura Clip Trigger");
	setMinimumWidth(520);

	auto *rootLayout = new QVBoxLayout(this);

	auto *titleLabel = new QLabel("Aura Clip Trigger", this);
	auto titleFont = titleLabel->font();
	titleFont.setPointSize(titleFont.pointSize() + 4);
	titleFont.setBold(true);
	titleLabel->setFont(titleFont);
	rootLayout->addWidget(titleLabel);

	auto *subtitleLabel = new QLabel("Turn a folder of clips into one hotkey.", this);
	rootLayout->addWidget(subtitleLabel);

	auto *formLayout = new QFormLayout();
	rootLayout->addLayout(formLayout);

	auto *folderRow = new QWidget(this);
	auto *folderLayout = new QHBoxLayout(folderRow);
	folderLayout->setContentsMargins(0, 0, 0, 0);
	folderEdit_ = new QLineEdit(folderRow);
	browseButton_ = new QPushButton("Browse", folderRow);
	folderLayout->addWidget(folderEdit_);
	folderLayout->addWidget(browseButton_);
	formLayout->addRow("Clip folder", folderRow);

	clipCountLabel_ = new QLabel("No folder selected.", this);
	formLayout->addRow("", clipCountLabel_);

	scenePlacementCombo_ = new QComboBox(this);
	scenePlacementCombo_->addItem("Always on top", QVariant::fromValue(0));
	scenePlacementCombo_->addItem("Custom placement", QVariant::fromValue(1));
	formLayout->addRow("Scene placement", scenePlacementCombo_);

	scenePlacementHelpLabel_ = new QLabel("Fullscreen above the current live scene.", this);
	scenePlacementHelpLabel_->setWordWrap(true);
	formLayout->addRow("", scenePlacementHelpLabel_);

	customPlacementWidget_ = new QWidget(this);
	auto *customPlacementLayout = new QVBoxLayout(customPlacementWidget_);
	customPlacementLayout->setContentsMargins(0, 0, 0, 0);
	createAuraSourceButton_ = new QPushButton("Create Aura source in this scene", customPlacementWidget_);
	customPlacementFallbackCheck_ =
		new QCheckBox("Use Always on top when this scene has no Aura source", customPlacementWidget_);
	customPlacementLayout->addWidget(createAuraSourceButton_);
	customPlacementLayout->addWidget(customPlacementFallbackCheck_);
	formLayout->addRow("Custom placement", customPlacementWidget_);

	videoScalingCombo_ = new QComboBox(this);
	videoScalingCombo_->addItem("Cover", QVariant::fromValue(0));
	videoScalingCombo_->addItem("Contain", QVariant::fromValue(1));
	formLayout->addRow("Video scaling", videoScalingCombo_);

	avoidRecentRepeatsCheck_ = new QCheckBox("Avoid recent repeats", this);
	formLayout->addRow("Random behavior", avoidRecentRepeatsCheck_);

	recentLimitCombo_ = new QComboBox(this);
	for (int value : {1, 2, 3, 5, 10})
		recentLimitCombo_->addItem(QString::number(value), value);
	formLayout->addRow("Avoid the last", recentLimitCombo_);

	auto *afterPlaybackWidget = new QWidget(this);
	auto *afterPlaybackLayout = new QVBoxLayout(afterPlaybackWidget);
	afterPlaybackLayout->setContentsMargins(0, 0, 0, 0);
	hideAfterPlaybackRadio_ = new QRadioButton("Hide the Aura source", afterPlaybackWidget);
	keepAfterPlaybackRadio_ = new QRadioButton("Keep the Aura source visible", afterPlaybackWidget);
	afterPlaybackLayout->addWidget(hideAfterPlaybackRadio_);
	afterPlaybackLayout->addWidget(keepAfterPlaybackRadio_);
	formLayout->addRow("After playback", afterPlaybackWidget);

	restartOnTriggerCheck_ = new QCheckBox("Restart from the beginning on every trigger", this);
	formLayout->addRow("Playback", restartOnTriggerCheck_);

	auto *hotkeyRow = new QWidget(this);
	auto *hotkeyLayout = new QHBoxLayout(hotkeyRow);
	hotkeyLayout->setContentsMargins(0, 0, 0, 0);
	hotkeyStatusLabel_ = new QLabel("Hotkey not configured", hotkeyRow);
	openHotkeysButton_ = new QPushButton("Open OBS Hotkeys", hotkeyRow);
	hotkeyLayout->addWidget(hotkeyStatusLabel_, 1);
	hotkeyLayout->addWidget(openHotkeysButton_);
	formLayout->addRow("Hotkey", hotkeyRow);

	auto *statusHeader = new QLabel("Status", this);
	auto statusFont = statusHeader->font();
	statusFont.setBold(true);
	statusHeader->setFont(statusFont);
	rootLayout->addWidget(statusHeader);

	statusStateLabel_ = new QLabel("Ready", this);
	statusDetailLabel_ = new QLabel("Last clip: none", this);
	statusDetailLabel_->setWordWrap(true);
	rootLayout->addWidget(statusStateLabel_);
	rootLayout->addWidget(statusDetailLabel_);

	auto *buttonRow = new QHBoxLayout();
	buttonRow->addStretch();
	testButton_ = new QPushButton("Test random clip", this);
	saveButton_ = new QPushButton("Save settings", this);
	buttonRow->addWidget(testButton_);
	buttonRow->addWidget(saveButton_);
	rootLayout->addLayout(buttonRow);

	connect(browseButton_, &QPushButton::clicked, this, [this]() { browseFolder(); });
	connect(saveButton_, &QPushButton::clicked, this, [this]() { saveSettings(); });
	connect(testButton_, &QPushButton::clicked, this, [this]() { testRandomClip(); });
	connect(createAuraSourceButton_, &QPushButton::clicked, this, [this]() { createAuraSource(); });
	connect(openHotkeysButton_, &QPushButton::clicked, this, [this]() { openHotkeys(); });
	connect(folderEdit_, &QLineEdit::editingFinished, this, [this]() { updateClipCount(); });
	connect(avoidRecentRepeatsCheck_, &QCheckBox::toggled, this, [this]() { syncRecentLimitEnabled(); });
	connect(scenePlacementCombo_, &QComboBox::currentIndexChanged, this,
		[this]() { syncScenePlacementControls(); });

	syncScenePlacementControls();
}

void AuraDialog::setConfig(const AuraConfig &config)
{
	folderEdit_->setText(QString::fromStdString(config.clipFolder));
	scenePlacementCombo_->setCurrentIndex(config.scenePlacement == ScenePlacement::CustomPlacement ? 1 : 0);
	videoScalingCombo_->setCurrentIndex(config.videoScaling == VideoScaling::Contain ? 1 : 0);
	avoidRecentRepeatsCheck_->setChecked(config.avoidRecentRepeats);
	recentLimitCombo_->setCurrentText(QString::number(normalizeRecentLimit(config.recentLimit)));
	customPlacementFallbackCheck_->setChecked(config.customPlacementFallback);
	hideAfterPlaybackRadio_->setChecked(config.afterPlayback == AfterPlayback::HideAuraSource);
	keepAfterPlaybackRadio_->setChecked(config.afterPlayback == AfterPlayback::KeepAuraSourceVisible);
	restartOnTriggerCheck_->setChecked(config.restartOnTrigger);
	syncRecentLimitEnabled();
	syncScenePlacementControls();
	updateClipCount();
}

AuraConfig AuraDialog::config() const
{
	AuraConfig config;
	config.clipFolder = folderEdit_->text().trimmed().toStdString();
	config.scenePlacement =
		scenePlacementCombo_->currentIndex() == 1 ? ScenePlacement::CustomPlacement : ScenePlacement::AlwaysOnTop;
	config.videoScaling = videoScalingCombo_->currentIndex() == 1 ? VideoScaling::Contain : VideoScaling::Cover;
	config.avoidRecentRepeats = avoidRecentRepeatsCheck_->isChecked();
	config.recentLimit = normalizeRecentLimit(recentLimitCombo_->currentData().toInt());
	config.customPlacementFallback = customPlacementFallbackCheck_->isChecked();
	config.afterPlayback = keepAfterPlaybackRadio_->isChecked() ? AfterPlayback::KeepAuraSourceVisible
								   : AfterPlayback::HideAuraSource;
	config.restartOnTrigger = restartOnTriggerCheck_->isChecked();
	return config;
}

void AuraDialog::setStatus(const PlaybackStatus &status)
{
	const auto presented = statusPresenter_.present(status);
	statusStateLabel_->setText(presented.stateLabel);
	statusDetailLabel_->setText(presented.detail);
	const bool isPlaying = status.phase == PlaybackPhase::Playing || status.message == "A clip is already playing.";
	testButton_->setText(isPlaying ? "Playing..." : "Test random clip");
	testButton_->setEnabled(!isPlaying);
}

void AuraDialog::setHotkeyConfigured(bool configured)
{
	hotkeyStatusLabel_->setText(configured ? "Hotkey configured" : "Hotkey not configured");
}

void AuraDialog::setSaveCallback(SaveCallback callback)
{
	saveCallback_ = std::move(callback);
}

void AuraDialog::setTestCallback(TestCallback callback)
{
	testCallback_ = std::move(callback);
}

void AuraDialog::setCreateAuraSourceCallback(CreateAuraSourceCallback callback)
{
	createAuraSourceCallback_ = std::move(callback);
}

void AuraDialog::setOpenHotkeysCallback(OpenHotkeysCallback callback)
{
	openHotkeysCallback_ = std::move(callback);
}

void AuraDialog::setScanCallback(ScanCallback callback)
{
	scanCallback_ = std::move(callback);
}

void AuraDialog::browseFolder()
{
	const auto folder = QFileDialog::getExistingDirectory(this, "Choose clip folder", folderEdit_->text());
	if (folder.isEmpty())
		return;

	folderEdit_->setText(folder);
	updateClipCount();
}

void AuraDialog::saveSettings()
{
	if (saveCallback_)
		saveCallback_(config());
}

void AuraDialog::testRandomClip()
{
	if (testCallback_)
		testCallback_(config());
}

void AuraDialog::createAuraSource()
{
	if (createAuraSourceCallback_)
		createAuraSourceCallback_(config());
}

void AuraDialog::openHotkeys()
{
	if (openHotkeysCallback_)
		openHotkeysCallback_();
}

void AuraDialog::updateClipCount()
{
	if (!scanCallback_) {
		clipCountLabel_->setText("Choose a folder of clips.");
		return;
	}

	const auto scanResult = scanCallback_(folderEdit_->text().trimmed().toStdString());
	if (scanResult.ok()) {
		clipCountLabel_->setText(QString("%1 supported video files found.").arg(scanResult.clips.size()));
		return;
	}

	clipCountLabel_->setText(QString::fromStdString(scanResult.error.userMessage));
}

void AuraDialog::syncRecentLimitEnabled()
{
	recentLimitCombo_->setEnabled(avoidRecentRepeatsCheck_->isChecked());
}

void AuraDialog::syncScenePlacementControls()
{
	const bool customPlacement = scenePlacementCombo_->currentIndex() == 1;
	customPlacementWidget_->setVisible(customPlacement);
	scenePlacementHelpLabel_->setText(customPlacement ? "Use the Aura source already placed in the current live scene."
							  : "Fullscreen above the current live scene.");
}
