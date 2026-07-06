#include "obs/obs_hotkey_adapter.hpp"

#include <obs-frontend-api.h>
#include <obs-module.h>
#include <util/bmem.h>
#include <util/config-file.h>
#include <util/dstr.h>

#include <QDir>
#include <QFile>
#include <QFileInfo>

#include <string>
#include <utility>

namespace {
constexpr const char *kHotkeyName = "AuraClipTrigger.PlayRandomClip";
constexpr const char *kHotkeyDescription = "Aura Clip Trigger: Play random clip";
constexpr const char *kHotkeyDataKey = "playRandomClip";
constexpr const char *kProfileHotkeySection = "Hotkeys";
constexpr const char *kProfileHotkeyBindingsKey = "bindings";
constexpr auto kSuppressRecordedKeypressDuration = std::chrono::milliseconds(750);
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
	return !bindings().empty();
}

std::string ObsHotkeyAdapter::displayText() const
{
	std::string text;
	for (const auto &binding : bindings()) {
		const auto item = keyCombinationText(binding);
		if (item.empty())
			continue;

		if (!text.empty())
			text += ", ";
		text += item;
	}

	return text;
}

bool ObsHotkeyAdapter::setBinding(obs_key_combination_t binding) const
{
	if (hotkeyId_ == OBS_INVALID_HOTKEY_ID || obs_key_combination_is_empty(binding))
		return false;

	suppressTriggersUntil_ = std::chrono::steady_clock::now() + kSuppressRecordedKeypressDuration;
	auto update = [&]() { obs_hotkey_load_bindings(hotkeyId_, &binding, 1); };
	using Update = decltype(&update);
	obs_hotkey_update_atomic([](void *data) { (*static_cast<Update>(data))(); }, static_cast<void *>(&update));
	save();
	return true;
}

void ObsHotkeyAdapter::clearBinding() const
{
	if (hotkeyId_ == OBS_INVALID_HOTKEY_ID)
		return;

	auto update = [&]() { obs_hotkey_load_bindings(hotkeyId_, nullptr, 0); };
	using Update = decltype(&update);
	obs_hotkey_update_atomic([](void *data) { (*static_cast<Update>(data))(); }, static_cast<void *>(&update));
	save();
}

void ObsHotkeyAdapter::save() const
{
	if (hotkeyId_ == OBS_INVALID_HOTKEY_ID)
		return;

	obs_data_array_t *array = obs_hotkey_save(hotkeyId_);
	if (!array)
		return;

	obs_data_t *data = obs_data_create();
	obs_data_set_array(data, kProfileHotkeyBindingsKey, array);
	obs_data_array_release(array);

	config_t *profileConfig = obs_frontend_get_profile_config();
	if (profileConfig) {
		const char *json = obs_data_get_json(data);
		if (json) {
			config_set_string(profileConfig, kProfileHotkeySection, kHotkeyName, json);
			config_save(profileConfig);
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
	if (adapter && adapter->shouldSuppressTrigger())
		return;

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

std::string ObsHotkeyAdapter::keyCombinationText(obs_key_combination_t binding)
{
	if (obs_key_combination_is_empty(binding))
		return {};

	struct dstr text;
	dstr_init(&text);
	obs_key_combination_to_str(binding, &text);
	std::string result = text.array ? text.array : "";
	dstr_free(&text);
	return result;
}

bool ObsHotkeyAdapter::shouldSuppressTrigger() const
{
	if (suppressTriggersUntil_ == std::chrono::steady_clock::time_point{})
		return false;

	if (std::chrono::steady_clock::now() >= suppressTriggersUntil_) {
		suppressTriggersUntil_ = {};
		return false;
	}

	suppressTriggersUntil_ = {};
	return true;
}

std::vector<obs_key_combination_t> ObsHotkeyAdapter::bindings() const
{
	std::vector<obs_key_combination_t> result;
	if (hotkeyId_ == OBS_INVALID_HOTKEY_ID)
		return result;

	struct BindingContext {
		obs_hotkey_id hotkeyId;
		std::vector<obs_key_combination_t> *bindings;
	} context{hotkeyId_, &result};

	obs_enum_hotkey_bindings(
		[](void *data, size_t, obs_hotkey_binding_t *binding) {
			auto *context = static_cast<BindingContext *>(data);
			if (obs_hotkey_binding_get_hotkey_id(binding) == context->hotkeyId) {
				const auto combo = obs_hotkey_binding_get_key_combination(binding);
				if (!obs_key_combination_is_empty(combo))
					context->bindings->push_back(combo);
			}
			return true;
		},
		&context);

	return result;
}

bool ObsHotkeyAdapter::loadFromProfile() const
{
	if (hotkeyId_ == OBS_INVALID_HOTKEY_ID)
		return false;

	config_t *profileConfig = obs_frontend_get_profile_config();
	if (!profileConfig)
		return false;

	const char *json = config_get_string(profileConfig, kProfileHotkeySection, kHotkeyName);
	if (!json || !*json)
		return false;

	obs_data_t *data = obs_data_create_from_json(json);
	if (!data)
		return false;

	obs_data_array_t *array = obs_data_get_array(data, kProfileHotkeyBindingsKey);
	if (array) {
		obs_hotkey_load(hotkeyId_, array);
		obs_data_array_release(array);
	}

	obs_data_release(data);
	return true;
}

bool ObsHotkeyAdapter::loadFromLegacyFile() const
{
	if (hotkeyId_ == OBS_INVALID_HOTKEY_ID)
		return false;

	const auto path = QString::fromStdString(hotkeyPath());
	if (path.isEmpty())
		return false;

	QFile file(path);
	if (!file.open(QIODevice::ReadOnly))
		return false;

	obs_data_t *data = obs_data_create_from_json(file.readAll().constData());
	if (!data)
		return false;

	obs_data_array_t *array = obs_data_get_array(data, kHotkeyDataKey);
	if (array) {
		obs_hotkey_load(hotkeyId_, array);
		obs_data_array_release(array);
	}

	obs_data_release(data);
	return true;
}

void ObsHotkeyAdapter::load() const
{
	if (loadFromProfile())
		return;

	if (loadFromLegacyFile())
		save();
}
