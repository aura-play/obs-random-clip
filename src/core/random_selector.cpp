#include "core/random_selector.hpp"

#include <algorithm>

RandomSelector::RandomSelector() : rng_(std::random_device{}()) {}

const ClipCandidate *RandomSelector::select(const std::vector<ClipCandidate> &clips,
					    const std::vector<std::string> &recentHashes,
					    bool avoidRecentRepeats,
					    int recentLimit,
					    const std::vector<std::string> &failedHashes)
{
	if (clips.empty())
		return nullptr;

	std::vector<const ClipCandidate *> pool;
	pool.reserve(clips.size());

	const auto isFailed = [&failedHashes](const std::string &hash) {
		return std::find(failedHashes.begin(), failedHashes.end(), hash) != failedHashes.end();
	};

	std::vector<std::string> recentWindow;
	if (avoidRecentRepeats && recentLimit > 0) {
		const auto count = std::min<int>(recentLimit, static_cast<int>(recentHashes.size()));
		recentWindow.insert(recentWindow.end(), recentHashes.begin(), recentHashes.begin() + count);
	}

	for (const auto &clip : clips) {
		if (isFailed(clip.identityHash))
			continue;
		if (avoidRecentRepeats &&
		    std::find(recentWindow.begin(), recentWindow.end(), clip.identityHash) != recentWindow.end())
			continue;
		pool.push_back(&clip);
	}

	if (pool.empty()) {
		for (const auto &clip : clips) {
			if (!isFailed(clip.identityHash))
				pool.push_back(&clip);
		}
	}

	if (pool.empty())
		return nullptr;

	std::uniform_int_distribution<std::size_t> distribution(0, pool.size() - 1);
	return pool[distribution(rng_)];
}
