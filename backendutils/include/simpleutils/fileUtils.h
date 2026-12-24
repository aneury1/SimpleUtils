#pragma once

#include <filesystem>
#include <optional>
#include <string>
#include <string_view>

namespace simpleutils {
inline std::string PathToUtf8(const std::filesystem::path& path) {
  const auto utf8 = path.u8string();
  return {utf8.begin(), utf8.end()};
}

inline std::filesystem::path PathFromUtf8(std::string_view utf8) {
#if defined(__cpp_char8_t)
  return std::filesystem::path(std::u8string(utf8.begin(), utf8.end()));
#else
  return std::filesystem::u8path(utf8.begin(), utf8.end());
#endif
}

std::optional<std::filesystem::path> environmentPath(const char* name);

// Native paths preserve wide filenames on Windows.
void writeFile(const std::filesystem::path& path, std::string_view data);
// Exclusively create path.tmp beside the destination, flush, then replace it.
// A pre-existing temporary file is never overwritten or removed.
void writeFileAtomic(const std::filesystem::path& path, std::string_view data);
}  // namespace simpleutils
