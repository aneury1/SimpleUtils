#pragma once
#include "../WxCommon.h"

namespace simpleutils::gui::compose::wxbackend {

void appendMenuItems(wxMenu* menu, const std::vector<MenuItem>& items);
void applyMenus(wxWindow* owner, const Node& rootNode);

}  // namespace simpleutils::gui::compose::wxbackend
