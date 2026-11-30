#include "home_directory.hpp"

#include <cstdlib>

#ifndef _WIN32
#include <pwd.h>
#include <unistd.h>
#endif

std::optional<std::string> home_directory() {
	if (const char* home = std::getenv("HOME"); home && *home) {
		return std::string(home);
	}

#ifdef _WIN32
	if (const char* profile = std::getenv("USERPROFILE"); profile && *profile) {
		return std::string(profile);
	}

	const char* drive = std::getenv("HOMEDRIVE");
	const char* path = std::getenv("HOMEPATH");
	if (drive && *drive && path && *path) {
		return std::string(drive) + path;
	}
#else
	if (const auto* entry = getpwuid(getuid()); entry && entry->pw_dir && *entry->pw_dir) {
		return std::string(entry->pw_dir);
	}
#endif

	return std::nullopt;
}
