#pragma once
#include <compose/Modifier.h>
#include <vector>

namespace simpleutils::gui::compose {

class Composer;

/// Composer capability. Constructed only as part of Composer.
class ST_COMPOSE_API TableComponent {
  friend class Composer;
  TableComponent() = default;

 protected:
  ~TableComponent() = default;

 public:
  void Table(
      const std::vector<std::string>& headers,
      const std::vector<std::vector<std::string>>& rows, Modifier modifier = {},
      int selectedRow = -1, std::function<void(int)> onRowSelected = {},
      bool multiSelect = false, const std::vector<int>& selectedRows = {},
      std::function<void(const std::vector<int>&)> onSelectionChanged = {},
      std::function<void(int)> onRowActivated = {});
};

}  // namespace simpleutils::gui::compose
