#pragma once
#include <compose/Export.hpp>
#include <string>

namespace simpleutils::gui::compose {

/// Blocking progress window for long-running operations.
class ST_COMPOSE_API ProgressDialog {
 public:
  ProgressDialog(const std::string& title, const std::string& message,
                 int maximum = 100, bool abortable = false);
  ~ProgressDialog();
  ProgressDialog(const ProgressDialog&) = delete;
  ProgressDialog& operator=(const ProgressDialog&) = delete;
  bool update(int value, const std::string& message = {});
  bool pulse(const std::string& message = {});
  bool cancelled() const;

 private:
  struct Impl;
  Impl* impl_ = nullptr;
};

}  // namespace simpleutils::gui::compose
