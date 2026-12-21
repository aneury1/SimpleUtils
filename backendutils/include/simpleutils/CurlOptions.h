#pragma once
#include <chrono>
#include <cstddef>
#include <string>

namespace simpleutils {
struct CurlOptions {
  std::chrono::milliseconds connectTimeout{6000};
  std::chrono::milliseconds requestTimeout{30000};
  std::size_t maxResponseSize = 16 * 1024 * 1024;
  std::string caBundle;  // Empty selects libcurl's default trust store.
  std::string userAgent;
  // HTTP only. Mail always requires verified TLS.
  bool allowHttp = false;
  bool followRedirects = false;
};
}  // namespace simpleutils
