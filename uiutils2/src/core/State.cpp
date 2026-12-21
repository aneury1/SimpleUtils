#include <compose/Composition.h>
#include <algorithm>

namespace simpleutils::gui::compose {

namespace {
Composition*& activeComposition() {
  static thread_local Composition* active = nullptr;
  return active;
}
}  // namespace

namespace detail {
Composition* currentComposition() noexcept {
  return activeComposition();
}
void setCurrentComposition(Composition* composition) noexcept {
  activeComposition() = composition;
}
void trackState(StateBase& state) {
  if (Composition* composition = activeComposition())
    composition->track(state);
}
void notifyState(StateBase& state) {
  // Copy the observer list: a callback may detach or destroy an observer.
  const auto observers = state.observers_;
  for (Composition* composition : observers) {
    if (std::find(state.observers_.begin(), state.observers_.end(),
                  composition) != state.observers_.end())
      composition->notifyDirty();
  }
}
}  // namespace detail

StateBase::~StateBase() {
  const auto observers = observers_;
  for (Composition* composition : observers)
    composition->dropState(this);
  observers_.clear();
}

}  // namespace simpleutils::gui::compose
