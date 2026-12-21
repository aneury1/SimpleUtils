#pragma once
#include <wx/dcbuffer.h>
#include <wx/graphics.h>
#include <wx/listctrl.h>
#include <wx/scrolwin.h>
#include <wx/wx.h>
#include <memory>
#include <stdexcept>
#include <uiutils/desktop/Desktop.hpp>
namespace simpleutils::gui::desktop {
long flags(Options);
inline wxString toNative(const String& s) {
  return wxString::FromUTF8(s.data(), s.size());
}
inline String utf8(const wxString& s) {
  return s.ToStdString(wxConvUTF8);
}
inline wxPoint point(Point p) {
  return {p.x, p.y};
}
inline Point pos(wxPoint p) {
  return {p.x, p.y};
}
inline wxSize extent(Size s) {
  return {s.x, s.y};
}
inline Size sizeOf(wxSize s) {
  return {s.x, s.y};
}
inline wxRect area(Rect r) {
  return {r.x, r.y, r.width, r.height};
}
inline Rect dimensions(wxRect r) {
  return {r.x, r.y, r.width, r.height};
}
inline wxColour ink(const Color& c) {
  return wxColour(toNative(c.value));
}
struct Bridge {
  template <class T>
  static T& ref(const Resource& a) {
    if (!a.data_)
      throw std::logic_error("Uninitialized GUI resource");
    return *static_cast<T*>(a.data_.get());
  }
  template <class T>
  static void store(Resource& a, T* ptr) {
    a.data_.reset(ptr);
  }
  template <class T>
  static void borrow(Resource& a, T* ptr) {
    a.data_ = std::shared_ptr<void>(ptr, [](void*) {});
  }
  static wxWindow* window(const Widget*);
  static Widget* view(wxWindow*);
  static void assign(Widget&, wxWindow*, bool borrowed = false);
  static wxSizer* layout(const Layout*);
  static void attach(Layout&, wxSizer*);
  static Layout* standard(wxSizer*);
  static wxDC& dc(const Surface&);
  static wxMenu* menu(const Menu&);
  static wxMenuBar* bar(const MenuBar&);
  static void install(Frame&, MenuBar*);
  static MenuBar* installed(Frame&);
};
template <class T>
T& resource(const Resource& asset) {
  return Bridge::ref<T>(asset);
}
inline wxWindow* win(const Widget* w) {
  return Bridge::window(w);
}
template <class T>
T& control(const Widget* w) {
  return dynamic_cast<T&>(*win(w));
}
inline wxFont nativeFont(const Font& f) {
  return resource<wxFont>(f);
}
inline wxBitmap nativeBitmap(const Bitmap& b) {
  return resource<wxBitmap>(b);
}
}  // namespace simpleutils::gui::desktop
