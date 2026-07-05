#pragma once

#include "core/clip_scanner.hpp"

#include <random>
#include <string>
#include <vector>

class RandomSelector {
public:
	RandomSelector();

	const ClipCandidate *select(const std::vector<ClipCandidate> &clips,
				    const std::vector<std::string> &recentHashes,
				    bool avoidRecentRepeats,
				    int recentLimit,
				    const std::vector<std::string> &failedHashes = {});

private:
	std::mt19937 rng_;
};
