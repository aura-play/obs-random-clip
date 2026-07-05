#pragma once

#include <string>
#include <vector>

class RecentHistoryStore {
public:
	std::vector<std::string> loadRecentHashes() const;
	bool appendPlayedHash(const std::string &hash, int limit) const;

private:
	static std::string historyPath();
};
