#pragma once
#include <utility>

#include "httpUtils.h"

namespace simpleutils {
enum class HttpMethod { Get, Post, Put, Patch, Delete };
struct HttpPart {
  std::string name, filename, data, contentType;
};
struct HttpRequest {
  std::string url;
  HttpMethod method = HttpMethod::Get;
  HttpHeaders headers;
  std::string body;
  std::vector<HttpPart> multipart;

  void setBearer(const std::string& token) { headers["Authorization"] = "Bearer " + token; }
  void addFile(std::string field, std::string filename, std::string data,
               std::string type = "application/octet-stream") {
    multipart.push_back({std::move(field), std::move(filename), std::move(data), std::move(type)});
  }
  void addField(std::string field, std::string value) {
    multipart.push_back({std::move(field), {}, std::move(value), {}});
  }
};
}  // namespace simpleutils
