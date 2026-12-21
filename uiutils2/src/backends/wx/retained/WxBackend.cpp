#include <wx/listctrl.h>
#include <wx/scrolwin.h>
#include <wx/statline.h>
#include <wx/wx.h>
#include <uiutils/retained/Application.hpp>
#include <unordered_map>
namespace simpleutils::gui::retained {
namespace {
wxString u(const std::string& value) {
  return wxString::FromUTF8(value.data(), value.size());
}
std::string utf(const wxString& value) {
  return value.ToStdString(wxConvUTF8);
}
struct Peer {
  wxWindow* window;
  Component& control;
  bool updating = false;
  Peer(wxWindow* w, Component& c) : window(w), control(c) {}
  virtual ~Peer() = default;
  virtual void content() { window->SetLabel(u(control.getText())); }
  virtual void selection() {}
  void style() {
    const auto& t = control.currentTheme();
    const auto& s = control.currentStyle();
    auto fg = t.text;
    auto bg = window->GetParent()
                  ? utf(window->GetParent()->GetBackgroundColour().GetAsString(
                        wxC2S_HTML_SYNTAX))
                  : t.background;
    if (control.kind() != Kind::Label && control.kind() != Kind::Panel &&
        control.kind() != Kind::CheckBox)
      bg = t.surface;
    int n = t.points;
    bool bold = false;
    switch (s.role) {
      case Role::Primary:
        fg = t.onPrimary;
        bg = t.primary;
        bold = true;
        break;
      case Role::Sidebar:
        bg = t.navy;
        fg = t.onNavy;
        break;
      case Role::Brand:
        fg = t.onNavy;
        bg = t.navy;
        bold = true;
        n += 5;
        break;
      case Role::Title:
        n += 8;
        bold = true;
        break;
      case Role::Heading:
        n += 2;
        bold = true;
        break;
      case Role::Subtitle:
        fg = t.muted;
        n += 1;
        break;
      case Role::Muted:
        fg = t.muted;
        n -= 1;
        break;
      case Role::Accent:
        fg = t.accent;
        bg = t.soft;
        bold = true;
        break;
      case Role::Canvas:
        bg = t.background;
        break;
      case Role::Surface:
        bg = t.surface;
        break;
      case Role::Code:
        bg = t.navy;
        fg = t.onNavy;
        n -= 1;
        break;
      default:
        break;
    }
    window->SetBackgroundColour(
        wxColour(u(s.background.empty() ? bg : s.background)));
    window->SetForegroundColour(
        wxColour(u(s.foreground.empty() ? fg : s.foreground)));
    auto f = wxSystemSettings::GetFont(wxSYS_DEFAULT_GUI_FONT);
    f.SetPointSize(std::clamp(n, 8, 42));
    if (!t.font.empty())
      f.SetFaceName(u(t.font));
    if (s.role == Role::Code)
      f = wxFont(wxFontInfo(n).Family(wxFONTFAMILY_TELETYPE));
    if (bold)
      f.SetWeight(wxFONTWEIGHT_BOLD);
    window->SetFont(f);
    window->Refresh();
  }
};
struct WxPanel final : Peer {
  wxBoxSizer* outer;
  wxBoxSizer* inner;
  WxPanel(wxWindow* w, Component& c)
      : Peer(w, c),
        outer(new wxBoxSizer(wxVERTICAL)),
        inner(new wxBoxSizer(c.direction() == Direction::Horizontal
                                 ? wxHORIZONTAL
                                 : wxVERTICAL)) {
    outer->Add(inner, 1, wxEXPAND | wxALL, 0);
    w->SetSizer(outer);
  }
  void content() override {
    if (control.kind() == Kind::Window)
      static_cast<wxTopLevelWindow*>(window)->SetTitle(u(control.getText()));
  }
};
struct WxInput final : Peer {
  wxTextCtrl* entry;
  WxInput(wxWindow* parent, Component& c)
      : Peer(new wxTextCtrl(
                 parent, wxID_ANY, "", wxDefaultPosition, wxDefaultSize,
                 wxTE_PROCESS_ENTER |
                     (c.kind() == Kind::Password ? wxTE_PASSWORD : 0)),
             c),
        entry(static_cast<wxTextCtrl*>(window)) {}
  void content() override {
    const auto text = u(control.getText());
    if (text != entry->GetValue())
      entry->ChangeValue(text);
    if (control.kind() != Kind::Password &&
        entry->GetHint() != u(control.hint()))
      entry->SetHint(u(control.hint()));
  }
};
struct WxCheck final : Peer {
  WxCheck(wxWindow* p, Component& c)
      : Peer(new wxCheckBox(p, wxID_ANY, ""), c) {}
  void content() override {
    Peer::content();
    static_cast<wxCheckBox*>(window)->SetValue(control.selected() > 0);
  }
};
struct WxChoice final : Peer {
  WxChoice(wxWindow* p, Component& c) : Peer(new wxChoice(p, wxID_ANY), c) {}
  void selection() override {
    static_cast<wxChoice*>(window)->SetSelection(control.selected());
  }
  void content() override {
    auto* list = static_cast<wxChoice*>(window);
    list->Clear();
    for (const auto& row : control.cells())
      if (!row.empty())
        list->Append(u(row.front()));
    selection();
  }
};
struct WxTable final : Peer {
  wxListCtrl* table;
  WxTable(wxWindow* p, Component& c)
      : Peer(new wxListCtrl(p, wxID_ANY, wxDefaultPosition, wxDefaultSize,
                            wxLC_REPORT | wxLC_SINGLE_SEL | wxBORDER_NONE),
             c),
        table(static_cast<wxListCtrl*>(window)) {}
  void selection() override {
    auto idx = control.selected();
    auto old = table->GetNextItem(-1, wxLIST_NEXT_ALL, wxLIST_STATE_SELECTED);
    if (old == idx)
      return;
    if (old >= 0)
      table->SetItemState(old, 0, wxLIST_STATE_SELECTED);
    if (idx >= 0)
      table->SetItemState(idx, wxLIST_STATE_SELECTED, wxLIST_STATE_SELECTED);
  }
  void content() override {
    table->Freeze();
    table->ClearAll();
    int col = 0;
    for (auto& h : control.headers())
      table->InsertColumn(col++, u(h));
    for (auto& row : control.cells()) {
      if (row.empty())
        continue;
      const auto idx = table->InsertItem(table->GetItemCount(), u(row[0]));
      for (int j = 1; j < int(row.size()); ++j)
        table->SetItem(idx, j, u(row[j]));
    }
    for (int i = 0; i < col; ++i) {
      table->SetColumnWidth(i, wxLIST_AUTOSIZE_USEHEADER);
      int header = table->GetColumnWidth(i);
      table->SetColumnWidth(i, wxLIST_AUTOSIZE);
      table->SetColumnWidth(i, std::max({table->FromDIP(110),
                                         std::min(header, table->FromDIP(200)),
                                         table->GetColumnWidth(i) + 20}));
    }
    selection();
    table->Thaw();
  }
};
struct WxButton final : Peer {
  WxButton(wxWindow* p, Component& c)
      : Peer(new wxButton(p, wxID_ANY, u(c.getText()), wxDefaultPosition,
                          wxDefaultSize, wxBORDER_NONE),
             c) {}
};
struct WxLabel final : Peer {
  WxLabel(wxWindow* p, Component& c)
      : Peer(new wxStaticText(p, wxID_ANY, u(c.getText())), c) {}
};
struct WxSeparator final : Peer {
  WxSeparator(wxWindow* p, Component& c) : Peer(new wxStaticLine(p), c) {}
};

class WxBackend final : public Backend {
  wxTopLevelWindow& top;
  bool modal;
  std::unordered_map<Component*, std::shared_ptr<Peer>> peers;
  static void event(const std::weak_ptr<Peer>& weak, Event e) {
    auto p = weak.lock();
    if (!p || p->updating)
      return;
    try {
      p->control.dispatch(std::move(e));
    } catch (const std::exception& ex) {
      wxMessageBox(u(ex.what()), "uiutils", wxOK | wxICON_ERROR, p->window);
    }
  }
  void attach(const std::shared_ptr<Peer>& p) {
    auto* w = p->window;
    std::weak_ptr<Peer> weak = p;
    w->SetName(u(p->control.id()));
    w->Bind(wxEVT_SET_FOCUS, [weak](wxFocusEvent& e) {
      event(weak, {Event::Focus});
      e.Skip();
    });
    w->Bind(wxEVT_KILL_FOCUS, [weak](wxFocusEvent& e) {
      event(weak, {Event::Blur});
      e.Skip();
    });
    w->Bind(wxEVT_SIZE, [weak](wxSizeEvent& e) {
      auto s = e.GetSize();
      event(weak, {Event::Resize, {}, -1, {s.x, s.y}});
      e.Skip();
    });
    switch (p->control.kind()) {
      case Kind::Button:
        w->Bind(wxEVT_BUTTON,
                [weak](wxCommandEvent&) { event(weak, {Event::Click}); });
        break;
      case Kind::Text:
      case Kind::Password:
        w->Bind(wxEVT_TEXT, [weak](wxCommandEvent& e) {
          event(weak, {Event::Edit, utf(e.GetString())});
        });
        w->Bind(wxEVT_TEXT_ENTER,
                [weak](wxCommandEvent&) { event(weak, {Event::Submit}); });
        break;
      case Kind::CheckBox:
        w->Bind(wxEVT_CHECKBOX, [weak](wxCommandEvent& e) {
          event(weak, {Event::Select, {}, e.GetInt()});
        });
        break;
      case Kind::Choice:
        w->Bind(wxEVT_CHOICE, [weak](wxCommandEvent& e) {
          event(weak, {Event::Select, {}, e.GetSelection()});
        });
        break;
      case Kind::Table:
        w->Bind(wxEVT_LIST_ITEM_SELECTED, [weak](wxListEvent& e) {
          event(weak, {Event::Select, {}, int(e.GetIndex())});
        });
        break;
      default:
        break;
    }
  }
  std::shared_ptr<Peer> factory(Component& c) {
    if (!c.parent())
      return std::make_shared<WxPanel>(&top, c);
    auto* parent = peers.at(c.parent())->window;
    switch (c.kind()) {
      case Kind::Panel:
        if (dynamic_cast<ScrollPanel*>(&c)) {
          auto* view = new wxScrolledWindow(
              parent, wxID_ANY, wxDefaultPosition, wxDefaultSize,
              wxVSCROLL | wxHSCROLL | wxBORDER_NONE);
          view->SetScrollRate(10, 10);
          return std::make_shared<WxPanel>(view, c);
        }
        return std::make_shared<WxPanel>(new wxPanel(parent), c);
      case Kind::Label:
        return std::make_shared<WxLabel>(parent, c);
      case Kind::Button:
        return std::make_shared<WxButton>(parent, c);
      case Kind::CheckBox:
        return std::make_shared<WxCheck>(parent, c);
      case Kind::Choice:
        return std::make_shared<WxChoice>(parent, c);
      case Kind::Text:
      case Kind::Password:
        return std::make_shared<WxInput>(parent, c);
      case Kind::Table:
        return std::make_shared<WxTable>(parent, c);
      case Kind::Separator:
        return std::make_shared<WxSeparator>(parent, c);
      default:
        throw std::invalid_argument(
            "No se puede insertar una ventana dentro de otro control.");
    }
  }

 public:
  WxBackend(wxTopLevelWindow& host, bool dialog) : top(host), modal(dialog) {}
  void create(Component& node) override {
    auto p = factory(node);
    peers.emplace(&node, p);
    if (node.parent()) {
      auto& container = dynamic_cast<WxPanel&>(*peers.at(node.parent()));
      const auto& cstyle = node.parent()->currentStyle();
      container.inner->Add(
          p->window, node.currentStyle().grow,
          wxEXPAND |
              (node.parent()->direction() == Direction::Horizontal ? wxLEFT
                                                                   : wxTOP),
          container.inner->GetItemCount() ? p->window->FromDIP(cstyle.gap) : 0);
    }
    update(node, Change::Content);
    update(node, Change::Style);
    update(node, Change::State);
    attach(p);
  }
  void update(Component& node, Change what) override {
    auto& p = *peers.at(&node);
    if (p.updating)
      return;
    struct Guard {
      bool& flag;
      ~Guard() { flag = false; }
    } guard{p.updating};
    p.updating = true;
    const auto& s = node.currentStyle();
    auto* w = p.window;
    if (what == Change::Style)
      p.style();
    if (what == Change::Content)
      p.content();
    if (what == Change::State) {
      w->Enable(node.isEnabled());
      if (node.parent())
        w->Show(node.shown());
      if (auto* button = dynamic_cast<Button*>(&node);
          button && button->isDefault())
        static_cast<wxButton*>(w)->SetDefault();
      p.selection();
    }
    if (what == Change::Layout) {
      auto size = w->FromDIP(wxSize(s.minimum.width, s.minimum.height));
      if (node.parent()) {
        w->SetMinSize(size);
        if (auto* box = w->GetContainingSizer())
          box->GetItem(w)->SetProportion(s.grow);
      } else if (size != wxDefaultSize)
        top.SetSize(size);
      if (auto* panel = dynamic_cast<WxPanel*>(&p)) {
        panel->outer->GetItem(std::size_t(0))->SetBorder(w->FromDIP(s.padding));
        for (std::size_t i = 1; i < panel->inner->GetItemCount(); ++i)
          panel->inner->GetItem(i)->SetBorder(w->FromDIP(s.gap));
      }
    }
    if (what == Change::Focus)
      w->SetFocus();
    if (what == Change::Close) {
      if (modal)
        static_cast<wxDialog&>(top).EndModal(wxID_OK);
      else
        top.Close();
    }
    if (top.IsShown()) {
      for (auto* parent = w; parent && parent != &top;
           parent = parent->GetParent()) {
        if (auto* viewport = dynamic_cast<wxScrolledWindow*>(parent))
          viewport->FitInside();
        if (parent->GetSizer())
          parent->Layout();
      }
      top.Layout();
    }
  }
  void release(Component& c) noexcept override {
    auto it = peers.find(&c);
    if (it == peers.end())
      return;
    if (c.parent())
      it->second->window->Destroy();
    peers.erase(it);
  }
};
struct Scope {
  Window& root;
  ~Scope() { root.unmount(); }
};
void openWindow(Window& root, wxTopLevelWindow& top, WxBackend& backend) {
  root.mount(backend);
  const auto screen = wxGetClientDisplayRect();
  const auto size = top.GetSize();
  top.SetSize(std::min(size.x, screen.width - 20),
              std::min(size.y, screen.height - 42));
  top.Layout();
  top.Centre();
}
}  // namespace
int Application::run(Window& root, int argc, char** argv) {
  if (wxTheApp)
    throw std::logic_error("El bucle de eventos ya existe.");
  wxApp::SetInstance(new wxApp());
  if (!wxEntryStart(argc, argv))
    throw std::runtime_error("No se pudo iniciar wxWidgets.");
  struct Cleanup {
    ~Cleanup() { wxEntryCleanup(); }
  } cleanup;
  if (!wxTheApp->CallOnInit())
    return 1;
  auto* frame = new wxFrame(nullptr, wxID_ANY, "uiutils");
  wxTheApp->SetTopWindow(frame);
  WxBackend backend(*frame, false);
  Scope guard{root};
  openWindow(root, *frame, backend);
  frame->Bind(wxEVT_CLOSE_WINDOW, [&root](wxCloseEvent& e) {
    if (e.CanVeto() && !root.onClose()) {
      e.Veto();
      return;
    }
    root.unmount();
    e.Skip();
  });
  frame->Show();
  const auto rc = wxTheApp->OnRun();
  wxTheApp->OnExit();
  return rc;
}
bool Application::modal(Window& root) {
  if (!wxTheApp)
    throw std::logic_error("Se necesita una aplicación activa.");
  wxDialog dialog(wxTheApp->GetTopWindow(), wxID_ANY, "uiutils",
                  wxDefaultPosition, wxDefaultSize,
                  wxDEFAULT_DIALOG_STYLE | wxRESIZE_BORDER);
  WxBackend backend(dialog, true);
  Scope guard{root};
  openWindow(root, dialog, backend);
  dialog.Bind(wxEVT_CLOSE_WINDOW, [&root](wxCloseEvent& e) {
    if (e.CanVeto() && !root.onClose())
      e.Veto();
    else
      e.Skip();
  });
  dialog.Bind(wxEVT_CHAR_HOOK, [&](wxKeyEvent& e) {
    if (e.GetKeyCode() == WXK_ESCAPE) {
      if (root.onClose())
        dialog.EndModal(wxID_CANCEL);
    } else
      e.Skip();
  });
  return dialog.ShowModal() == wxID_OK;
}
void Application::message(const std::string& title, const std::string& text) {
  wxMessageBox(u(text), u(title), wxOK | wxICON_INFORMATION);
}
}  // namespace simpleutils::gui::retained
