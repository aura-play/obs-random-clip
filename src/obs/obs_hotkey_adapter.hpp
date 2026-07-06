#pragma once

#include <obs.h>

#include <chrono>
#include <functional>
#include <string>
#include <vector>

class ObsHotkeyAdapter {
public:
	using TriggerCallback = std::function<void()>;

	ObsHotkeyAdapter();
	~ObsHotkeyAdapter();

	bool registerHotkey(TriggerCallback callback);
	void unregisterHotkey();
	bool isRegistered() const;
	bool isConfigured() const;
	std::string displayText() const;
	bool setBinding(obs_key_combination_t binding) const;
	void clearBinding() const;
	void save() const;

private:
	static void onHotkey(void *data, obs_hotkey_id id, obs_hotkey_t *hotkey, bool pressed);
	static std::string hotkeyPath();
	static std::string keyCombinationText(obs_key_combination_t binding);
	bool shouldSuppressTrigger() const;
	std::vector<obs_key_combination_t> bindings() const;
	bool loadFromProfile() const;
	bool loadFromLegacyFile() const;
	void load() const;

	obs_hotkey_id hotkeyId_ = OBS_INVALID_HOTKEY_ID;
	TriggerCallback triggerCallback_;
	mutable std::chrono::steady_clock::time_point suppressTriggersUntil_{};
};
