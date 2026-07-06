#include "ui/aura_dialog.hpp"

#include <QCheckBox>
#include <QComboBox>
#include <QDialogButtonBox>
#include <QFileDialog>
#include <QFocusEvent>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QKeyEvent>
#include <QLabel>
#include <QLineEdit>
#include <QMouseEvent>
#include <QPushButton>
#include <QRadioButton>
#include <QSize>
#include <QStyle>
#include <QVariant>
#include <QVBoxLayout>

#include <utility>

namespace {
constexpr const char *kRecordShortcutPlaceholder = "Record shortcut";
constexpr const char *kRecordingShortcutPlaceholder = "Recording...";

uint32_t translateQtKeyboardEventModifiers(Qt::KeyboardModifiers modifiers)
{
	uint32_t obsModifiers = INTERACT_NONE;

	if (modifiers.testFlag(Qt::ShiftModifier))
		obsModifiers |= INTERACT_SHIFT_KEY;
	if (modifiers.testFlag(Qt::AltModifier))
		obsModifiers |= INTERACT_ALT_KEY;
#ifdef __APPLE__
	if (modifiers.testFlag(Qt::ControlModifier))
		obsModifiers |= INTERACT_COMMAND_KEY;
	if (modifiers.testFlag(Qt::MetaModifier))
		obsModifiers |= INTERACT_CONTROL_KEY;
#else
	if (modifiers.testFlag(Qt::ControlModifier))
		obsModifiers |= INTERACT_CONTROL_KEY;
	if (modifiers.testFlag(Qt::MetaModifier))
		obsModifiers |= INTERACT_COMMAND_KEY;
#endif

	return obsModifiers;
}

class HotkeyRecorderEdit : public QLineEdit {
public:
	using RecordCallback = std::function<void(obs_key_combination_t)>;

	explicit HotkeyRecorderEdit(QWidget *parent = nullptr) : QLineEdit(parent)
	{
		setPlaceholderText(kRecordShortcutPlaceholder);
		setMinimumWidth(300);
		setAttribute(Qt::WA_InputMethodEnabled, false);
#ifdef __APPLE__
		setReadOnly(true);
#endif
	}

	void setRecordCallback(RecordCallback callback) { callback_ = std::move(callback); }

	void finishRecording()
	{
		if (text().trimmed().isEmpty())
			clear();
		setRecording(false);
	}

protected:
	void focusInEvent(QFocusEvent *event) override
	{
		QLineEdit::focusInEvent(event);
		setRecording(true);
	}

	void focusOutEvent(QFocusEvent *event) override
	{
		QLineEdit::focusOutEvent(event);
		finishRecording();
	}

	void mousePressEvent(QMouseEvent *event) override
	{
		QLineEdit::mousePressEvent(event);
		setRecording(true);
	}

	void keyPressEvent(QKeyEvent *event) override
	{
		setRecording(true);

		if (event->isAutoRepeat()) {
			event->accept();
			return;
		}

		obs_key_combination_t binding = {};
		switch (event->key()) {
		case Qt::Key_Shift:
		case Qt::Key_Control:
		case Qt::Key_Alt:
		case Qt::Key_Meta:
			binding.key = OBS_KEY_NONE;
			break;
#ifdef __APPLE__
		case Qt::Key_CapsLock:
			binding.key = obs_key_from_virtual_key(57);
			break;
#endif
		default:
			binding.key = obs_key_from_virtual_key(event->nativeVirtualKey());
			break;
		}

		binding.modifiers = translateQtKeyboardEventModifiers(event->modifiers());
		if (!obs_key_combination_is_empty(binding) && callback_) {
			callback_(binding);
			finishRecording();
		}

		event->accept();
	}

private:
	void setRecording(bool recording)
	{
		recording_ = recording;
		setPlaceholderText(recording_ ? kRecordingShortcutPlaceholder : kRecordShortcutPlaceholder);
	}

	RecordCallback callback_;
	bool recording_ = false;
};

HotkeyRecorderEdit *hotkeyRecorder(QLineEdit *edit)
{
	return static_cast<HotkeyRecorderEdit *>(edit);
}
}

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
	auto *hotkeyEdit = new HotkeyRecorderEdit(hotkeyRow);
	hotkeyEdit_ = hotkeyEdit;
	clearHotkeyButton_ = new QPushButton(hotkeyRow);
	clearHotkeyButton_->setAccessibleName("Clear shortcut");
	clearHotkeyButton_->setIcon(style()->standardIcon(QStyle::SP_TitleBarCloseButton));
	clearHotkeyButton_->setIconSize(QSize(14, 14));
	clearHotkeyButton_->setToolTip("Clear shortcut");
	clearHotkeyButton_->setFixedSize(32, 28);
	hotkeyLayout->addWidget(hotkeyEdit_, 1);
	hotkeyLayout->addWidget(clearHotkeyButton_);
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
	connect(clearHotkeyButton_, &QPushButton::clicked, this, [this]() {
		hotkeyRecorder(hotkeyEdit_)->finishRecording();
		hotkeyEdit_->clearFocus();
		clearHotkey();
	});
	hotkeyEdit->setRecordCallback([this](obs_key_combination_t binding) { recordHotkey(binding); });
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

void AuraDialog::setHotkeyText(const QString &text)
{
	const bool hasHotkey = !text.trimmed().isEmpty();
	hotkeyEdit_->setText(hasHotkey ? text : "");
	if (!hasHotkey)
		hotkeyRecorder(hotkeyEdit_)->finishRecording();
	clearHotkeyButton_->setVisible(hasHotkey);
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

void AuraDialog::setHotkeyRecordCallback(HotkeyRecordCallback callback)
{
	hotkeyRecordCallback_ = std::move(callback);
}

void AuraDialog::setClearHotkeyCallback(ClearHotkeyCallback callback)
{
	clearHotkeyCallback_ = std::move(callback);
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

void AuraDialog::recordHotkey(obs_key_combination_t binding)
{
	if (hotkeyRecordCallback_)
		hotkeyRecordCallback_(binding);
}

void AuraDialog::clearHotkey()
{
	if (clearHotkeyCallback_)
		clearHotkeyCallback_();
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
