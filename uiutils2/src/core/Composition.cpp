#include <compose/Composer.h>
#include <algorithm>
#include <exception>
#include <sstream>

namespace simpleutils::gui::compose {

namespace {
template <class T>
void erasePointer(std::vector<T*>& items, T* value) {
  items.erase(std::remove(items.begin(), items.end(), value), items.end());
}
}  // namespace

Composition::Composition(Composable root) : composable_(std::move(root)) {}

Composition::~Composition() {
  for (StateBase* state : dependencies_)
    erasePointer(state->observers_, this);
  for (StateBase* state : nextDependencies_)
    erasePointer(state->observers_, this);
  if (detail::currentComposition() == this)
    detail::setCurrentComposition(nullptr);
}

void Composition::setScheduler(std::function<void()> scheduler) {
  scheduler_ = std::move(scheduler);
  if (!dirty_ && scheduler_)
    scheduled_ = false;
}

void Composition::invalidate() {
  if (rendering_) {
    dirty_ = true;
    return;
  }
  notifyDirty();
}

void Composition::notifyDirty() {
  if (rendering_) {
    dirty_ = true;
    return;
  }
  if (dirty_)
    return;
  dirty_ = true;
  if (scheduler_ && !scheduled_) {
    scheduled_ = true;
    try {
      scheduler_();
    } catch (...) {
      scheduled_ = false;
      throw;
    }
  }
}

void Composition::track(StateBase& state) {
  if (!rendering_)
    return;
  if (std::find(nextDependencies_.begin(), nextDependencies_.end(), &state) ==
      nextDependencies_.end()) {
    nextDependencies_.push_back(&state);
    if (std::find(state.observers_.begin(), state.observers_.end(), this) ==
        state.observers_.end())
      state.observers_.push_back(this);
  }
}

void Composition::dropState(StateBase* state) {
  erasePointer(dependencies_, state);
  erasePointer(nextDependencies_, state);
}

std::shared_ptr<StateBase> Composition::rememberState(
    const std::string& key, std::type_index type,
    const std::function<std::shared_ptr<StateBase>()>& factory) {
  auto found = remembered_.find(key);
  if (found == remembered_.end()) {
    Remembered entry;
    entry.type = type;
    entry.state = factory();
    found = remembered_.emplace(key, std::move(entry)).first;
  } else if (found->second.type != type) {
    throw std::logic_error("Composition: remembered key '" + key +
                           "' changed type.");
  }
  return found->second.state;
}

void Composition::render() {
  if (rendering_) {
    dirty_ = true;
    return;
  }

  struct Guard {
    Composition& self;
    bool committed = false;
    ~Guard() {
      self.rendering_ = false;
      if (!committed) {
        // Drop observers added by an unfinished pass; committed
        // dependencies stay untouched so the previous tree remains live.
        for (StateBase* state : self.nextDependencies_) {
          if (std::find(self.dependencies_.begin(), self.dependencies_.end(),
                        state) == self.dependencies_.end())
            erasePointer(state->observers_, &self);
        }
        self.nextDependencies_.clear();
        self.dirty_ = true;
      }
      if (detail::currentComposition() == &self)
        detail::setCurrentComposition(nullptr);
    }
  } guard{*this};

  rendering_ = true;
  dirty_ = false;
  scheduled_ = false;

  for (int pass = 0;; ++pass) {
    if (pass >= listRenderLimit) {
      std::ostringstream message;
      message << "Composition: recomposition did not stabilize after "
              << listRenderLimit
              << " passes. A state is probably written during every render.";
      throw std::runtime_error(message.str());
    }

    nextDependencies_.clear();
    usedKeys_.clear();
    dirty_ = false;

    Node next;
    next.kind = NodeKind::Column;
    next.key = "root";

    Composer composer(*this, next);
    detail::setCurrentComposition(this);
    try {
      if (composable_)
        composable_(composer);
    } catch (...) {
      detail::setCurrentComposition(nullptr);
      throw;
    }
    detail::setCurrentComposition(nullptr);

    // A state may have changed while this pass was running. Keep the new
    // dependency set and render again until the tree is stable.
    if (dirty_) {
      for (StateBase* state : dependencies_) {
        if (std::find(nextDependencies_.begin(), nextDependencies_.end(),
                      state) == nextDependencies_.end())
          erasePointer(state->observers_, this);
      }
      dependencies_ = nextDependencies_;
      nextDependencies_.clear();
      continue;
    }

    for (StateBase* state : dependencies_) {
      if (std::find(nextDependencies_.begin(), nextDependencies_.end(),
                    state) == nextDependencies_.end())
        erasePointer(state->observers_, this);
    }
    // New observers were attached during track(); just commit the list.
    dependencies_ = nextDependencies_;
    nextDependencies_.clear();

    for (auto it = remembered_.begin(); it != remembered_.end();) {
      if (usedKeys_.find(it->first) == usedKeys_.end())
        it = remembered_.erase(it);
      else
        ++it;
    }

    tree_ = std::move(next);
    ++renders_;
    dirty_ = false;
    scheduled_ = false;
    guard.committed = true;
    return;
  }
}

}  // namespace simpleutils::gui::compose
