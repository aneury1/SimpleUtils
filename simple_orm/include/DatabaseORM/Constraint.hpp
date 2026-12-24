#pragma once

#include <cstdint>

enum class Constraint : std::uint32_t {
  None = 0,
  PrimaryKey = 1U << 0U,
  AutoIncrement = 1U << 1U,
  NotNull = 1U << 2U,
  Unique = 1U << 3U
};

inline Constraint operator|(Constraint left, Constraint right) {
  return static_cast<Constraint>(static_cast<std::uint32_t>(left) |
                                 static_cast<std::uint32_t>(right));
}

inline Constraint operator&(Constraint left, Constraint right) {
  return static_cast<Constraint>(static_cast<std::uint32_t>(left) &
                                 static_cast<std::uint32_t>(right));
}

inline bool HasConstraint(Constraint value, Constraint constraint) {
  return (value & constraint) != Constraint::None;
}
