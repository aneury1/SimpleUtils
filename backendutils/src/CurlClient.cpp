#include "simpleutils/CurlClient.h"

#include "CurlTransfer.hpp"
#include "simpleutils/stringUtils.h"

namespace simpleutils {
CurlResponse CurlClient::execute(const HttpRequest& request) const {
  using namespace curl_detail;
  const auto url = parseHttpUrl(request.url);
  if (!options_.allowHttp && url.scheme != "https") throw std::invalid_argument("HTTPS required");
  if (request.method == HttpMethod::Get && (!request.body.empty() || !request.multipart.empty()))
    throw std::invalid_argument("GET cannot contain a body");
  if (!request.body.empty() && !request.multipart.empty())
    throw std::invalid_argument("Choose a raw body or multipart form");
  validateHttpHeaders(request.headers);
  Transfer transfer(options_, request.url, options_.allowHttp ? "http,https" : "https",
                    options_.allowHttp ? CURLPROTO_HTTP | CURLPROTO_HTTPS : CURLPROTO_HTTPS);
  if (options_.followRedirects) {
    // libcurl forwards arbitrary application headers on redirects. Avoid leaking secrets.
    if (!request.headers.empty() || request.method != HttpMethod::Get)
      throw std::invalid_argument("Redirects require GET without custom headers");
    transfer.set(CURLOPT_FOLLOWLOCATION, 1L);
    transfer.set(CURLOPT_MAXREDIRS, 5L);
#if LIBCURL_VERSION_NUM >= 0x075500
    transfer.set(CURLOPT_REDIR_PROTOCOLS_STR, "https");
#else
    transfer.set(CURLOPT_REDIR_PROTOCOLS, static_cast<long>(CURLPROTO_HTTPS));
#endif
  }
  for (const auto& field : request.headers) {
    if (url.scheme == "http" &&
        (toLower(field.first) == "authorization" || toLower(field.first) == "cookie"))
      throw std::invalid_argument("Credentials require HTTPS");
    transfer.headers.append(field.first + (field.second.empty() ? ":" : ": " + field.second));
  }
  if (!request.multipart.empty()) {
    for (const auto& item : request.multipart) {
      singleLine(item.name);
      if (item.name.empty() || item.name.find_first_of("\"\\") != item.name.npos)
        throw std::invalid_argument("Invalid form field name");
      auto* part = transfer.part(item.data, item.contentType, item.filename);
      check(curl_mime_name(part, item.name.c_str()));
    }
  } else if (request.method != HttpMethod::Get &&
             (request.method != HttpMethod::Delete || !request.body.empty())) {
    transfer.set(CURLOPT_POSTFIELDSIZE_LARGE, static_cast<curl_off_t>(request.body.size()));
    transfer.set(CURLOPT_POSTFIELDS, request.body.c_str());
  }
  switch (request.method) {
    case HttpMethod::Get:
    case HttpMethod::Post:
      break;
    case HttpMethod::Put:
      transfer.set(CURLOPT_CUSTOMREQUEST, "PUT");
      break;
    case HttpMethod::Patch:
      transfer.set(CURLOPT_CUSTOMREQUEST, "PATCH");
      break;
    case HttpMethod::Delete:
      transfer.set(CURLOPT_CUSTOMREQUEST, "DELETE");
      break;
    default:
      throw std::invalid_argument("Invalid HTTP method");
  }
  return transfer.perform(true);
}

CurlResponse CurlClient::get(std::string url, HttpHeaders headers) const {
  return execute({std::move(url), HttpMethod::Get, std::move(headers), {}, {}});
}
CurlResponse CurlClient::post(std::string url, std::string body, HttpHeaders headers) const {
  return execute({std::move(url), HttpMethod::Post, std::move(headers), std::move(body), {}});
}
CurlResponse CurlClient::put(std::string url, std::string body, HttpHeaders headers) const {
  return execute({std::move(url), HttpMethod::Put, std::move(headers), std::move(body), {}});
}
CurlResponse CurlClient::patch(std::string url, std::string body, HttpHeaders headers) const {
  return execute({std::move(url), HttpMethod::Patch, std::move(headers), std::move(body), {}});
}
CurlResponse CurlClient::remove(std::string url, HttpHeaders headers) const {
  return execute({std::move(url), HttpMethod::Delete, std::move(headers), {}, {}});
}
CurlResponse CurlClient::upload(std::string url, std::vector<HttpPart> parts,
                                HttpHeaders headers) const {
  if (parts.empty()) throw std::invalid_argument("Missing form parts");
  return execute({std::move(url), HttpMethod::Post, std::move(headers), {}, std::move(parts)});
}
}  // namespace simpleutils
