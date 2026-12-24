#pragma once
#include <curl/curl.h>

#include <memory>
#include <stdexcept>
#include <string_view>

#include "simpleutils/CurlOptions.h"
#include "simpleutils/CurlResponse.h"

namespace simpleutils::curl_detail {
void check(CURLcode code);
void singleLine(std::string_view value);
class List {
 public:
  void append(const std::string& line);
  curl_slist* get() const { return list_.get(); }

 private:
  std::unique_ptr<curl_slist, decltype(&curl_slist_free_all)> list_{nullptr, curl_slist_free_all};
};

class Transfer {
 public:
  Transfer(const CurlOptions& options, const std::string& url, const char* protocols, long mask);
  Transfer(const Transfer&) = delete;
  Transfer& operator=(const Transfer&) = delete;
  template <class T>
  void set(CURLoption option, T value) {
    check(curl_easy_setopt(handle_.get(), option, value));
  }
  List headers, recipients;
  curl_mimepart* part(const std::string& data, const std::string& type,
                      const std::string& filename = {});
  CurlResponse perform(bool http = false);

 private:
  static size_t receive(char* data, size_t size, size_t count, void* context) noexcept;
  static size_t header(char* data, size_t size, size_t count, void* context) noexcept;
  CurlResponse response_;
  std::size_t limit_, headerBytes_ = 0;
  bool overflow_ = false;
  std::unique_ptr<CURL, decltype(&curl_easy_cleanup)> handle_{nullptr, curl_easy_cleanup};
  std::unique_ptr<curl_mime, decltype(&curl_mime_free)> mime_{nullptr, curl_mime_free};
};
}  // namespace simpleutils::curl_detail
