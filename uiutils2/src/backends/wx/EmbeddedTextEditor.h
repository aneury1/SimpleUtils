#pragma once
#include "WxCommon.h"

namespace simpleutils::gui::compose::wxbackend {

// The surrounding Compose control paints the focus ring. Keep the native
// editor for keyboard focus, selection, clipboard and input methods.
class EmbeddedTextEditor final : public wxTextCtrl {
 public:
  explicit EmbeddedTextEditor(wxWindow* parent, long style = 0)
      : wxTextCtrl(parent, wxID_ANY, wxEmptyString, wxDefaultPosition,
                   wxDefaultSize, wxBORDER_NONE | style) {
#ifdef __WXGTK3__
    // GTK themes can draw an inset shadow even with wxBORDER_NONE.
    GTKApplyCssStyle("* { border: none; box-shadow: none; outline: none; }");
#endif
  }
};

}  // namespace simpleutils::gui::compose::wxbackend
