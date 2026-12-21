#pragma once
#include <chrono>
#include <memory>

namespace simpleutils::gui::compose::detail {

/// Internal scheduling interface shared by the pure C++ state and GUI driver.
class TickSource {
 public:
  virtual ~TickSource() = default;
  virtual bool active() const noexcept = 0;
  virtual std::chrono::milliseconds interval() const noexcept = 0;
  virtual void tick() = 0;
};
using TickSourcePtr = std::shared_ptr<TickSource>;

}  // namespace simpleutils::gui::compose::detail
