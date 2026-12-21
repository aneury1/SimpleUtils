#include <compose/Composer.h>

namespace simpleutils::gui::compose {

void TableComponent::Table(
    const std::vector<std::string>& headers,
    const std::vector<std::vector<std::string>>& rows, Modifier modifier,
    int selectedRow, std::function<void(int)> onRowSelected, bool multiSelect,
    const std::vector<int>& selectedRows,
    std::function<void(const std::vector<int>&)> onSelectionChanged,
    std::function<void(int)> onRowActivated) {
  auto& compose = static_cast<Composer&>(*this);
  Node node;
  node.kind = NodeKind::Table;
  node.headers = headers;
  node.rows = rows;
  node.selectedRow = selectedRow;
  node.multiSelect = multiSelect;
  node.selectedRows = selectedRows;
  node.onRowSelected = std::move(onRowSelected);
  node.onSelectionChanged = std::move(onSelectionChanged);
  node.onRowActivated = std::move(onRowActivated);
  node.modifier = std::move(modifier);
  compose.addNode(std::move(node));
}

}  // namespace simpleutils::gui::compose
