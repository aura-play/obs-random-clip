#pragma once

#include "core/aura_config.hpp"

#include <string>

class ConfigStore {
public:
	AuraConfig load() const;
	bool save(const AuraConfig &config) const;

private:
	static std::string configPath();
	static std::string ensureInstallationId(const std::string &value);
};
