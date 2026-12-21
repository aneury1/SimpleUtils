#pragma once
#include <uiutils/desktop/Desktop.hpp>
namespace simpleutils::gui::desktop {
class UIUTILS_API BarChart : public Panel {
  std::vector<int> values;
  Color barColor{"#10B981"}, textColor{"#DDDDDD"};

 public:
  explicit BarChart(Widget* parent);
  void setColors(Color bar, Color text) {
    barColor = bar;
    textColor = text;
    redraw();
  }
  void setValues(std::vector<int> v);
};
}  // namespace simpleutils::gui::desktop
