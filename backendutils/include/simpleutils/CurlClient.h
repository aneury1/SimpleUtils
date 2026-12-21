#pragma once
#include "CurlOptions.h"
#include "CurlResponse.h"
#include "HttpRequest.h"

namespace simpleutils {
// Each call performs one synchronous transfer. No application-level retries.
class CurlClient {
 public:
  explicit CurlClient(CurlOptions options = {}) : options_(std::move(options)) {}
  CurlResponse execute(const HttpRequest& request) const;
  CurlResponse get(std::string url, HttpHeaders headers = {}) const;
  CurlResponse post(std::string url, std::string body, HttpHeaders headers = {}) const;
  CurlResponse put(std::string url, std::string body, HttpHeaders headers = {}) const;
  CurlResponse patch(std::string url, std::string body, HttpHeaders headers = {}) const;
  CurlResponse remove(std::string url, HttpHeaders headers = {}) const;
  CurlResponse upload(std::string url, std::vector<HttpPart> parts, HttpHeaders headers = {}) const;

 private:
  CurlOptions options_;
};
}  // namespace simpleutils
