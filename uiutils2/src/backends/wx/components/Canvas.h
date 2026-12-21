#pragma once
#include "../Element.h"

namespace simpleutils::gui::compose::wxbackend {

std::unique_ptr<Element> createCanvasElement(wxWindow* parent, NodeKind kind);

}  // namespace simpleutils::gui::compose::wxbackend
