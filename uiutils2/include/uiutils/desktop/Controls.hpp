#pragma once
#include <uiutils/desktop/Drawing.hpp>
#include <utility>
namespace simpleutils::gui::desktop {
struct Event {
  Action action;
  int key = 0, unicode = 0;
  long row = -1;
  Point position;
  bool ctrl = false, alt = false, shift = false, vetoable = false;
  bool propagate = false, vetoed = false;
  void skip() { propagate = true; }
  void veto() { vetoed = vetoable; }
};
using Handler = std::function<void(Event&)>;
class Layout;
class Menu;
class MenuBar;
/// A child made with make<T> has the lifetime of its parent. Scoped modals remain caller-owned.
class UIUTILS_API Widget {
  friend struct Bridge;
  struct State;
  std::unique_ptr<State> state_;

 protected:
  Widget();

 public:
  virtual ~Widget();
  Widget(const Widget&) = delete;
  Widget& operator=(const Widget&) = delete;
  virtual void onEvent(Event&) {}
  virtual void applyStyle(const Color& base, const Color& text, const Font&);
  virtual bool validate() const { return true; }
  void on(Action, Handler, int command = id::Auto);
  template <class T>
  void on(Action action, void (T::*fn)(Event&), T* owner) {
    on(action, [owner, fn](Event& e) { (owner->*fn)(e); });
  }
  template <class T, class... Args>
  T* add(Args&&... args);
  void manageLifetime();
  void defer(std::function<void()>);
  void setLayout(Layout*);
  void setLayoutAndFit(Layout*);
  Layout* layout() const;
  void setMargin(int);
  void arrange();
  void fit();
  void focus();
  bool focused() const;
  void setMinimum(Size);
  int minWidth() const;
  void setSize(int, int);
  void setSize(Size);
  void setSize(Rect);
  Size size() const;
  Size bestSize() const;
  Size clientSize() const;
  Size dpi() const;
  int charHeight() const;
  Rect bounds() const;
  int dip(int) const;
  Size dip(Size) const;
  void setLabel(const String&);
  void name(const String&);
  void setFont(const Font&);
  Font font() const;
  void background(Color);
  void foreground(Color);
  Color background() const;
  void enable(bool = true);
  void disable() { enable(false); }
  void show(bool = true);
  void hide() { show(false); }
  bool shown() const;
  void redraw(bool erase = true);
  void freeze();
  void thaw();
  void buffered();
  void hand(bool);
  void tooltip(const String&);
  String tooltip() const;
  void clearTooltip();
  void popup(Menu*);
  void close(bool force = false);
  void raise();
  void center();
  void centerParent();
  void centerScreen();
  Point toClient(Point) const;
  Widget* parent() const;
  std::vector<Widget*> children() const;
  Widget* find(int);
  bool isInput() const;
  static int nextId();
  int commandId() const;
};
template <class T, class... Args>
T* make(Args&&... args) {
  auto* value = new T(std::forward<Args>(args)...);
  value->manageLifetime();
  return value;
}
template <class T, class... Args>
T* Widget::add(Args&&... args) {
  return make<T>(this, std::forward<Args>(args)...);
}
enum class Axis { Vertical, Horizontal };
class UIUTILS_API Layout {
  friend class Widget;
  friend struct Bridge;
  struct State;
  std::unique_ptr<State> state_;

 protected:
  Layout();

 public:
  virtual ~Layout();
  void add(Widget*, int weight = 0, Options opts = 0, int gap = 0);
  void add(Layout*, int weight = 0, Options opts = 0, int gap = 0);
  void insert(int, Layout*, int weight = 0, Options opts = 0, int gap = 0);
  void insert(int, Widget*, int weight = 0, Options opts = 0, int gap = 0);
  void gap(int);
  void spring(int = 1);
  void clear(bool destroyChildren = false);
  void arrange();
  void show(Widget*, bool);
};
struct UIUTILS_API Stack : Layout {
  explicit Stack(Axis);
};
struct UIUTILS_API Flow : Layout {
  explicit Flow(Axis = Axis::Horizontal);
};
struct UIUTILS_API Grid : Layout {
  Grid(int, int, int);
};
struct UIUTILS_API FlexGrid : Layout {
  FlexGrid(int, int, int);
  void growColumn(int, int = 0);
};
struct UIUTILS_API Panel : Widget {
  explicit Panel(Widget*, int = id::Auto, Point = {}, Size = {}, Options = 0);
};
class UIUTILS_API Scroller : public Widget {
 public:
  explicit Scroller(Widget*, int = id::Auto, Point = {}, Size = {},
                    Options = style::VerticalScroll);
  void scrollRate(int, int);
  void scroll(int, int);
  Point scrollPosition() const;
  void scrollbars(bool, bool);
  Point toContent(Point) const;
  Point fromContent(Point) const;
  void virtualSize(int, int);
  void fitContent();
  void prepare(Surface&);
};
class UIUTILS_API Frame : public Widget {
 public:
  Frame(Widget*, int, const String&, Point = {}, Size = {});
  void setTitle(const String&);
  void setMenuBar(MenuBar*);
  MenuBar* menuBar() const;
};
class UIUTILS_API Dialog : public Widget {
 protected:
  Dialog() = default;

 public:
  Dialog(Widget*, int, const String&, Point = {}, Size = {}, Options = 0);
  virtual int run();
  void finish(int);
  void escapeId(int);
  void escapeShortcut(int);
  Layout* buttons(Options);
};
struct UIUTILS_API Label : Widget {
  Label(Widget*, int, const String&, Point = {}, Size = {}, Options = 0);
  void wrap(int);
};
struct UIUTILS_API Picture : Widget {
  Picture(Widget*, int, const Bitmap&);
};
struct UIUTILS_API Divider : Widget {
  explicit Divider(Widget*, int = id::Auto);
};
struct UIUTILS_API Button : Widget {
  Button(Widget*, int, const String&, Point = {}, Size = {}, Options = 0);
  void makeDefault();
};
struct UIUTILS_API TextField : Widget {
  TextField(Widget*, int = id::Auto, const String& value = {}, Point = {},
            Size = {}, Options = 0);
  void clear() { setValue({}); }
  String value() const;
  void setValue(const String&);
  void replaceText(const String&);
  void writeText(const String&);
  void hint(const String&);
  void editable(bool);
  void maxLength(unsigned long);
  void selectAll();
  bool empty() const;
};
struct UIUTILS_API Checkbox : Widget {
  Checkbox(Widget*, int, const String&);
  bool value() const;
  void setValue(bool);
};
struct UIUTILS_API IntegerField : Widget {
  IntegerField(Widget*, int, int minimum, int maximum, int value);
  int value() const;
  void setValue(int);
  void increment(int);
};
struct UIUTILS_API ProgressBar : Widget {
  ProgressBar(Widget*, int, int, Point = {}, Size = {});
  void setValue(int);
};
struct UIUTILS_API FileField : Widget {
  FileField(Widget*, int, const String&, const String&, const String&,
            Point = {}, Size = {}, Options = 0);
  String path() const;
};
class UIUTILS_API Items : public Widget {
 public:
  int append(const String&);
  void clear();
  unsigned count() const;
  int selection() const;
  void select(int);
  String selectedText() const;
};
struct UIUTILS_API Choice : Items {
  explicit Choice(Widget*, int = id::Auto);
};
struct UIUTILS_API List : Items {
  explicit List(Widget*, int = id::Auto);
};
struct UIUTILS_API CheckList : Items {
  explicit CheckList(Widget*, int = id::Auto, Point = {}, Size = {});
  void check(int, bool = true);
  bool checked(int) const;
};
struct UIUTILS_API Tabs : Widget {
  explicit Tabs(Widget*, int = id::Auto);
  void select(int);
  void addPage(Widget*, const String&, bool = false);
};
class UIUTILS_API Table : public Widget {
 public:
  Table(Widget*, int, Point = {}, Size = {}, Options = 0);
  void column(const String&, int);
  void columnWidth(int, int);
  int count() const;
  long insertRow(long, const String&);
  void clearRows();
  void cell(long, int, const String&);
  void rowBackground(long, Color);
  void rowColor(long, Color);
  long nextSelected(long) const;
  void selectRow(long, bool = true);
  int selectedCount() const;
  void ensureVisible(long);
  bool cellBounds(long, int, Rect&);
};
class UIUTILS_API Menu : public Resource {
 public:
  Menu();
  int append(int, const String&);
  void submenu(Menu*, const String&);
  void separator();
  size_t count() const;
  void on(Action, Handler, int command = id::Auto);
};
class UIUTILS_API MenuBar : public Resource {
 public:
  MenuBar();
  void append(Menu*, const String&);
  int findMenu(const String&) const;
  void remove(int);
};
}  // namespace simpleutils::gui::desktop
