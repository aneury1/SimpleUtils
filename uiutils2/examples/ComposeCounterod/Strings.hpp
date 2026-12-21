#pragma once
#include <simpleutils/Message.h>

namespace counter::strings {
inline constexpr int kTitle = 9100;
inline constexpr int kCounter = 9101;
inline constexpr int kIncrement = 9102;
inline constexpr int kReset = 9103;

inline void registerStrings() {
  simpleutils::Message::registerStrings({
      {kTitle, "simpleutils Compose"},
      {kCounter, "Contador: {0}"},
      {kIncrement, "Incrementar"},
      {kReset, "Restablecer"},
  });
}
}  // namespace counter::strings
