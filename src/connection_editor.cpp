#include "connection_editor.hpp"

#include <cstdio>

#ifdef _WIN32
#include <atomic>
#include <cerrno>
#include <fcntl.h>
#include <io.h>
#include <sys/stat.h>
#include <windows.h>
#else
#include <cstdlib>
#include <sys/stat.h>
#include <unistd.h>
#endif

bool ConnectionEditor::write_file(const std::string& data) {
#ifdef _WIN32
  static std::atomic<unsigned int> sequence{0};
  const std::string prefix = path_ + ".tmp." + std::to_string(GetCurrentProcessId()) + ".";
  std::string temp;
  int fd = -1;
  for (int attempt = 0; attempt < 100; ++attempt) {
    temp = prefix + std::to_string(sequence++);
    fd = _open(temp.c_str(), _O_WRONLY | _O_CREAT | _O_EXCL | _O_BINARY | _O_NOINHERIT,
               _S_IREAD | _S_IWRITE);
    if (fd >= 0 || errno != EEXIST) break;
  }
#else
  std::string temp = path_ + ".tmp.XXXXXX";
  int fd = mkstemp(temp.data());
#endif
  if (fd < 0) {
    error_ = "Could not create temporary configuration file.";
    return false;
  }

#ifdef _WIN32
  FILE* file = _fdopen(fd, "wb");
#else
  struct stat existing;
  if (stat(path_.c_str(), &existing) == 0 && fchmod(fd, existing.st_mode & 0777) != 0) {
    close(fd);
    std::remove(temp.c_str());
    error_ = "Could not set configuration permissions.";
    return false;
  }
  FILE* file = fdopen(fd, "wb");
#endif
  if (!file) {
#ifdef _WIN32
    _close(fd);
#else
    close(fd);
#endif
    std::remove(temp.c_str());
    error_ = "Could not open temporary file.";
    return false;
  }

  bool ok = std::fwrite(data.data(), 1, data.size(), file) == data.size();
  if (std::fclose(file) != 0) ok = false;
#ifdef _WIN32
  ok = ok && MoveFileExA(temp.c_str(), path_.c_str(), MOVEFILE_REPLACE_EXISTING);
#else
  ok = ok && std::rename(temp.c_str(), path_.c_str()) == 0;
#endif
  if (!ok) {
    std::remove(temp.c_str());
    error_ = "Could not write configuration file.";
  }
  return ok;
}
