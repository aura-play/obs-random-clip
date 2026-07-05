#include "storage/config_store.hpp"

#include <obs-module.h>
#include <util/bmem.h>

#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QJsonDocument>
#include <QJsonObject>
#include <QUuid>

namespace {
constexpr int kCurrentSchemaVersion = 1;
}

AuraConfig ConfigStore::load() const
{
	AuraConfig config;
	config.installationId = ensureInstallationId(config.installationId);

	const auto path = QString::fromStdString(configPath());
	if (path.isEmpty())
		return config;

	QFile file(path);
	if (!file.open(QIODevice::ReadOnly))
		return config;

	const auto document = QJsonDocument::fromJson(file.readAll());
	if (!document.isObject())
		return config;

	const auto object = document.object();
	config.schemaVersion = object.value("schemaVersion").toInt(kCurrentSchemaVersion);
	config.clipFolder = object.value("clipFolder").toString().toStdString();
	config.scenePlacement = scenePlacementFromString(object.value("scenePlacement").toString().toStdString());
	config.videoScaling = videoScalingFromString(object.value("videoScaling").toString().toStdString());
	config.avoidRecentRepeats = object.value("avoidRecentRepeats").toBool(true);
	config.recentLimit = normalizeRecentLimit(object.value("recentLimit").toInt(3));
	config.customPlacementFallback = object.value("customPlacementFallback").toBool(false);
	config.afterPlayback = afterPlaybackFromString(object.value("afterPlayback").toString().toStdString());
	config.restartOnTrigger = object.value("restartOnTrigger").toBool(true);
	config.diagnosticsEnabled = object.value("diagnosticsEnabled").toBool(false);
	config.installationId = ensureInstallationId(object.value("installationId").toString().toStdString());
	return config;
}

bool ConfigStore::save(const AuraConfig &config) const
{
	const auto path = QString::fromStdString(configPath());
	if (path.isEmpty())
		return false;

	const QFileInfo info(path);
	QDir().mkpath(info.absolutePath());

	QJsonObject object;
	object.insert("schemaVersion", kCurrentSchemaVersion);
	object.insert("clipFolder", QString::fromStdString(config.clipFolder));
	object.insert("scenePlacement", QString::fromStdString(toString(config.scenePlacement)));
	object.insert("videoScaling", QString::fromStdString(toString(config.videoScaling)));
	object.insert("avoidRecentRepeats", config.avoidRecentRepeats);
	object.insert("recentLimit", normalizeRecentLimit(config.recentLimit));
	object.insert("customPlacementFallback", config.customPlacementFallback);
	object.insert("afterPlayback", QString::fromStdString(toString(config.afterPlayback)));
	object.insert("restartOnTrigger", config.restartOnTrigger);
	object.insert("diagnosticsEnabled", config.diagnosticsEnabled);
	object.insert("installationId", QString::fromStdString(ensureInstallationId(config.installationId)));

	QFile file(path);
	if (!file.open(QIODevice::WriteOnly | QIODevice::Truncate))
		return false;

	file.write(QJsonDocument(object).toJson(QJsonDocument::Indented));
	return true;
}

std::string ConfigStore::configPath()
{
	char *path = obs_module_config_path("config.json");
	if (!path)
		return {};

	std::string result(path);
	bfree(path);
	return result;
}

std::string ConfigStore::ensureInstallationId(const std::string &value)
{
	if (!value.empty())
		return value;

	return QUuid::createUuid().toString(QUuid::WithoutBraces).toStdString();
}
