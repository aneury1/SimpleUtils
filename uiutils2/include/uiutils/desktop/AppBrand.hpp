#pragma once
#include <uiutils/desktop/BusinessTheme.hpp>
namespace simpleutils::gui::desktop::business {
enum class Brand { Accounting, Fitness };
class AppBrand : public Panel {
  Brand kind;
  int& theme;

 public:
  AppBrand(Widget* parent, Brand brand, int& activeTheme)
      : Panel(parent), kind(brand), theme(activeTheme) {
    setMinimum(Size(220, 72));
    buffered();
    on(Action::Paint, [this](Event&) {
      ::simpleutils::gui::desktop::Surface s(this);
      s.background(Brush(Color(color(theme, Sidebar))));
      s.clear();
      s.stroke(noStroke);
      s.fill(Brush(Color(color(theme, Accent))));
      s.rounded(10, 12, 42, 42, 9);
      auto ink = Color(color(theme, OnAccent));
      s.stroke(Pen(ink, 3));
      if (kind == Brand::Fitness) {
        s.line(19, 33, 43, 33);
        s.line(23, 23, 23, 43);
        s.line(39, 23, 39, 43);
        s.line(18, 28, 18, 38);
        s.line(44, 28, 44, 38);
      } else {
        s.stroke(noStroke);
        s.fill(Brush(ink));
        s.rounded(20, 19, 22, 28, 3);
        s.fill(Brush(Color(color(theme, Accent))));
        s.rect(24, 23, 14, 6);
        for (int y = 0; y < 2; ++y)
          for (int x = 0; x < 3; ++x)
            s.rect(24 + x * 5, 33 + y * 6, 3, 3);
      }
      s.textColor(Color(color(theme, SidebarText)));
      s.setFont(Font(20).bold(true));
      s.text(kind == Brand::Fitness ? "FitDesk" : "Simple", 62, 12);
      s.setFont(Font(9).bold(true));
      s.text(kind == Brand::Fitness ? "ENTRENAMIENTO" : "CONTABILIDAD", 62, 39);
    });
  }
};
}  // namespace simpleutils::gui::desktop::business
