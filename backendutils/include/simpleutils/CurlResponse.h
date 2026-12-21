#pragma once
#include <map>
#include <string>

namespace simpleutils {
struct CurlResponse {
  long status = 0;
  std::multimap<std::string, std::string> headers;  // Lowercase keys, repeated fields retained.
  std::string body;
  std::string transportError;  // A transport failure can leave a partial body.
  bool ok() const noexcept { return transportError.empty() && status >= 200 && status < 300; }
};
}  // namespace simpleutils
