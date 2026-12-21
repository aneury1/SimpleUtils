#include "CurlTransfer.hpp"

#include <algorithm>
#include <climits>

#include "simpleutils/stringUtils.h"

namespace simpleutils::curl_detail {
namespace {
struct Runtime {
  Runtime() { check(curl_global_init(CURL_GLOBAL_DEFAULT)); }
  ~Runtime() { curl_global_cleanup(); }
};
long timeout(std::chrono::milliseconds value) {
  if (value.count() <= 0 || value.count() > LONG_MAX)
    throw std::invalid_argument("Invalid transfer timeout");
  return static_cast<long>(value.count());
}
}  // namespace
void check(CURLcode code) {
  if (code != CURLE_OK) throw std::runtime_error(curl_easy_strerror(code));
}
void singleLine(std::string_view value) {
  if (std::any_of(value.begin(), value.end(), [](unsigned char c) { return c < 32 || c == 127; }))
    throw std::invalid_argument("Control character in transfer parameter");
}
void List::append(const std::string& line) {
  singleLine(line);
  auto* result = curl_slist_append(list_.get(), line.c_str());
  if (!result) throw std::bad_alloc();
  list_.release();
  list_.reset(result);
}

Transfer::Transfer(const CurlOptions& options, const std::string& url, const char* protocols,
                   long mask)
    : limit_(options.maxResponseSize) {
  static const Runtime runtime;
  singleLine(url);
  singleLine(options.caBundle);
  singleLine(options.userAgent);
  handle_.reset(curl_easy_init());
  if (!handle_) throw std::runtime_error("Cannot initialize libcurl");
#if LIBCURL_VERSION_NUM >= 0x075500
  (void)mask;
  set(CURLOPT_PROTOCOLS_STR, protocols);
#else
  (void)protocols;
  set(CURLOPT_PROTOCOLS, mask);
#endif
  set(CURLOPT_URL, url.c_str());
  set(CURLOPT_NOSIGNAL, 1L);
  set(CURLOPT_CONNECTTIMEOUT_MS, timeout(options.connectTimeout));
  set(CURLOPT_TIMEOUT_MS, timeout(options.requestTimeout));
  set(CURLOPT_SSLVERSION, static_cast<long>(CURL_SSLVERSION_TLSv1_2));
  set(CURLOPT_SSL_VERIFYPEER, 1L);
  set(CURLOPT_SSL_VERIFYHOST, 2L);
  if (!options.caBundle.empty()) set(CURLOPT_CAINFO, options.caBundle.c_str());
  if (!options.userAgent.empty()) set(CURLOPT_USERAGENT, options.userAgent.c_str());
  set(CURLOPT_WRITEFUNCTION, &Transfer::receive);
  set(CURLOPT_WRITEDATA, this);
}

size_t Transfer::receive(char* data, size_t size, size_t count, void* context) noexcept {
  auto& t = *static_cast<Transfer*>(context);
  auto& body = t.response_.body;
  if (!size || count > (t.limit_ - body.size()) / size) {
    t.overflow_ = true;
    return 0;
  }
  try {
    body.append(data, size * count);
    return size * count;
  } catch (...) {
    return 0;
  }
}
size_t Transfer::header(char* data, size_t size, size_t count, void* context) noexcept {
  auto& t = *static_cast<Transfer*>(context);
  if (!size || count > (128 * 1024 - t.headerBytes_) / size) {
    t.overflow_ = true;
    return 0;
  }
  try {
    const std::string_view line(data, size * count);
    t.headerBytes_ += line.size();
    auto& headers = t.response_.headers;
    const auto colon = line.find(':');
    if (startsWith(line, "HTTP/"))
      headers.clear();
    else if (colon != line.npos)
      headers.emplace(toLower(line.substr(0, colon)), trim(line.substr(colon + 1)));
    return line.size();
  } catch (...) {
    return 0;
  }
}

curl_mimepart* Transfer::part(const std::string& data, const std::string& type,
                              const std::string& filename) {
  singleLine(filename);
  singleLine(type);
  if (filename.find_first_of("\"\\") != filename.npos)
    throw std::invalid_argument("Invalid MIME filename");
  if (!mime_) mime_.reset(curl_mime_init(handle_.get()));
  if (!mime_) throw std::bad_alloc();
  auto* part = curl_mime_addpart(mime_.get());
  if (!part) throw std::bad_alloc();
  check(curl_mime_data(part, data.c_str(), data.size()));
  if (!type.empty()) check(curl_mime_type(part, type.c_str()));
  if (!filename.empty()) check(curl_mime_filename(part, filename.c_str()));
  return part;
}
CurlResponse Transfer::perform(bool http) {
  if (http) {
    set(CURLOPT_HEADERFUNCTION, &Transfer::header);
    set(CURLOPT_HEADERDATA, this);
  }
  if (headers.get()) set(CURLOPT_HTTPHEADER, headers.get());
  if (mime_) set(CURLOPT_MIMEPOST, mime_.get());
  const auto code = curl_easy_perform(handle_.get());
  check(curl_easy_getinfo(handle_.get(), CURLINFO_RESPONSE_CODE, &response_.status));
  if (code != CURLE_OK)
    response_.transportError =
        overflow_ ? "Response exceeds configured limit" : curl_easy_strerror(code);
  return std::move(response_);
}
}  // namespace simpleutils::curl_detail
