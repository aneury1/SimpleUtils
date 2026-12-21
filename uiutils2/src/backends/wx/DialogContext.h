#pragma once
#include "WxCommon.h"

namespace simpleutils::gui::compose::wxbackend {

std::vector<wxDialog*>& dialogStack();
wxWindow* modalParent();

}  // namespace simpleutils::gui::compose::wxbackend
