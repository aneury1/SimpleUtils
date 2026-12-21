#pragma once
#include <compose/Export.hpp>
#include <string>

namespace simpleutils::gui::compose {

class ST_COMPOSE_API Preferences {
 public:
  explicit Preferences(const std::string& applicationName);
  ~Preferences();
  Preferences(const Preferences&) = delete;
  Preferences& operator=(const Preferences&) = delete;
  bool read(const std::string& key, std::string* value) const;
  bool read(const std::string& key, long* value) const;
  bool read(const std::string& key, bool* value) const;
  bool readBool(const std::string& key, bool fallback = false) const;
  bool write(const std::string& key, const std::string& value);
  bool write(const std::string& key, bool value);
  bool write(const std::string& key, long value);
  bool write(const std::string& key, int value) {
    return write(key, static_cast<long>(value));
  }
  void setPath(const std::string& path);
  bool flush();

 private:
  struct Impl;
  Impl* impl_ = nullptr;
};

}  // namespace simpleutils::gui::compose
