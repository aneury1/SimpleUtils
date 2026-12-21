#pragma once
#include <compose/Export.hpp>
#include <memory>
#include <utility>
#include <vector>

namespace simpleutils::gui::compose {

class Composition;
class Composer;

class StateBase;

namespace detail {
ST_COMPOSE_API Composition* currentComposition() noexcept;
ST_COMPOSE_API void setCurrentComposition(Composition* composition) noexcept;
ST_COMPOSE_API void trackState(StateBase& state);
ST_COMPOSE_API void notifyState(StateBase& state);
}  // namespace detail

/// Base of observable cells. Observers are the compositions currently reading
/// the cell while rendering. Destroying a cell detaches it from those compositions.
class ST_COMPOSE_API StateBase {
  friend class Composition;
  friend void detail::notifyState(StateBase& state);
  std::vector<Composition*> observers_;

 public:
  StateBase() = default;
  StateBase(const StateBase&) = delete;
  StateBase& operator=(const StateBase&) = delete;
  virtual ~StateBase();
};

template <class T>
class StateCell final : public StateBase {
 public:
  explicit StateCell(T initial = {}) : value_(std::move(initial)) {}
  T value_;
};

/// Copyable handle to an observable value. Reads inside a render register a
/// dependency; writes invalidate every composition subscribed to the cell.
template <class T>
class State {
 public:
  State() = default;
  explicit State(T initial)
      : cell_(std::make_shared<StateCell<T>>(std::move(initial))) {}
  explicit State(std::shared_ptr<StateCell<T>> cell) : cell_(std::move(cell)) {}

  bool valid() const noexcept { return static_cast<bool>(cell_); }
  const T& get() const {
    if (cell_)
      detail::trackState(*cell_);
    static const T empty{};
    return cell_ ? cell_->value_ : empty;
  }
  const T& value() const noexcept {
    static const T empty{};
    return cell_ ? cell_->value_ : empty;
  }
  void set(T next) const {
    if (!cell_ || cell_->value_ == next)
      return;
    cell_->value_ = std::move(next);
    detail::notifyState(*cell_);
  }
  template <class F>
  void update(F&& transform) const {
    if (cell_)
      set(transform(cell_->value_));
  }

 private:
  std::shared_ptr<StateCell<T>> cell_;
};

}  // namespace simpleutils::gui::compose
