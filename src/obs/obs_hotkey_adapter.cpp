#include "obs/obs_hotkey_adapter.hpp"

#include <obs-module.h>
#include <util/bmem.h>

#include <QDir>
#include <QFile>
#include <QFileInfo>

#include <string>
#include <utility>

namespace {
constexpr const char *kHotkeyName = "AuraClipTrigger.PlayRandomClip";
constexpr const char *kHotkeyDescription = "Aura Clip Trigger: Play random clip";
constexpr const char *kHotkeyDataKey = "playRandomClip";
}

ObsHotkeyAdapter::ObsHotkeyAdapter() = default;

ObsHotkeyAdapter::~ObsHotkeyAdapter()
{
	unregisterHotkey();
}

bool ObsHotkeyAdapter::registerHotkey(TriggerCallback callback)
{
	triggerCallback_ = std::move(callback);
	if (hotkeyId_ != OBS_INVALID_HOTKEY_ID)
		return true;

	hotkeyId_ = obs_hotkey_register_frontend(kHotkeyName, kHotkeyDescription, &ObsHotkeyAdapter::onHotkey, this);
	if (hotkeyId_ == OBS_INVALID_HOTKEY_ID)
		return false;

	load();
	return true;
}

void ObsHotkeyAdapter::unregisterHotkey()
{
	if (hotkeyId_ == OBS_INVALID_HOTKEY_ID)
		return;

	save();
	obs_hotkey_unregister(hotkeyId_);
	hotkeyId_ = OBS_INVALID_HOTKEY_ID;
}

bool ObsHotkeyAdapter::isRegistered() const
{
	return hotkeyId_ != OBS_INVALID_HOTKEY_ID;
}

bool ObsHotkeyAdapter::isConfigured() const
{
	if (hotkeyId_ == OBS_INVALID_HOTKEY_ID)
		return false;

	obs_data_array_t *array = obs_hotkey_save(hotkeyId_);
	if (!array)
		return false;

	const bool configured = obs_data_array_count(array) > 0;
	obs_data_array_release(array);
	return configured;
}

void ObsHotkeyAdapter::save() const
{
	if (hotkeyId_ == OBS_INVALID_HOTKEY_ID)
		return;

	obs_data_array_t *array = obs_hotkey_save(hotkeyId_);
	if (!array)
		return;

	obs_data_t *data = obs_data_create();
	obs_data_set_array(data, kHotkeyDataKey, array);
	obs_data_array_release(array);

	const auto path = QString::fromStdString(hotkeyPath());
	if (!path.isEmpty()) {
		const QFileInfo info(path);
		QDir().mkpath(info.absolutePath());
		QFile file(path);
		if (file.open(QIODevice::WriteOnly | QIODevice::Truncate)) {
			const char *json = obs_data_get_json_pretty(data);
			if (json)
				file.write(json);
		}
	}

	obs_data_release(data);
}

void ObsHotkeyAdapter::onHotkey(void *data, obs_hotkey_id id, obs_hotkey_t *hotkey, bool pressed)
{
	(void)id;
	(void)hotkey;
	if (!pressed)
		return;

	auto *adapter = static_cast<ObsHotkeyAdapter *>(data);
	if (adapter && adapter->triggerCallback_)
		adapter->triggerCallback_();
}

std::string ObsHotkeyAdapter::hotkeyPath()
{
	char *path = obs_module_config_path("hotkeys.json");
	if (!path)
		return {};

	std::string result(path);
	bfree(path);
	return result;
}

void ObsHotkeyAdapter::load() const
{
	if (hotkeyId_ == OBS_INVALID_HOTKEY_ID)
		return;

	const auto path = QString::fromStdString(hotkeyPath());
	if (path.isEmpty())
		return;

	QFile file(path);
	if (!file.open(QIODevice::ReadOnly))
		return;

	obs_data_t *data = obs_data_create_from_json(file.readAll().constData());
	if (!data)
		return;

	obs_data_array_t *array = obs_data_get_array(data, kHotkeyDataKey);
	if (array) {
		obs_hotkey_load(hotkeyId_, array);
		obs_data_array_release(array);
	}

	obs_data_release(data);
}
