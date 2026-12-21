#pragma once
#include <compose/Node.h>
#include <compose/State.h>
#include <map>
#include <set>
#include <stdexcept>
#include <typeindex>

namespace simpleutils::gui::compose {

class ST_COMPOSE_API Composition {
 public:
  using Composable = std::function<void(Composer&)>;

  explicit Composition(Composable root = {});
  ~Composition();
  Composition(const Composition&) = delete;
  Composition& operator=(const Composition&) = delete;

  /// Optional callback used to post a recomposition (for example through the native event loop).
  void setScheduler(std::function<void()> scheduler);
  /// Mark the description tree stale.
  void invalidate();
  /// Rebuild the tree, retrying if a tracked state changes during the pass.
  void render();

  bool dirty() const noexcept { return dirty_; }
  const Node& tree() const noexcept { return tree_; }
  std::size_t renderCount() const noexcept { return renders_; }
  static constexpr int listRenderLimit = 1000;

 private:
  friend class Composer;
  friend class StateBase;
  friend void detail::trackState(StateBase& state);
  friend void detail::notifyState(StateBase& state);

  struct Remembered {
    std::type_index type = typeid(void);
    std::shared_ptr<StateBase> state;
  };

  void track(StateBase& state);
  void dropState(StateBase* state);
  std::shared_ptr<StateBase> rememberState(
      const std::string& key, std::type_index type,
      const std::function<std::shared_ptr<StateBase>()>& factory);
  void notifyDirty();

  Composable composable_;
  std::function<void()> scheduler_;
  Node tree_;
  std::map<std::string, Remembered> remembered_;
  std::vector<StateBase*> dependencies_;
  std::vector<StateBase*> nextDependencies_;
  std::set<std::string> usedKeys_;
  bool dirty_ = true;
  bool rendering_ = false;
  bool scheduled_ = false;
  std::size_t renders_ = 0;
};

}  // namespace simpleutils::gui::compose
