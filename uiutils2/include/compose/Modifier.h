#pragma once
#include <compose/Theme.hpp>
#include <functional>
#include <string>
#include <utility>

namespace simpleutils::gui::compose {

struct EdgeInsets {
  int top = 0;
  int right = 0;
  int bottom = 0;
  int left = 0;
};

/// Fluent Compose-style modifier for layout, spacing and Bootstrap visual overrides.
/// Keys are optional; when present they let the reconciler preserve a control
/// when siblings are inserted, removed or reordered.
struct Modifier {
  EdgeInsets paddingValue{};
  bool hasPadding = false;
  int gapPx = 0;
  int widthPx = 0;
  int heightPx = 0;
  int minWidthPx = 0;
  int minHeightPx = 0;
  int weightValue = 0;
  bool fillWidth = false;
  bool fillHeight = false;
  bool isEnabled = true;
  std::string backgroundColor;
  std::string foregroundColor;
  std::string borderColor;
  int borderWidthPx = -1;
  int radiusPx = -1;
  std::string keyValue;
  bool readOnly = false;
  std::string stripeColor;
  bool alignLeft = false;
  int characterLimit = 0;
  bool focusInitially = false;
  std::function<void()> submit;
  Modifier& maxLength(int n) {
    characterLimit = n;
    return *this;
  }
  Modifier& autoFocus(bool value = true) {
    focusInitially = value;
    return *this;
  }
  Modifier& onSubmit(std::function<void()> action) {
    submit = std::move(action);
    return *this;
  }

  Modifier& padding(int all) {
    paddingValue.top = paddingValue.right = paddingValue.bottom =
        paddingValue.left = all;
    hasPadding = true;
    return *this;
  }
  Modifier& padding(int vertical, int horizontal) {
    paddingValue.top = paddingValue.bottom = vertical;
    paddingValue.left = paddingValue.right = horizontal;
    hasPadding = true;
    return *this;
  }
  Modifier& padding(int top, int right, int bottom, int left) {
    paddingValue.top = top;
    paddingValue.right = right;
    paddingValue.bottom = bottom;
    paddingValue.left = left;
    hasPadding = true;
    return *this;
  }
  /// Spacing between children of Column/Row containers.
  Modifier& gap(int pixels) {
    gapPx = pixels;
    return *this;
  }
  Modifier& width(int pixels) {
    widthPx = pixels;
    return *this;
  }
  Modifier& height(int pixels) {
    heightPx = pixels;
    return *this;
  }
  Modifier& size(int width, int height) {
    widthPx = width;
    heightPx = height;
    return *this;
  }
  Modifier& minWidth(int pixels) {
    minWidthPx = pixels;
    return *this;
  }
  Modifier& minHeight(int pixels) {
    minHeightPx = pixels;
    return *this;
  }
  Modifier& weight(int factor) {
    weightValue = factor;
    return *this;
  }
  Modifier& fillMaxWidth(bool value = true) {
    fillWidth = value;
    return *this;
  }
  Modifier& fillMaxHeight(bool value = true) {
    fillHeight = value;
    return *this;
  }
  Modifier& background(const Color& color) {
    backgroundColor = color.hex();
    return *this;
  }
  Modifier& background(const char* hex) {
    backgroundColor = hex ? hex : "";
    return *this;
  }
  Modifier& textColor(const Color& color) {
    foregroundColor = color.hex();
    return *this;
  }
  Modifier& textColor(const char* hex) {
    foregroundColor = hex ? hex : "";
    return *this;
  }
  Modifier& border(const Color& color, int width = 1) {
    borderColor = color.hex();
    borderWidthPx = width;
    return *this;
  }
  Modifier& border(const char* hex, int width = 1) {
    borderColor = hex ? hex : "";
    borderWidthPx = width;
    return *this;
  }
  Modifier& radius(int pixels) {
    radiusPx = pixels;
    return *this;
  }
  Modifier& enabled(bool value = true) {
    isEnabled = value;
    return *this;
  }
  Modifier& disabled() {
    isEnabled = false;
    return *this;
  }
  Modifier& key(const std::string& value) {
    keyValue = value;
    return *this;
  }
  Modifier& key(const char* value) {
    keyValue = value ? value : "";
    return *this;
  }
  Modifier& readonly(bool value = true) {
    readOnly = value;
    return *this;
  }
  Modifier& striped(const Color& color) {
    stripeColor = color.hex();
    return *this;
  }
  Modifier& striped(const char* hex) {
    stripeColor = hex ? hex : "";
    return *this;
  }
  Modifier& textAlignLeft(bool value = true) {
    alignLeft = value;
    return *this;
  }
  Modifier& fill() {
    fillWidth = true;
    fillHeight = true;
    return *this;
  }
};

}  // namespace simpleutils::gui::compose
