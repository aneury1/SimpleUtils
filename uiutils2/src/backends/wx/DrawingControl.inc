// Included inside the native backend namespace.
class GraphicsScope final : public DrawScope {
  wxGraphicsContext& g;
  wxGraphicsPath convert(const VectorPath& path) {
    auto p = g.CreatePath();
    for (auto& a : path.segments) {
      switch (int(a[0])) {
        case 0:
          p.MoveToPoint(a[1], a[2]);
          break;
        case 1:
          p.AddLineToPoint(a[1], a[2]);
          break;
        case 2:
          p.AddQuadCurveToPoint(a[1], a[2], a[3], a[4]);
          break;
        case 3:
          p.AddCurveToPoint(a[1], a[2], a[3], a[4], a[5], a[6]);
          break;
        case 4:
          p.CloseSubpath();
          break;
      }
    }
    return p;
  }

 public:
  explicit GraphicsScope(wxGraphicsContext& gc) : g(gc) {}
  void push() override { g.PushState(); }
  void pop() override { g.PopState(); }
  void translate(double x, double y) override { g.Translate(x, y); }
  void scale(double x, double y) override { g.Scale(x, y); }
  void rotate(double x) override { g.Rotate(x); }
  void clip(double x, double y, double w, double h) override {
    g.Clip(x, y, w, h);
  }
  void stroke(const std::string& color, double width) override {
    if (color.empty())
      g.SetPen(*wxTRANSPARENT_PEN);
    else
      g.SetPen(g.CreatePen(
          wxGraphicsPenInfo(parseColor(color, *wxBLACK)).Width(width)));
  }
  void fill(const std::string& color) override {
    g.SetBrush(color.empty() ? *wxTRANSPARENT_BRUSH
                             : wxBrush(parseColor(color, *wxWHITE)));
  }
  void dashedStroke(const std::string& color, double width,
                    bool dotted) override {
    g.SetPen(g.CreatePen(
        wxGraphicsPenInfo(parseColor(color, *wxBLACK))
            .Width(width)
            .Style(dotted ? wxPENSTYLE_DOT : wxPENSTYLE_SHORT_DASH)));
  }
  void linearGradient(double x1, double y1, double x2, double y2,
                      const std::string& from, const std::string& to) override {
    g.SetBrush(g.CreateLinearGradientBrush(x1, y1, x2, y2,
                                           parseColor(from, *wxBLACK),
                                           parseColor(to, *wxWHITE)));
  }
  void radialGradient(double fx, double fy, double cx, double cy, double radius,
                      const std::string& from, const std::string& to) override {
    g.SetBrush(g.CreateRadialGradientBrush(fx, fy, cx, cy, radius,
                                           parseColor(from, *wxWHITE),
                                           parseColor(to, *wxBLACK)));
  }
  void setPointFont(int points, bool bold, bool monospace,
                    const std::string& color) override {
    g.SetFont(makeFont(points, bold, monospace), parseColor(color, *wxBLACK));
  }
  void rounded(double x, double y, double w, double h, double r) override {
    g.DrawRoundedRectangle(x, y, w, h, r);
  }
  void ellipse(double x, double y, double w, double h) override {
    g.DrawEllipse(x, y, w, h);
  }
  void line(double x, double y, double a, double b) override {
    g.StrokeLine(x, y, a, b);
  }
  void setFont(int pixels, int weight, const std::string& face,
               const std::string& color) override {
    wxFont f(wxFontInfo(11).Family(wxFONTFAMILY_SWISS));
    f.SetFractionalPointSize(pixels * 72. / std::max(72, wxGetDisplayPPI().y));
    if (!face.empty())
      f.SetFaceName(toWx(face));
    f.SetNumericWeight(100 * ((weight + 45) / 100));
    g.SetFont(f, parseColor(color, *wxBLACK));
  }
  void measure(const std::string& s, double* a, double* b) override {
    g.GetTextExtent(toWx(s), a, b);
  }
  void text(const std::string& s, double x, double y) override {
    g.DrawText(toWx(s), x, y);
  }
  void bitmap(const ImageData& im, double x, double y, double w,
              double h) override {
    if (!im.valid())
      return;
    wxImage image(im.width(), im.height(),
                  const_cast<unsigned char*>(im.pixels()),
                  const_cast<unsigned char*>(im.alpha()), true);
    g.DrawBitmap(wxBitmap(image), x, y, w, h);
  }
  void fillPath(const VectorPath& path) override { g.FillPath(convert(path)); }
  void strokePath(const VectorPath& path) override {
    g.StrokePath(convert(path));
  }
};
class DrawingControl final : public wxScrolledWindow {
  std::shared_ptr<DrawingSpec> spec;
  wxTextCtrl* editor = nullptr;
  bool dragging = false;
  void syncEditor() {
    auto& field = spec->viewport->editor;
    const auto bounds = field.bounds;
    if (!spec->onEdit || bounds.width <= 0 ||
        (!field.focused && !field.requestFocus && field.value.empty())) {
      if (editor && editor->IsShown())
        editor->Hide();
      return;
    }
    if (!editor) {
      editor = new EmbeddedTextEditor(this);
      editor->Bind(wxEVT_TEXT, [this](wxCommandEvent&) {
        auto keep = spec;
        if (keep->onEdit)
          keep->onEdit(fromWx(editor->GetValue()));
        Refresh(false);
      });
      for (auto event : {wxEVT_SET_FOCUS, wxEVT_KILL_FOCUS})
        editor->Bind(event, [this](wxFocusEvent& e) {
          spec->viewport->editor.focused = e.GetEventType() == wxEVT_SET_FOCUS;
          Refresh(false);
          e.Skip();
        });
    }
    auto pos = CalcScrolledPosition(wxPoint(bounds.x, bounds.y));
    wxRect rect(pos, wxSize(bounds.width, bounds.height));
    if (editor->GetRect() != rect)
      editor->SetSize(rect);
    auto font = makeFont(12, false);
    font.SetPixelSize({0, field.fontPixels});
    if (editor->GetFont() != font)
      editor->SetFont(font);
    editor->SetName(toWx(field.label));
    editor->SetBackgroundColour(
        parseColor(field.background, GetBackgroundColour()));
    editor->SetForegroundColour(
        parseColor(field.foreground, GetForegroundColour()));
    if (editor->GetValue() != toWx(field.value))
      editor->ChangeValue(toWx(field.value));
    editor->Show();
    if (field.requestFocus) {
      field.requestFocus = false;
      editor->SetFocus();
      if (field.selectAll)
        editor->SelectAll();
      else
        editor->SetInsertionPointEnd();
    }
  }
  void syncScroll() {
    auto& v = *spec->viewport;
    if (v.scrollTo.x >= 0 || v.scrollTo.y >= 0) {
      Scroll(v.scrollTo.x, v.scrollTo.y);
      v.scrollTo = {-1, -1};
    }
    Refresh(false);
  }

 public:
  explicit DrawingControl(wxWindow* parent)
      : wxScrolledWindow(
            parent, wxID_ANY, wxDefaultPosition, wxDefaultSize,
            wxVSCROLL | wxHSCROLL | wxWANTS_CHARS | wxBORDER_NONE) {
    SetBackgroundStyle(wxBG_STYLE_PAINT);
    SetScrollRate(12, 12);
    Bind(wxEVT_PAINT, [this](wxPaintEvent&) {
      wxAutoBufferedPaintDC dc(this);
      dc.SetBackground(wxBrush(GetBackgroundColour()));
      dc.Clear();
      if (!spec)
        return;
      auto& v = *spec->viewport;
      auto sz = GetClientSize();
      v.size = {sz.x, sz.y};
      v.density = FromDIP(100) / 100.;
      auto off = GetViewStart();
      v.offset = {off.x, off.y};
      std::unique_ptr<wxGraphicsContext> gc(wxGraphicsContext::Create(dc));
      if (!gc)
        return;
      GraphicsScope scope(*gc);
      scope.translate(-12 * off.x, -12 * off.y);
      spec->draw(scope);
      wxSize extent(v.extent.x, v.extent.y);
      if (extent != GetVirtualSize())
        SetVirtualSize(extent);
      syncEditor();
    });
    auto pointer = [this](wxMouseEvent& e) {
      if (!spec)
        return;
      auto keep = spec;
      auto xy = CalcUnscrolledPosition(e.GetPosition());
      Point p{xy.x, xy.y};
      if (e.Leaving())
        p = {-100, -100};
      if (dragging) {
        if (!e.Leaving() && keep->onDrag)
          keep->onDrag(p);
      } else if (e.LeftDown()) {
        if ((keep->onDrag || keep->onRelease) && !HasCapture()) {
          dragging = true;
          CaptureMouse();
        }
        SetFocus();
        if (keep->onPress)
          keep->onPress(p);
      } else if (keep->onMove) {
        keep->onMove(p);
        auto tip = toWx(keep->viewport->tooltip);
        if (tip != GetToolTipText()) {
          SetToolTip(tip);
          SetCursor(wxCursor(tip.empty() ? wxCURSOR_ARROW : wxCURSOR_HAND));
        }
      }
      syncScroll();
    };
    Bind(wxEVT_MOTION, pointer);
    Bind(wxEVT_LEAVE_WINDOW, pointer);
    Bind(wxEVT_LEFT_DOWN, pointer);
    Bind(wxEVT_LEFT_UP, [this](wxMouseEvent& e) {
      dragging = false;
      if (HasCapture())
        ReleaseMouse();
      if (!spec || !spec->onRelease)
        return;
      auto keep = spec;
      auto xy = CalcUnscrolledPosition(e.GetPosition());
      keep->onRelease({xy.x, xy.y});
      syncScroll();
    });
    Bind(wxEVT_MOUSE_CAPTURE_LOST,
         [this](wxMouseCaptureLostEvent&) { dragging = false; });
    Bind(wxEVT_LEFT_DCLICK, [this](wxMouseEvent& e) {
      if (!spec)
        return;
      auto keep = spec;
      auto xy = CalcUnscrolledPosition(e.GetPosition());
      if (keep->onDoubleClick)
        keep->onDoubleClick({xy.x, xy.y});
      else if (keep->onPress)
        keep->onPress({xy.x, xy.y});
      syncScroll();
    });
    Bind(wxEVT_CONTEXT_MENU, [this](wxContextMenuEvent&) {
      if (spec && spec->onContext)
        spec->onContext();
    });
    Bind(wxEVT_CHAR_HOOK, [this](wxKeyEvent& e) {
      if (!spec || !spec->onKey) {
        e.Skip();
        return;
      }
      int k = e.GetKeyCode();
      switch (k) {
        case WXK_UP:
          k = key::Up;
          break;
        case WXK_DOWN:
          k = key::Down;
          break;
        case WXK_NUMPAD_ENTER:
          k = key::Enter;
          break;
        case WXK_NUMPAD_ADD:
          k = '+';
          break;
        case WXK_NUMPAD_SUBTRACT:
          k = '-';
          break;
      }
      if (editor && editor->HasFocus()) {
        if (k == key::Enter && spec->onSubmit) {
          auto keep = spec;
          keep->onSubmit();
          return;
        }
        if (k == key::Escape)
          SetFocus();
        else if (k != key::Up && k != key::Down && !e.ControlDown()) {
          e.Skip();
          return;
        }
      }
      KeyEvent ev{k, e.ControlDown(), e.ShiftDown(), e.AltDown()};
      auto keep = spec;
      keep->onKey(ev);
      if (!ev.handled)
        e.Skip();
      syncScroll();
    });
    Bind(wxEVT_SIZE, [this](wxSizeEvent& e) {
      Refresh(false);
      e.Skip();
    });
  }
  void apply(const Node& n, const Theme&, const wxColour& bg, bool enabled) {
    bool first = !spec;
    spec = n.drawing;
    addWindowConstraint(this, n.modifier);
    Enable(enabled);
    SetBackgroundColour(bg);
    if (first)
      SetFocus();
    syncScroll();
  }
};
