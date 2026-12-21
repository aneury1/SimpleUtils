#include "Container.h"
#include "../CardSurface.h"
#include "Card.h"

namespace simpleutils::gui::compose::wxbackend {

namespace {
struct LayoutParams {
  int proportion = 0;
  int flags = 0;
};

bool expandsInColumn(NodeKind kind) {
  switch (kind) {
    case NodeKind::Column:
    case NodeKind::Row:
    case NodeKind::Card:
    case NodeKind::Container:
    case NodeKind::Scroll:
    case NodeKind::Text:
    case NodeKind::TextField:
    case NodeKind::IntegerField:
    case NodeKind::Drawing:
    case NodeKind::Choice:
    case NodeKind::Divider:
    case NodeKind::Alert:
    case NodeKind::ProgressBar:
    case NodeKind::Table:
    case NodeKind::Tabs:
      return true;
    default:
      return false;
  }
}

LayoutParams layoutParams(const Node& child, bool parentIsRow) {
  const Modifier& modifier = child.modifier;
  LayoutParams result;
  if (parentIsRow) {
    result.proportion = modifier.weightValue > 0 ? modifier.weightValue
                                                 : (modifier.fillWidth ? 1 : 0);
    if (modifier.fillHeight ||
        (modifier.weightValue > 0 &&
         (child.kind == NodeKind::Column || child.kind == NodeKind::Row ||
          child.kind == NodeKind::Card || child.kind == NodeKind::Container ||
          child.kind == NodeKind::Scroll || child.kind == NodeKind::Table)))
      result.flags |= wxEXPAND;
    else
      result.flags |= wxALIGN_CENTER_VERTICAL;
  } else {
    result.proportion = modifier.weightValue > 0 ? modifier.weightValue : 0;
    const bool expand = modifier.fillWidth ||
                        (modifier.widthPx <= 0 && expandsInColumn(child.kind));
    if (expand)
      result.flags |= wxEXPAND;
  }
  return result;
}

class ContainerElement final : public Element {
 public:
  ContainerElement(wxWindow* parent, NodeKind kind, bool root,
                   bool rootScroll = true)
      : Element(kind), root_(root) {
    if ((root_ && rootScroll) || kind == NodeKind::Scroll) {
      viewport_ = new wxScrolledWindow(
          parent, wxID_ANY, wxDefaultPosition, wxDefaultSize,
          wxBORDER_NONE | wxTAB_TRAVERSAL | wxVSCROLL);
      viewport_->SetScrollRate(0, 16);
      viewport_->SetBackgroundColour(*wxWHITE);
      panel_ = new StyledPanel(viewport_);
      auto* outerSizer = new wxBoxSizer(wxVERTICAL);
      outerSizer->Add(panel_, 1, wxEXPAND);
      viewport_->SetSizer(outerSizer);
      wxScrolledWindow* view = viewport_;
      viewport_->Bind(wxEVT_SIZE, [view](wxSizeEvent& event) {
        event.Skip();
        if (view) {
          view->Layout();
          view->FitInside();
        }
      });
    } else {
      panel_ = new StyledPanel(parent);
    }
    sizer_ = new wxBoxSizer(kind == NodeKind::Row ? wxHORIZONTAL : wxVERTICAL);
    panel_->setContentSizer(sizer_);
    panel_->SetSizer(sizer_);
  }

  ~ContainerElement() override {
    children_.clear();
    if (viewport_) {
      if (!viewport_->IsBeingDeleted())
        viewport_->Destroy();
    } else if (panel_ && !panel_->IsBeingDeleted()) {
      panel_->Destroy();
    }
    panel_ = nullptr;
    viewport_ = nullptr;
  }

  wxWindow* outerWindow() override {
    return viewport_ ? static_cast<wxWindow*>(viewport_) : panel_;
  }
  wxWindow* contentWindow() override { return panel_; }
  bool isContainer() const override { return true; }

  void apply(const Node& node, const Theme& theme,
             const wxColour& inheritedBackground) override {
    wxColour outer = inheritedBackground;
    wxColour fill =
        node.modifier.backgroundColor.empty()
            ? inheritedBackground
            : parseColor(node.modifier.backgroundColor, inheritedBackground);
    wxColour border = parseColor(theme.border.hex(), *wxLIGHT_GREY);
    int borderWidth = 0;
    int radius = std::max(0, node.modifier.radiusPx);
    EdgeInsets padding = node.modifier.paddingValue;
    Theme childTheme = theme;

    switch (kind) {
      case NodeKind::Card:
        resolveCardStyle(node, theme, inheritedBackground, enabled, fill,
                         border, borderWidth, radius, padding, childTheme);
        break;
      case NodeKind::Column:
      case NodeKind::Row:
      case NodeKind::Container:
      case NodeKind::Scroll:
        if (!node.modifier.borderColor.empty()) {
          border = parseColor(node.modifier.borderColor, border);
          borderWidth = node.modifier.borderWidthPx >= 0
                            ? node.modifier.borderWidthPx
                            : 1;
        } else if (node.modifier.borderWidthPx > 0) {
          borderWidth = node.modifier.borderWidthPx;
        }
        break;
      default:
        break;
    }

    if (root_) {
      outer = parseColor(theme.bodyBackground.hex(), *wxWHITE);
      if (node.modifier.backgroundColor.empty() && !viewport_)
        fill = outer;
      if (viewport_)
        viewport_->SetBackgroundColour(outer);
    } else if (viewport_) {
      viewport_->SetBackgroundColour(outer);
      viewport_->SetScrollRate(0, 16);
    }
    panel_->setStyle(outer, fill, border, borderWidth, radius);
    panel_->setCardInteraction(
        kind == NodeKind::Card, enabled, node.cardOptions.elevation,
        parseColor(theme.focusRing.hex(), border),
        parseColor(theme.cardShadow.hex(), *wxBLACK), node.onClick);
    const int shadowInset = panel_->shadowInset();
    padding.top += shadowInset;
    padding.right += shadowInset;
    padding.bottom += shadowInset;
    padding.left += shadowInset;
    contentPadding_ = padding;
    contentBorder_ = borderWidth;
    syncChildren(node, fill, childTheme);

    if (!root_) {
      if (viewport_) {
        addWindowConstraint(viewport_, node.modifier);
        viewport_->SetMinSize(wxSize(
            std::max(80, node.modifier.widthPx > 0 ? node.modifier.widthPx
                         : node.modifier.minWidthPx > 0
                             ? node.modifier.minWidthPx
                             : 80),
            std::max(60, node.modifier.heightPx > 0 ? node.modifier.heightPx
                         : node.modifier.minHeightPx > 0
                             ? node.modifier.minHeightPx
                             : 60)));
      } else {
        addWindowConstraint(panel_, node.modifier);
      }
    }

    panel_->InvalidateBestSize();
    panel_->Layout();
    if (viewport_) {
      viewport_->FitInside();
      viewport_->Layout();
    }
  }

 private:
  void syncChildren(const Node& node, const wxColour& inheritedBackground,
                    const Theme& theme) {
    std::vector<std::unique_ptr<Element>> old = std::move(children_);
    children_.clear();

    std::vector<bool> used(old.size(), false);
    std::map<std::string, std::size_t> keyed;
    for (std::size_t i = 0; i < old.size(); ++i) {
      if (!old[i]->key.empty())
        keyed.emplace(old[i]->key, i);
    }

    std::vector<std::unique_ptr<Element>> next;
    next.reserve(node.children.size());
    for (std::size_t i = 0; i < node.children.size(); ++i) {
      const Node& childNode = node.children[i];
      int match = -1;
      if (!childNode.key.empty()) {
        auto found = keyed.find(childNode.key);
        if (found != keyed.end() && !used[found->second] &&
            old[found->second]->kind == childNode.kind) {
          match = static_cast<int>(found->second);
          used[found->second] = true;
        }
      } else if (i < old.size() && !used[i] && old[i]->key.empty() &&
                 old[i]->kind == childNode.kind) {
        match = static_cast<int>(i);
        used[i] = true;
      } else {
        for (std::size_t j = 0; j < old.size(); ++j) {
          if (!used[j] && old[j]->key.empty() &&
              old[j]->kind == childNode.kind) {
            match = static_cast<int>(j);
            used[j] = true;
            break;
          }
        }
      }
      if (match >= 0) {
        next.push_back(std::move(old[static_cast<std::size_t>(match)]));
      } else {
        next.push_back(createElement(panel_, childNode.kind, false));
      }
      next.back()->update(childNode, theme, inheritedBackground, enabled);
    }

    sizer_->Clear(false);
    old.clear();
    children_ = std::move(next);
    rebuildSizer(node);
  }

  void rebuildSizer(const Node& node) {
    sizer_->Clear(false);
    const bool isRow = kind == NodeKind::Row;
    const int gap = std::max(0, node.modifier.gapPx);
    const int left = contentPadding_.left + contentBorder_;
    const int right = contentPadding_.right + contentBorder_;
    const int top = contentPadding_.top + contentBorder_;
    const int bottom = contentPadding_.bottom + contentBorder_;

    if (!isRow) {
      if (top > 0)
        sizer_->Add(0, top, 0);
    } else {
      if (left > 0)
        sizer_->Add(left, 0, 0);
    }

    for (std::size_t i = 0; i < children_.size(); ++i) {
      if (i > 0 && gap > 0) {
        if (isRow)
          sizer_->Add(gap, 0, 0);
        else
          sizer_->Add(0, gap, 0);
      }
      LayoutParams params = layoutParams(node.children[i], isRow);
      int border = 0;
      if (!isRow) {
        const int horizontal = std::max(left, right);
        if (horizontal > 0) {
          params.flags |= wxLEFT | wxRIGHT;
          border = horizontal;
        }
      } else {
        const int vertical = std::max(top, bottom);
        if (vertical > 0) {
          params.flags |= wxTOP | wxBOTTOM;
          border = vertical;
        }
      }
      sizer_->Add(children_[i]->outerWindow(), params.proportion, params.flags,
                  border);
    }

    if (!isRow) {
      if (bottom > 0)
        sizer_->Add(0, bottom, 0);
    } else {
      if (right > 0)
        sizer_->Add(right, 0, 0);
    }
    panel_->Layout();
  }

  bool root_ = false;
  wxScrolledWindow* viewport_ = nullptr;
  StyledPanel* panel_ = nullptr;
  wxBoxSizer* sizer_ = nullptr;
  std::vector<std::unique_ptr<Element>> children_;
  EdgeInsets contentPadding_{};
  int contentBorder_ = 0;
};

}  // namespace

std::unique_ptr<Element> createContainerElement(wxWindow* parent, NodeKind kind,
                                                bool root, bool rootScroll) {
  return std::make_unique<ContainerElement>(parent, kind, root, rootScroll);
}

}  // namespace simpleutils::gui::compose::wxbackend
