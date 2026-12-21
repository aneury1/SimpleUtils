#pragma once
#include <compose/Export.hpp>

namespace simpleutils::gui::compose {

class ST_COMPOSE_API WaitCursor {
 public:
  WaitCursor();
  ~WaitCursor();
  WaitCursor(const WaitCursor&) = delete;
  WaitCursor& operator=(const WaitCursor&) = delete;
};

}  // namespace simpleutils::gui::compose
