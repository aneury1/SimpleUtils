#include "simpleutils/fileUtils.h"

#include <algorithm>
#include <cerrno>
#include <fstream>
#include <stdexcept>
#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#else
#include <fcntl.h>
#include <unistd.h>
#endif

namespace simpleutils {
void writeFile(const std::filesystem::path& path, std::string_view data) {
  std::ofstream out(path, std::ios::binary | std::ios::trunc);
  if (!out) throw std::runtime_error("Cannot open file: " + PathToUtf8(path));
  out.write(data.data(), static_cast<std::streamsize>(data.size()));
  out.close();
  if (!out) throw std::runtime_error("Cannot write file: " + PathToUtf8(path));
}

namespace {
bool writeExclusive(const std::filesystem::path& path, std::string_view data) {
#ifdef _WIN32
  auto fd = CreateFileW(path.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_NEW, FILE_ATTRIBUTE_NORMAL,
                        nullptr);
  if (fd == INVALID_HANDLE_VALUE)
    throw std::runtime_error("Cannot create temporary file: " + PathToUtf8(path));
  while (!data.empty()) {
    DWORD written = 0;
    const auto count = static_cast<DWORD>(std::min<std::size_t>(data.size(), 1048576));
    if (!::WriteFile(fd, data.data(), count, &written, nullptr) || !written) break;
    data.remove_prefix(written);
  }
  const bool flushed = data.empty() && FlushFileBuffers(fd);
  return CloseHandle(fd) && flushed;
#else
  const int fd = ::open(path.c_str(), O_WRONLY | O_CREAT | O_EXCL, 0600);
  if (fd < 0) throw std::runtime_error("Cannot create temporary file: " + PathToUtf8(path));
  while (!data.empty()) {
    const auto written = ::write(fd, data.data(), std::min<std::size_t>(data.size(), 1048576));
    if (written < 0 && errno == EINTR) continue;
    if (written <= 0) break;
    data.remove_prefix(static_cast<std::size_t>(written));
  }
  const bool flushed = data.empty() && ::fsync(fd) == 0;
  return ::close(fd) == 0 && flushed;
#endif
}
}  // namespace

void writeFileAtomic(const std::filesystem::path& path, std::string_view data) {
  auto tmp = path;
  tmp += ".tmp";
  const bool saved = writeExclusive(tmp, data);
  try {
    if (!saved) throw std::runtime_error("Cannot flush temporary file: " + PathToUtf8(tmp));
    std::filesystem::rename(tmp, path);
  } catch (...) {
    std::error_code ignored;
    std::filesystem::remove(tmp, ignored);
    throw;
  }
}
}  // namespace simpleutils

#include <cstdlib>
namespace simpleutils {
std::optional<std::filesystem::path> environmentPath(const char* name) {
  if (!name || !*name) throw std::invalid_argument("Missing environment variable name");
#ifdef _WIN32
  const auto* value =
      _wgetenv(std::wstring(name, name + std::char_traits<char>::length(name)).c_str());
  if (!value) return std::nullopt;
  std::filesystem::path path(value);
#else
  const auto* value = std::getenv(name);
  if (!value) return std::nullopt;
  auto path = PathFromUtf8(value);
#endif
  if (path.empty()) throw std::invalid_argument(std::string("Empty path in ") + name);
  return path;
}
}  // namespace simpleutils
