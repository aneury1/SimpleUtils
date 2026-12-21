#pragma once
#include "../Element.h"

namespace simpleutils::gui::compose::wxbackend {

void resolveCardStyle(const Node& node, const Theme& theme,
                      const wxColour& inheritedBackground, bool enabled,
                      wxColour& fill, wxColour& border, int& borderWidth,
                      int& radius, EdgeInsets& padding, Theme& childTheme);
std::unique_ptr<Element> createCardElement(wxWindow* parent, bool root,
                                           bool rootScroll);

}  // namespace simpleutils::gui::compose::wxbackend
