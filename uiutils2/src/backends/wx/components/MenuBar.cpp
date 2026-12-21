#include "MenuBar.h"
#include "../DialogContext.h"

namespace simpleutils::gui::compose::wxbackend {

namespace {
const Node* findMenuNode(const Node& node) {
  if (node.kind == NodeKind::MenuBar)
    return &node;
  for (const Node& child : node.children)
    if (const Node* found = findMenuNode(child))
      return found;
  return nullptr;
}

}  // namespace

void appendMenuItems(wxMenu* menu, const std::vector<MenuItem>& items) {
  for (const MenuItem& item : items) {
    if (item.separator) {
      menu->AppendSeparator();
      continue;
    }
    if (!item.children.empty()) {
      auto* submenu = new wxMenu();
      appendMenuItems(submenu, item.children);
      menu->AppendSubMenu(submenu, toWx(item.label));
      continue;
    }
    wxMenuItem* wxItem = menu->Append(wxID_ANY, toWx(item.label));
    const int id = wxItem->GetId();
    if (wxItem) {
      if (!item.enabled)
        wxItem->Enable(false);
      if (item.checked)
        wxItem->Check(true);
    }
    if (item.onSelect) {
      auto callback = item.onSelect;
      menu->Bind(
          wxEVT_MENU,
          [callback](wxCommandEvent&) {
            if (callback)
              callback();
          },
          id);
    }
  }
}

void applyMenus(wxWindow* owner, const Node& rootNode) {
  auto* frame = dynamic_cast<wxFrame*>(owner);
  if (!frame)
    return;
  const Node* menuNode = findMenuNode(rootNode);
  if (!menuNode) {
    if (frame->GetMenuBar())
      frame->SetMenuBar(nullptr);
    return;
  }
  auto* bar = new wxMenuBar();
  for (const MenuSpec& spec : menuNode->menus) {
    auto* menu = new wxMenu();
    appendMenuItems(menu, spec.items);
    bar->Append(menu, toWx(spec.title));
  }
  auto old = frame->GetMenuBar();
  frame->SetMenuBar(bar);
  delete old;
}

}  // namespace simpleutils::gui::compose::wxbackend
