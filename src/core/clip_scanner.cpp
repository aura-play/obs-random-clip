#include "core/clip_scanner.hpp"

#include <algorithm>
#include <chrono>
#include <cctype>
#include <filesystem>
#include <functional>
#include <sstream>

namespace fs = std::filesystem;

ClipScanResult ClipScanner::scan(const std::string &folder) const
{
	ClipScanResult result;
	if (folder.empty()) {
		result.error = makeAuraError(AuraErrorCode::NoFolderSelected);
		return result;
	}

	std::error_code ec;
	if (!fs::exists(folder, ec) || !fs::is_directory(folder, ec)) {
		result.error = makeAuraError(AuraErrorCode::FolderNotReadable);
		return result;
	}

	const auto now = std::chrono::duration_cast<std::chrono::seconds>(
				 std::chrono::system_clock::now().time_since_epoch())
				 .count();

	fs::directory_iterator it(folder, fs::directory_options::skip_permission_denied, ec);
	if (ec) {
		result.error = makeAuraError(AuraErrorCode::FolderNotReadable);
		return result;
	}

	for (const auto &entry : it) {
		if (entry.is_directory(ec) || ec) {
			ec.clear();
			continue;
		}

		if (!entry.is_regular_file(ec) || ec) {
			ec.clear();
			continue;
		}

		const auto path = entry.path();
		const auto extension = normalizeExtension(path.extension().string());
		if (!isSupportedExtension(extension))
			continue;

		ClipCandidate candidate;
		candidate.absolutePath = path.string();
		candidate.displayName = path.filename().string();
		candidate.identityHash = identityHashForPath(candidate.absolutePath);
		candidate.extension = extension;
		candidate.lastSeenAt = now;
		result.clips.push_back(std::move(candidate));
	}

	std::sort(result.clips.begin(), result.clips.end(), [](const auto &left, const auto &right) {
		return left.displayName < right.displayName;
	});

	if (result.clips.empty())
		result.error = makeAuraError(AuraErrorCode::NoVideoFilesFound);

	return result;
}

bool ClipScanner::isSupportedExtension(const std::string &extension)
{
	return extension == ".mp4" || extension == ".mov" || extension == ".webm" || extension == ".mkv";
}

std::string ClipScanner::normalizeExtension(std::string extension)
{
	std::transform(extension.begin(), extension.end(), extension.begin(), [](unsigned char ch) {
		return static_cast<char>(std::tolower(ch));
	});
	return extension;
}

std::string ClipScanner::identityHashForPath(const std::string &path)
{
	const auto hash = std::hash<std::string>{}(path);
	std::ostringstream stream;
	stream << std::hex << hash;
	return stream.str();
}
