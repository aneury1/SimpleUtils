#include <wx/checklst.h>
#include <wx/display.h>
#include <wx/filepicker.h>
#include <wx/notebook.h>
#include <wx/progdlg.h>
#include <wx/spinctrl.h>
#include <wx/statline.h>
#include <wx/wrapsizer.h>
#include <unordered_map>
#include "DesktopPrivate.hpp"
namespace simpleutils::gui::desktop {
#include "DesktopOptions.inc"
namespace {
struct Lifetime {
  Widget* object;
};
std::unordered_map<wxWindow*, Widget*>& registry() {
  static std::unordered_map<wxWindow*, Widget*> data;
  return data;
}
void connect(wxEvtHandler& source, Action action, Handler callback, int command,
             std::weak_ptr<Lifetime> token = {}, bool guarded = false) {
  source.Bind(
      wxEventTypeTag<wxEvent>(nativeAction(action)),
      [=](wxEvent& incoming) {
        auto owner = token.lock();
        if (guarded && (!owner || !owner->object)) {
          incoming.Skip();
          return;
        }
        Event e{};
        e.action = action;
        if (auto* k = dynamic_cast<wxKeyEvent*>(&incoming)) {
          e.key = k->GetKeyCode();
          e.unicode = k->GetUnicodeKey();
          e.ctrl = k->ControlDown();
          e.alt = k->AltDown();
          e.shift = k->ShiftDown();
        }
        if (auto* m = dynamic_cast<wxMouseEvent*>(&incoming)) {
          e.position = pos(m->GetPosition());
          e.ctrl = m->ControlDown();
          e.shift = m->ShiftDown();
          e.alt = m->AltDown();
        }
        if (auto* l = dynamic_cast<wxListEvent*>(&incoming))
          e.row = l->GetIndex();
        auto* close = dynamic_cast<wxCloseEvent*>(&incoming);
        if (close)
          e.vetoable = close->CanVeto();
        if (owner)
          owner->object->onEvent(e);
        if (!guarded || owner->object)
          callback(e);
        if (close && e.vetoed)
          close->Veto();
        incoming.Skip(e.propagate);
      },
      command);
}
}  // namespace
struct Layout::State {
  wxSizer* peer = nullptr;
  bool attached = false;
  std::vector<std::unique_ptr<Layout>> nodes;
};
struct Widget::State {
  wxWindow* peer = nullptr;
  std::shared_ptr<Lifetime> life;
  bool managed = false, borrowed = false;
  std::unique_ptr<Layout> layout;
  std::unique_ptr<MenuBar> bar;
};
Widget::Widget() : state_(std::make_unique<State>()) {
  state_->life = std::make_shared<Lifetime>(Lifetime{this});
}
Widget::~Widget() {
  state_->life->object = nullptr;
  if (auto* p = state_->peer) {
    registry().erase(p);
    state_->peer = nullptr;
    if (!state_->borrowed && !p->IsBeingDeleted())
      delete p;
  }
}
void Widget::manageLifetime() {
  state_->managed = true;
}
wxWindow* Bridge::window(const Widget* w) {
  return w ? w->state_->peer : nullptr;
}
Widget* Bridge::view(wxWindow* w) {
  if (!w)
    return nullptr;
  auto i = registry().find(w);
  if (i != registry().end())
    return i->second;
  auto* wrapper = new Widget;
  assign(*wrapper, w, true);
  wrapper->manageLifetime();
  return wrapper;
}
void Bridge::assign(Widget& w, wxWindow* p, bool borrowed) {
  if (!p)
    throw std::runtime_error("Cannot initialize the native control");
  auto& st = *w.state_;
  st.peer = p;
  st.borrowed = borrowed;
  registry()[p] = &w;
  p->Bind(wxEVT_DESTROY, [life = st.life, p](wxWindowDestroyEvent& e) {
    e.Skip();
    if (e.GetEventObject() != p || !life->object)
      return;
    auto* wrapper = life->object;
    registry().erase(p);
    wrapper->state_->peer = nullptr;
    life->object = nullptr;
    if (wrapper->state_->managed)
      delete wrapper;
  });
}
void Widget::on(Action a, Handler fn, int id) {
  connect(*win(this), a, std::move(fn), id, state_->life, true);
}
void Widget::defer(std::function<void()> fn) {
  win(this)->CallAfter([token = state_->life, fn = std::move(fn)] {
    if (token->object)
      fn();
  });
}
void Widget::setLayout(Layout* l) {
  if (l == layout())
    return;
  win(this)->SetSizer(Bridge::layout(l));
  if (l)
    l->state_->attached = true;
  state_->layout.reset(l);
}
void Widget::setLayoutAndFit(Layout* l) {
  setLayout(l);
  fit();
}
Layout* Widget::layout() const {
  return state_->layout.get();
}
void Widget::setMargin(int n) {
  auto* s = win(this)->GetContainingSizer();
  if (s)
    if (auto* i = s->GetItem(win(this)))
      i->SetBorder(n);
}
void Widget::arrange() {
  win(this)->Layout();
}
void Widget::fit() {
  win(this)->Fit();
}
void Widget::focus() {
  win(this)->SetFocus();
}
bool Widget::focused() const {
  return win(this)->HasFocus();
}
void Widget::setMinimum(Size value) {
  win(this)->SetMinSize(extent(value));
}
int Widget::minWidth() const {
  return win(this)->GetMinWidth();
}
void Widget::setSize(int a, int b) {
  win(this)->SetSize(a, b);
}
void Widget::setSize(Size s) {
  win(this)->SetSize(extent(s));
}
void Widget::setSize(Rect r) {
  win(this)->SetSize(area(r));
}
Size Widget::size() const {
  return sizeOf(win(this)->GetSize());
}
Size Widget::bestSize() const {
  return sizeOf(win(this)->GetBestSize());
}
Size Widget::clientSize() const {
  return sizeOf(win(this)->GetClientSize());
}
Size Widget::dpi() const {
  return sizeOf(win(this)->GetDPI());
}
int Widget::charHeight() const {
  return win(this)->GetCharHeight();
}
Rect Widget::bounds() const {
  return dimensions(win(this)->GetRect());
}
int Widget::dip(int n) const {
  return win(this)->FromDIP(n);
}
Size Widget::dip(Size s) const {
  return sizeOf(win(this)->FromDIP(extent(s)));
}
void Widget::setLabel(const String& s) {
  win(this)->SetLabel(toNative(s));
}
void Widget::name(const String& s) {
  win(this)->SetName(toNative(s));
}
void Widget::setFont(const Font& f) {
  win(this)->SetFont(nativeFont(f));
}
Font Widget::font() const {
  Font out;
  Bridge::store(out, new wxFont(win(this)->GetFont()));
  return out;
}
void Widget::background(Color c) {
  win(this)->SetBackgroundColour(ink(c));
}
void Widget::foreground(Color c) {
  win(this)->SetForegroundColour(ink(c));
}
Color Widget::background() const {
  return utf8(win(this)->GetBackgroundColour().GetAsString(wxC2S_HTML_SYNTAX));
}
void Widget::applyStyle(const Color& base, const Color& text, const Font& f) {
  background(base);
  foreground(text);
  setFont(f);
}
void Widget::enable(bool b) {
  win(this)->Enable(b);
}
void Widget::show(bool b) {
  win(this)->Show(b);
}
bool Widget::shown() const {
  return win(this)->IsShown();
}
void Widget::redraw(bool erase) {
  win(this)->Refresh(erase);
}
void Widget::freeze() {
  win(this)->Freeze();
}
void Widget::thaw() {
  win(this)->Thaw();
}
void Widget::buffered() {
  win(this)->SetBackgroundStyle(wxBG_STYLE_PAINT);
}
void Widget::hand(bool on) {
  win(this)->SetCursor(wxCursor(on ? wxCURSOR_HAND : wxCURSOR_ARROW));
}
void Widget::tooltip(const String& s) {
  win(this)->SetToolTip(toNative(s));
}
String Widget::tooltip() const {
  return utf8(win(this)->GetToolTipText());
}
void Widget::clearTooltip() {
  win(this)->UnsetToolTip();
}
void Widget::popup(Menu* menu) {
  win(this)->PopupMenu(Bridge::menu(*menu));
}
void Widget::close(bool force) {
  win(this)->Close(force);
}
void Widget::raise() {
  win(this)->Raise();
}
void Widget::center() {
  win(this)->Centre();
}
void Widget::centerParent() {
  win(this)->CentreOnParent();
}
void Widget::centerScreen() {
  control<wxTopLevelWindow>(this).CentreOnScreen();
}
Point Widget::toClient(Point p) const {
  return pos(win(this)->ScreenToClient(point(p)));
}
Widget* Widget::parent() const {
  return Bridge::view(win(this)->GetParent());
}
std::vector<Widget*> Widget::children() const {
  std::vector<Widget*> result;
  for (auto* child : win(this)->GetChildren()) {
    auto it = registry().find(child);
    if (it != registry().end())
      result.push_back(it->second);
  }
  return result;
}
Widget* Widget::find(int key) {
  return Bridge::view(win(this)->FindWindow(key));
}
bool Widget::isInput() const {
  auto* w = win(this);
  return dynamic_cast<wxTextCtrl*>(w) || dynamic_cast<wxChoice*>(w) ||
         dynamic_cast<wxSpinCtrl*>(w) || dynamic_cast<wxCheckBox*>(w) ||
         dynamic_cast<wxFilePickerCtrl*>(w);
}
int Widget::commandId() const {
  return win(this)->GetId();
}
int Widget::nextId() {
  return wxWindow::NewControlId();
}
Layout::Layout() : state_(std::make_unique<State>()) {}
Layout::~Layout() {
  if (!state_->attached)
    delete state_->peer;
}
wxSizer* Bridge::layout(const Layout* l) {
  return l ? l->state_->peer : nullptr;
}
void Bridge::attach(Layout& l, wxSizer* p) {
  l.state_->peer = p;
}
Layout* Bridge::standard(wxSizer* s) {
  auto* l = new Layout;
  attach(*l, s);
  return l;
}
void Layout::add(Widget* w, int n, Options o, int b) {
  state_->peer->Add(win(w), n, flags(o), b);
}
void Layout::add(Layout* l, int n, Options o, int b) {
  state_->peer->Add(Bridge::layout(l), n, flags(o), b);
  l->state_->attached = true;
  state_->nodes.emplace_back(l);
}
void Layout::insert(int i, Widget* w, int n, Options o, int b) {
  state_->peer->Insert(i, win(w), n, flags(o), b);
}
void Layout::insert(int i, Layout* l, int n, Options o, int b) {
  state_->peer->Insert(i, Bridge::layout(l), n, flags(o), b);
  l->state_->attached = true;
  state_->nodes.emplace_back(l);
}
void Layout::gap(int n) {
  state_->peer->AddSpacer(n);
}
void Layout::spring(int n) {
  state_->peer->AddStretchSpacer(n);
}
void Layout::clear(bool b) {
  state_->peer->Clear(b);
  state_->nodes.clear();
}
void Layout::show(Widget* w, bool visible) {
  state_->peer->Show(win(w), visible);
}
void Layout::arrange() {
  state_->peer->Layout();
}
static int axis(Axis a) {
  return a == Axis::Vertical ? wxVERTICAL : wxHORIZONTAL;
}
Stack::Stack(Axis a) {
  Bridge::attach(*this, new wxBoxSizer(axis(a)));
}
Flow::Flow(Axis a) {
  Bridge::attach(*this, new wxWrapSizer(axis(a)));
}
Grid::Grid(int n, int v, int h) {
  Bridge::attach(*this, new wxGridSizer(n, v, h));
}
FlexGrid::FlexGrid(int n, int v, int h) {
  Bridge::attach(*this, new wxFlexGridSizer(n, v, h));
}
void FlexGrid::growColumn(int i, int p) {
  static_cast<wxFlexGridSizer*>(Bridge::layout(this))->AddGrowableCol(i, p);
}
Panel::Panel(Widget* p, int id, Point q, Size s, Options o) {
  if (o & style::KeyboardFocus) {
    auto* panel =
        new wxWindow(win(p), id, point(q), extent(s), flags(o) | wxBORDER_NONE);
    panel->SetCanFocus(true);
    Bridge::assign(*this, panel);
  } else {
    Bridge::assign(*this, new wxPanel(win(p), id, point(q), extent(s),
                                      flags(o) | wxTAB_TRAVERSAL));
  }
}
Scroller::Scroller(Widget* p, int id, Point q, Size s, Options o) {
  Bridge::assign(
      *this, new wxScrolledWindow(win(p), id, point(q), extent(s), flags(o)));
}
void Scroller::scrollRate(int a, int b) {
  control<wxScrolledWindow>(this).SetScrollRate(a, b);
}
void Scroller::scroll(int a, int b) {
  control<wxScrolledWindow>(this).Scroll(a, b);
}
Point Scroller::scrollPosition() const {
  return pos(control<wxScrolledWindow>(this).GetViewStart());
}
void Scroller::scrollbars(bool a, bool b) {
  control<wxScrolledWindow>(this).ShowScrollbars(
      a ? wxSHOW_SB_ALWAYS : wxSHOW_SB_NEVER,
      b ? wxSHOW_SB_ALWAYS : wxSHOW_SB_NEVER);
}
Point Scroller::toContent(Point p) const {
  return pos(control<wxScrolledWindow>(this).CalcUnscrolledPosition(point(p)));
}
Point Scroller::fromContent(Point p) const {
  return pos(control<wxScrolledWindow>(this).CalcScrolledPosition(point(p)));
}
void Scroller::virtualSize(int w, int h) {
  win(this)->SetVirtualSize(w, h);
}
void Scroller::fitContent() {
  win(this)->FitInside();
}
void Scroller::prepare(Surface& s) {
  control<wxScrolledWindow>(this).PrepareDC(Bridge::dc(s));
}
Frame::Frame(Widget* p, int id, const String& title, Point q, Size s) {
  Bridge::assign(*this,
                 new wxFrame(win(p), id, toNative(title), point(q), extent(s)));
}
void Frame::setTitle(const String& s) {
  control<wxFrame>(this).SetTitle(toNative(s));
}
void Frame::setMenuBar(MenuBar* b) {
  control<wxFrame>(this).SetMenuBar(Bridge::bar(*b));
  Bridge::install(*this, b);
}
MenuBar* Frame::menuBar() const {
  return Bridge::installed(const_cast<Frame&>(*this));
}
Dialog::Dialog(Widget* p, int id, const String& title, Point q, Size s,
               Options o) {
  Bridge::assign(*this,
                 new wxDialog(win(p), id, toNative(title), point(q), extent(s),
                              wxDEFAULT_DIALOG_STYLE | flags(o)));
}
int Dialog::run() {
  return control<wxDialog>(this).ShowModal();
}
void Dialog::finish(int n) {
  control<wxDialog>(this).EndModal(n);
}
void Dialog::escapeId(int n) {
  control<wxDialog>(this).SetEscapeId(n);
}
void Dialog::escapeShortcut(int n) {
  const wxAcceleratorEntry entry(wxACCEL_NORMAL, WXK_ESCAPE, n);
  win(this)->SetAcceleratorTable(wxAcceleratorTable(1, &entry));
}
Layout* Dialog::buttons(Options o) {
  return Bridge::standard(control<wxDialog>(this).CreateButtonSizer(flags(o)));
}
Label::Label(Widget* p, int id, const String& t, Point q, Size s, Options o) {
  Bridge::assign(*this, new wxStaticText(win(p), id, toNative(t), point(q),
                                         extent(s), flags(o)));
}
void Label::wrap(int n) {
  control<wxStaticText>(this).Wrap(n);
}
Picture::Picture(Widget* p, int id, const Bitmap& b) {
  Bridge::assign(*this, new wxStaticBitmap(win(p), id, nativeBitmap(b)));
}
Divider::Divider(Widget* p, int id) {
  Bridge::assign(*this, new wxStaticLine(win(p), id));
}
Button::Button(Widget* p, int id, const String& t, Point q, Size s, Options o) {
  Bridge::assign(*this, new wxButton(win(p), id, toNative(t), point(q),
                                     extent(s), flags(o)));
}
void Button::makeDefault() {
  control<wxButton>(this).SetDefault();
}
TextField::TextField(Widget* p, int id, const String& t, Point q, Size s,
                     Options o) {
  Bridge::assign(*this, new wxTextCtrl(win(p), id, toNative(t), point(q),
                                       extent(s), flags(o)));
}
String TextField::value() const {
  return utf8(control<wxTextCtrl>(this).GetValue());
}
void TextField::setValue(const String& t) {
  control<wxTextCtrl>(this).SetValue(toNative(t));
}
void TextField::replaceText(const String& t) {
  control<wxTextCtrl>(this).ChangeValue(toNative(t));
}
void TextField::writeText(const String& t) {
  control<wxTextCtrl>(this).WriteText(toNative(t));
}
void TextField::hint(const String& t) {
  control<wxTextCtrl>(this).SetHint(toNative(t));
}
void TextField::editable(bool b) {
  control<wxTextCtrl>(this).SetEditable(b);
}
void TextField::maxLength(unsigned long n) {
  control<wxTextCtrl>(this).SetMaxLength(n);
}
void TextField::selectAll() {
  control<wxTextCtrl>(this).SelectAll();
}
bool TextField::empty() const {
  return control<wxTextCtrl>(this).IsEmpty();
}
Checkbox::Checkbox(Widget* p, int id, const String& t) {
  Bridge::assign(*this, new wxCheckBox(win(p), id, toNative(t)));
}
bool Checkbox::value() const {
  return control<wxCheckBox>(this).GetValue();
}
void Checkbox::setValue(bool b) {
  control<wxCheckBox>(this).SetValue(b);
}
IntegerField::IntegerField(Widget* p, int id, int lo, int hi, int value) {
  Bridge::assign(
      *this, new wxSpinCtrl(win(p), id, {}, wxDefaultPosition, wxDefaultSize,
                            wxSP_ARROW_KEYS, lo, hi, value));
}
int IntegerField::value() const {
  return control<wxSpinCtrl>(this).GetValue();
}
void IntegerField::setValue(int v) {
  control<wxSpinCtrl>(this).SetValue(v);
}
void IntegerField::increment(int n) {
  control<wxSpinCtrl>(this).SetIncrement(n);
}
ProgressBar::ProgressBar(Widget* p, int id, int n, Point q, Size s) {
  Bridge::assign(*this, new wxGauge(win(p), id, n, point(q), extent(s)));
}
void ProgressBar::setValue(int v) {
  control<wxGauge>(this).SetValue(v);
}
FileField::FileField(Widget* p, int id, const String& path, const String& msg,
                     const String& filter, Point q, Size s, Options o) {
  Bridge::assign(*this, new wxFilePickerCtrl(win(p), id, toNative(path),
                                             toNative(msg), toNative(filter),
                                             point(q), extent(s), flags(o)));
}
String FileField::path() const {
  return utf8(control<wxFilePickerCtrl>(this).GetPath());
}
int Items::append(const String& t) {
  return control<wxItemContainer>(this).Append(toNative(t));
}
void Items::clear() {
  control<wxItemContainer>(this).Clear();
}
unsigned Items::count() const {
  return control<wxItemContainer>(this).GetCount();
}
int Items::selection() const {
  return control<wxItemContainer>(this).GetSelection();
}
void Items::select(int n) {
  control<wxItemContainer>(this).SetSelection(n);
}
String Items::selectedText() const {
  return utf8(control<wxItemContainer>(this).GetStringSelection());
}
Choice::Choice(Widget* p, int id) {
  Bridge::assign(*this, new wxChoice(win(p), id));
}
List::List(Widget* p, int id) {
  Bridge::assign(*this, new wxListBox(win(p), id));
}
CheckList::CheckList(Widget* p, int id, Point q, Size s) {
  Bridge::assign(*this, new wxCheckListBox(win(p), id, point(q), extent(s)));
}
void CheckList::check(int i, bool b) {
  control<wxCheckListBox>(this).Check(i, b);
}
bool CheckList::checked(int i) const {
  return control<wxCheckListBox>(this).IsChecked(i);
}
Tabs::Tabs(Widget* p, int id) {
  Bridge::assign(*this, new wxNotebook(win(p), id));
}
void Tabs::select(int index) {
  control<wxNotebook>(this).SetSelection(index);
}
void Tabs::addPage(Widget* p, const String& label, bool selected) {
  control<wxNotebook>(this).AddPage(win(p), toNative(label), selected);
}
Table::Table(Widget* p, int id, Point q, Size s, Options o) {
  Bridge::assign(*this, new wxListCtrl(win(p), id, point(q), extent(s),
                                       wxLC_REPORT | flags(o)));
}
void Table::column(const String& t, int w) {
  control<wxListCtrl>(this).AppendColumn(toNative(t), wxLIST_FORMAT_LEFT, w);
}
void Table::columnWidth(int i, int w) {
  control<wxListCtrl>(this).SetColumnWidth(i, w);
}
int Table::count() const {
  return control<wxListCtrl>(this).GetItemCount();
}
long Table::insertRow(long i, const String& t) {
  return control<wxListCtrl>(this).InsertItem(i, toNative(t));
}
void Table::clearRows() {
  control<wxListCtrl>(this).DeleteAllItems();
}
void Table::cell(long i, int c, const String& t) {
  control<wxListCtrl>(this).SetItem(i, c, toNative(t));
}
void Table::rowBackground(long i, Color c) {
  control<wxListCtrl>(this).SetItemBackgroundColour(i, ink(c));
}
void Table::rowColor(long i, Color c) {
  control<wxListCtrl>(this).SetItemTextColour(i, ink(c));
}
long Table::nextSelected(long start) const {
  return control<wxListCtrl>(this).GetNextItem(start, wxLIST_NEXT_ALL,
                                               wxLIST_STATE_SELECTED);
}
void Table::selectRow(long n, bool selected) {
  control<wxListCtrl>(this).SetItemState(
      n, selected ? wxLIST_STATE_SELECTED : 0, wxLIST_STATE_SELECTED);
}
int Table::selectedCount() const {
  return control<wxListCtrl>(this).GetSelectedItemCount();
}
void Table::ensureVisible(long n) {
  control<wxListCtrl>(this).EnsureVisible(n);
}
bool Table::cellBounds(long n, int c, Rect& r) {
  wxRect box;
  auto ok =
      control<wxListCtrl>(this).GetSubItemRect(n, c, box, wxLIST_RECT_BOUNDS);
  r = dimensions(box);
  return ok;
}
struct MenuState {
  wxMenu* peer = new wxMenu;
  bool adopted = false;
  std::vector<std::unique_ptr<Menu>> children;
  ~MenuState() {
    if (!adopted)
      delete peer;
  }
};
struct BarState {
  wxMenuBar* peer = new wxMenuBar;
  bool adopted = false;
  std::vector<std::unique_ptr<Menu>> items;
  ~BarState() {
    if (!adopted)
      delete peer;
  }
};
Menu::Menu() {
  Bridge::store(*this, new MenuState);
}
MenuBar::MenuBar() {
  Bridge::store(*this, new BarState);
}
wxMenu* Bridge::menu(const Menu& m) {
  return resource<MenuState>(m).peer;
}
wxMenuBar* Bridge::bar(const MenuBar& b) {
  return resource<BarState>(b).peer;
}
void Bridge::install(Frame& f, MenuBar* b) {
  resource<BarState>(*b).adopted = true;
  f.state_->bar.reset(b);
}
MenuBar* Bridge::installed(Frame& f) {
  return f.state_->bar.get();
}
int Menu::append(int id, const String& t) {
  return Bridge::menu(*this)->Append(id, toNative(t))->GetId();
}
void Menu::submenu(Menu* m, const String& t) {
  Bridge::menu(*this)->AppendSubMenu(Bridge::menu(*m), toNative(t));
  resource<MenuState>(*m).adopted = true;
  resource<MenuState>(*this).children.emplace_back(m);
}
void Menu::separator() {
  Bridge::menu(*this)->AppendSeparator();
}
size_t Menu::count() const {
  return Bridge::menu(*this)->GetMenuItemCount();
}
void Menu::on(Action a, Handler fn, int id) {
  connect(*Bridge::menu(*this), a, std::move(fn), id);
}
void MenuBar::append(Menu* m, const String& t) {
  Bridge::bar(*this)->Append(Bridge::menu(*m), toNative(t));
  resource<MenuState>(*m).adopted = true;
  resource<BarState>(*this).items.emplace_back(m);
}
int MenuBar::findMenu(const String& t) const {
  return Bridge::bar(*this)->FindMenu(toNative(t));
}
void MenuBar::remove(int i) {
  auto& state = resource<BarState>(*this);
  if (i < 0 || static_cast<size_t>(i) >= state.items.size())
    return;
  delete state.peer->Remove(i);
  state.items.erase(state.items.begin() + i);
}
}  // namespace simpleutils::gui::desktop
