#pragma once
#include <compose/Export.hpp>
#include <string>

namespace simpleutils::gui::compose {

class ST_COMPOSE_API ProcessLock {
 public:
  explicit ProcessLock(const std::string& name);
  ~ProcessLock();
  ProcessLock(const ProcessLock&) = delete;
  ProcessLock& operator=(const ProcessLock&) = delete;
  bool alreadyRunning() const;

 private:
  struct Impl;
  Impl* impl_ = nullptr;
};

}  // namespace simpleutils::gui::compose
