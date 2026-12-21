#pragma once
#include "../Element.h"

namespace simpleutils::gui::compose::wxbackend {

std::unique_ptr<Element> createChoiceElement(wxWindow* parent, NodeKind kind);

}  // namespace simpleutils::gui::compose::wxbackend
