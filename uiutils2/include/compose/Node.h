#pragma once
#include <compose/Modifier.h>
#include <compose/components/AlertDialog.h>
#include <compose/components/Card.h>
#include <compose/components/Image.h>
#include <compose/components/MenuBar.h>
#include <compose/components/Text.h>
#include <compose/time/TickSource.h>
#include <memory>
#include <vector>

namespace simpleutils::gui::compose {

enum class NodeKind {
  Column,
  Row,
  Card,
  Container,
  Text,
  Button,
  TextField,
  Checkbox,
  Choice,
  Divider,
  Spacer,
  Badge,
  Alert,
  ProgressBar,
  Table,
  Scroll,
  Tabs,
  Image,
  MenuBar,
  IntegerField,
  Drawing,
  AlertDialog
};

/// Immutable description node produced by a Composition. The native backend
/// reconciles this tree against native controls by key/position and kind.
struct DrawingSpec;
struct Node {
  std::shared_ptr<DrawingSpec> drawing;
  int minimum = 0, maximum = 0, step = 1;
  NodeKind kind = NodeKind::Column;
  std::string key;
  std::string text;
  std::string value;
  std::string placeholder;
  bool checked = false;
  bool password = false;
  bool multiline = false;
  bool readOnly = false;
  bool outline = false;
  Variant variant = Variant::Primary;
  ButtonSize buttonSize = ButtonSize::Medium;
  TextStyle textStyle = TextStyle::Body;
  Modifier modifier;
  std::vector<Node> children;
  std::vector<std::string> options;
  int selected = -1;
  int progress = 0;
  int progressMax = 100;
  std::vector<std::string> headers;
  std::vector<std::vector<std::string>> rows;
  int selectedRow = -1;
  bool multiSelect = false;
  std::vector<int> selectedRows;
  std::string binary;
  int imageWidth = 0;
  int imageHeight = 0;
  ImageSourceKind imageSourceKind = ImageSourceKind::EncodedBytes;
  ContentScale imageContentScale = ContentScale::Fit;
  bool imageShowPlaceholder = true;
  std::vector<MenuSpec> menus;
  bool hasTheme = false;
  Theme theme;
  std::function<void()> onClick;
  std::function<void(const std::string&)> onValueChange;
  std::function<void(bool)> onCheckedChange;
  std::function<void(int)> onSelectionChange;
  std::function<void(int)> onRowSelected;
  std::function<void(const std::vector<int>&)> onSelectionChanged;
  std::function<void(int)> onRowActivated;

  CardOptions cardOptions;

  // Root-owned tick declarations; shared handles keep sources alive through sync.
  std::vector<detail::TickSourcePtr> tickSources;

  // Detached modal trees live here, not in the host window's layout.
  std::vector<Node> dialogs;
  AlertDialogOptions alertDialogOptions;
  std::function<void()> onDismissRequest;

  const Node* find(const std::string& wanted) const noexcept {
    if (!wanted.empty() && key == wanted)
      return this;
    for (const auto& child : children)
      if (const Node* found = child.find(wanted))
        return found;
    for (const auto& dialog : dialogs)
      if (const Node* found = dialog.find(wanted))
        return found;
    return nullptr;
  }
};

}  // namespace simpleutils::gui::compose
