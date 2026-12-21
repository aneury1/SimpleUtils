#pragma once
#include <compose/themes/Arctic.h>
#include <compose/themes/Bootstrap5.h>
#include <compose/themes/Coral.h>
#include <compose/themes/Forest.h>
#include <compose/themes/Graphite.h>
#include <compose/themes/HighContrastDark.h>
#include <compose/themes/HighContrastLight.h>
#include <compose/themes/Lavender.h>
#include <compose/themes/Midnight.h>
#include <compose/themes/Monochrome.h>
#include <compose/themes/Nordic.h>
#include <compose/themes/Ocean.h>
#include <compose/themes/Rose.h>
#include <compose/themes/Sandstone.h>
#include <compose/themes/Slate.h>
#include <compose/themes/Solar.h>
#include <compose/themes/Terminal.h>
#include <array>
#include <stdexcept>
#include <string_view>

namespace simpleutils::gui::compose {

enum class ThemeId {
  Bootstrap5,
  Arctic,
  Midnight,
  Nordic,
  Graphite,
  Ocean,
  Forest,
  Sandstone,
  Rose,
  Lavender,
  Solar,
  Slate,
  HighContrastLight,
  HighContrastDark,
  Terminal,
  Coral,
  Monochrome
};

struct ThemePreset {
  ThemeId id;
  std::string_view name;
  Theme (*create)();
};

/// Preset registry. Each factory can also be used from its individual header.
struct Themes {
  static const std::array<ThemePreset, 17>& all() {
    static const std::array<ThemePreset, 17> entries{{
        {ThemeId::Bootstrap5, "Bootstrap 5", &themes::Bootstrap5},
        {ThemeId::Arctic, "Arctic", &themes::Arctic},
        {ThemeId::Midnight, "Midnight", &themes::Midnight},
        {ThemeId::Nordic, "Nordic", &themes::Nordic},
        {ThemeId::Graphite, "Graphite", &themes::Graphite},
        {ThemeId::Ocean, "Ocean", &themes::Ocean},
        {ThemeId::Forest, "Forest", &themes::Forest},
        {ThemeId::Sandstone, "Sandstone", &themes::Sandstone},
        {ThemeId::Rose, "Rose", &themes::Rose},
        {ThemeId::Lavender, "Lavender", &themes::Lavender},
        {ThemeId::Solar, "Solar", &themes::Solar},
        {ThemeId::Slate, "Slate", &themes::Slate},
        {ThemeId::HighContrastLight, "High Contrast Light",
         &themes::HighContrastLight},
        {ThemeId::HighContrastDark, "High Contrast Dark",
         &themes::HighContrastDark},
        {ThemeId::Terminal, "Terminal", &themes::Terminal},
        {ThemeId::Coral, "Coral", &themes::Coral},
        {ThemeId::Monochrome, "Monochrome", &themes::Monochrome},
    }};
    return entries;
  }
  static Theme get(ThemeId id) {
    for (const auto& entry : all())
      if (entry.id == id)
        return entry.create();
    throw std::invalid_argument("Unknown theme ID");
  }
  static Theme byName(std::string_view name) {
    for (const auto& entry : all())
      if (entry.name == name)
        return entry.create();
    throw std::invalid_argument("Unknown theme name");
  }
};

}  // namespace simpleutils::gui::compose
