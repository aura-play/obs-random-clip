#pragma once

#include <obs.h>

#include <functional>
#include <string>

class ObsHotkeyAdapter {
public:
	using TriggerCallback = std::function<void()>;

	ObsHotkeyAdapter();
	~ObsHotkeyAdapter();

	bool registerHotkey(TriggerCallback callback);
	void unregisterHotkey();
	bool isRegistered() const;
	bool isConfigured() const;
	void save() const;

private:
	static void onHotkey(void *data, obs_hotkey_id id, obs_hotkey_t *hotkey, bool pressed);
	static std::string hotkeyPath();
	void load() const;

	obs_hotkey_id hotkeyId_ = OBS_INVALID_HOTKEY_ID;
	TriggerCallback triggerCallback_;
};
