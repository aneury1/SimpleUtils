#pragma once
#include "WxCommon.h"

namespace simpleutils::gui::compose::wxbackend {

void bindPassiveCardPointer(wxWindow* window);

/// Base for the reconciler's typed elements. The wxWindow ownership stays with
/// the wx parent; Element only destroys its outer window when it is removed.
class Element {
 public:
  explicit Element(NodeKind kind) : kind(kind) {}
  virtual ~Element() = default;
  Element(const Element&) = delete;
  Element& operator=(const Element&) = delete;

  void update(const Node& node, const Theme& theme,
              const wxColour& inheritedBackground, bool parentEnabled) {
    key = node.key;
    enabled = parentEnabled && node.modifier.isEnabled;
    apply(node, theme, inheritedBackground);
  }

  virtual wxWindow* outerWindow() = 0;
  virtual wxWindow* contentWindow() { return outerWindow(); }
  virtual bool isContainer() const { return false; }
  virtual void apply(const Node& node, const Theme& theme,
                     const wxColour& inheritedBackground) = 0;

  NodeKind kind;
  std::string key;
  bool enabled = true;
};

class Canvas : public wxControl {
 public:
  explicit Canvas(wxWindow* parent)
      : wxControl(parent, wxID_ANY, wxDefaultPosition, wxDefaultSize,
                  wxBORDER_NONE | wxWANTS_CHARS) {
    SetBackgroundStyle(wxBG_STYLE_PAINT);
  }

  bool AcceptsFocus() const override { return false; }

 protected:
  bool enabled_ = true;
};

template <class Control>
class LeafElement final : public Element {
 public:
  LeafElement(wxWindow* parent, NodeKind kind)
      : Element(kind), control_(new Control(parent)) {
    // Labels, badges, images and other passive leaves are part of the
    // card's click surface. Buttons, fields, tables, tabs and drawing
    // controls keep their own event handling.
    switch (kind) {
      case NodeKind::Text:
      case NodeKind::Badge:
      case NodeKind::Alert:
      case NodeKind::Divider:
      case NodeKind::Spacer:
      case NodeKind::ProgressBar:
      case NodeKind::Image:
        bindPassiveCardPointer(control_);
        break;
      default:
        break;
    }
  }
  ~LeafElement() override {
    if (control_) {
      wxWindow* window = control_;
      control_ = nullptr;
      if (!window->IsBeingDeleted())
        window->Destroy();
    }
  }

  wxWindow* outerWindow() override { return control_; }
  void apply(const Node& node, const Theme& theme,
             const wxColour& inheritedBackground) override {
    control_->apply(node, theme, inheritedBackground, enabled);
  }

 private:
  Control* control_ = nullptr;
};

std::unique_ptr<Element> createElement(wxWindow* parent, NodeKind kind,
                                       bool root, bool rootScroll = true);

}  // namespace simpleutils::gui::compose::wxbackend
