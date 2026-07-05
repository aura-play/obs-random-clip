#pragma once

#include "core/aura_error.hpp"

#include <string>
#include <vector>

struct ClipCandidate {
	std::string absolutePath;
	std::string displayName;
	std::string identityHash;
	std::string extension;
	std::int64_t lastSeenAt = 0;
};

struct ClipScanResult {
	std::vector<ClipCandidate> clips;
	AuraError error;

	bool ok() const { return !error.hasError(); }
};

class ClipScanner {
public:
	ClipScanResult scan(const std::string &folder) const;

private:
	static bool isSupportedExtension(const std::string &extension);
	static std::string normalizeExtension(std::string extension);
	static std::string identityHashForPath(const std::string &path);
};
