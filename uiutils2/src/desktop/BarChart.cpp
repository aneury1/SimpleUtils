#include <algorithm>
#include <uiutils/desktop/BarChart.hpp>
namespace simpleutils::gui::desktop {
BarChart::BarChart(Widget* p) : Panel(p) {
  setMinimum(Size(200, 150));
  buffered();
  on(Action::Paint, [this](Event&) {
    Surface s(this);
    s.background(Brush(background()));
    s.clear();
    if (values.empty())
      return;
    auto z = clientSize();
    int max = std::max(1, *std::max_element(values.begin(), values.end()));
    int step = std::max(1, z.x / int(values.size()));
    for (size_t i = 0; i < values.size(); ++i) {
      int h = std::max(0, z.y - 35) * values[i] / max;
      int x = int(i) * step + 8;
      s.stroke(noStroke);
      s.fill(Brush(barColor));
      s.rect(x, z.y - 25 - h, std::max(1, step - 16), h);
      s.textColor(textColor);
      s.text(std::to_string(values[i]), x, std::max(0, z.y - 42 - h));
      s.text(std::to_string(int(i) - int(values.size()) + 1) + "d", x,
             z.y - 20);
    }
  });
}
void BarChart::setValues(std::vector<int> v) {
  values = std::move(v);
  redraw();
}
}  // namespace simpleutils::gui::desktop
