#include "storage/recent_history_store.hpp"

#include <obs-module.h>
#include <util/bmem.h>

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonArray>
#include <QJsonDocument>

#include <algorithm>

std::vector<std::string> RecentHistoryStore::loadRecentHashes() const
{
	std::vector<std::string> hashes;
	const auto path = QString::fromStdString(historyPath());
	if (path.isEmpty())
		return hashes;

	QFile file(path);
	if (!file.open(QIODevice::ReadOnly))
		return hashes;

	const auto document = QJsonDocument::fromJson(file.readAll());
	if (!document.isArray())
		return hashes;

	for (const auto value : document.array()) {
		const auto hash = value.toString();
		if (!hash.isEmpty())
			hashes.push_back(hash.toStdString());
	}

	return hashes;
}

bool RecentHistoryStore::appendPlayedHash(const std::string &hash, int limit) const
{
	if (hash.empty())
		return false;

	auto hashes = loadRecentHashes();
	hashes.insert(hashes.begin(), hash);
	const auto maxSize = static_cast<std::size_t>(std::max(1, limit));
	if (hashes.size() > maxSize)
		hashes.resize(maxSize);

	const auto path = QString::fromStdString(historyPath());
	if (path.isEmpty())
		return false;

	const QFileInfo info(path);
	QDir().mkpath(info.absolutePath());

	QJsonArray array;
	for (const auto &item : hashes)
		array.append(QString::fromStdString(item));

	QFile file(path);
	if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate))
		return false;

	file.write(QJsonDocument(array).toJson(QJsonDocument::Indented));
	return true;
}

std::string RecentHistoryStore::historyPath()
{
	char *path = obs_module_config_path("recent-history.json");
	if (!path)
		return {};

	std::string result(path);
	bfree(path);
	return result;
}
