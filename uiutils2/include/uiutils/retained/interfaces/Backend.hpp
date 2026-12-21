#pragma once
#include <uiutils/retained/Theme.hpp>
namespace simpleutils::gui::retained {
class UIUTILS_API Component;
class UIUTILS_API Window;
enum class Change { Style, Content, Layout, State, Focus, Close };
/// Non-owning attachment. Backends must detach before the component tree is destroyed.
class Backend {
 public:
  virtual ~Backend() = default;
  virtual void create(Component& node) = 0;
  virtual void update(Component& node, Change what) = 0;
  virtual void release(Component& node) noexcept = 0;
};
}  // namespace simpleutils::gui::retained
