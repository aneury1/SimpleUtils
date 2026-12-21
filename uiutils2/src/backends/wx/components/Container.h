#pragma once
#include "../Element.h"

namespace simpleutils::gui::compose::wxbackend {

std::unique_ptr<Element> createContainerElement(wxWindow* parent, NodeKind kind,
                                                bool root, bool rootScroll);

}  // namespace simpleutils::gui::compose::wxbackend
