#include <compose/Theme.hpp>

namespace simpleutils::gui::compose {

Theme Theme::bootstrap() {
  return Theme{};
}

VariantPalette Theme::palette(Variant variant) const {
  VariantPalette result;
  switch (variant) {
    case Variant::Primary:
      result = {Color{"#0d6efd"}, Color{"#0b5ed7"}, Color{"#0a58ca"},
                Color{"#ffffff"}, Color{"#cfe2ff"}, Color{"#b6d4fe"},
                Color{"#084298"}, Color{"#0d6efd"}};
      break;
    case Variant::Secondary:
      result = {Color{"#6c757d"}, Color{"#5c636a"}, Color{"#565e64"},
                Color{"#ffffff"}, Color{"#e2e3e5"}, Color{"#d3d6d8"},
                Color{"#41464b"}, Color{"#6c757d"}};
      break;
    case Variant::Success:
      result = {Color{"#198754"}, Color{"#157347"}, Color{"#146c43"},
                Color{"#ffffff"}, Color{"#d1e7dd"}, Color{"#badbcc"},
                Color{"#0f5132"}, Color{"#198754"}};
      break;
    case Variant::Danger:
      result = {Color{"#dc3545"}, Color{"#bb2d3b"}, Color{"#b02a37"},
                Color{"#ffffff"}, Color{"#f8d7da"}, Color{"#f5c2c7"},
                Color{"#842029"}, Color{"#dc3545"}};
      break;
    case Variant::Warning:
      result = {Color{"#ffc107"}, Color{"#ffca2c"}, Color{"#ffcd39"},
                Color{"#000000"}, Color{"#fff3cd"}, Color{"#ffecb5"},
                Color{"#664d03"}, Color{"#ffc107"}};
      break;
    case Variant::Info:
      result = {Color{"#0dcaf0"}, Color{"#31d2f2"}, Color{"#3dd5f3"},
                Color{"#000000"}, Color{"#cff4fc"}, Color{"#b6effb"},
                Color{"#055160"}, Color{"#0dcaf0"}};
      break;
    case Variant::Light:
      result = {Color{"#f8f9fa"}, Color{"#f9fafb"}, Color{"#f8f9fa"},
                Color{"#000000"}, Color{"#fcfcfd"}, Color{"#fdfdfe"},
                Color{"#636464"}, Color{"#f8f9fa"}};
      break;
    case Variant::Dark:
      result = {Color{"#212529"}, Color{"#1c1f23"}, Color{"#1a1d20"},
                Color{"#ffffff"}, Color{"#d3d3d4"}, Color{"#bcbebf"},
                Color{"#141619"}, Color{"#212529"}};
      break;
  }
  return result;
}

}  // namespace simpleutils::gui::compose
