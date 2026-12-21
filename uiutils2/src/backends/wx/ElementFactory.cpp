#include "Element.h"
#include "components/Alert.h"
#include "components/Badge.h"
#include "components/Button.h"
#include "components/Canvas.h"
#include "components/Card.h"
#include "components/Checkbox.h"
#include "components/Choice.h"
#include "components/Container.h"
#include "components/Divider.h"
#include "components/Image.h"
#include "components/IntegerField.h"
#include "components/ProgressBar.h"
#include "components/Spacer.h"
#include "components/Table.h"
#include "components/Tabs.h"
#include "components/Text.h"
#include "components/TextField.h"

namespace simpleutils::gui::compose::wxbackend {

std::unique_ptr<Element> createElement(wxWindow* parent, NodeKind kind,
                                       bool root, bool rootScroll) {
  switch (kind) {
    case NodeKind::Column:
    case NodeKind::Row:
    case NodeKind::Container:
    case NodeKind::Scroll:
      return createContainerElement(parent, kind, root, rootScroll);
    case NodeKind::Card:
      return createCardElement(parent, root, rootScroll);
    case NodeKind::Text:
      return createTextElement(parent, kind);
    case NodeKind::Button:
      return createButtonElement(parent, kind);
    case NodeKind::TextField:
      return createTextFieldElement(parent, kind);
    case NodeKind::Checkbox:
      return createCheckboxElement(parent, kind);
    case NodeKind::Drawing:
      return createCanvasElement(parent, kind);
    case NodeKind::IntegerField:
      return createIntegerFieldElement(parent, kind);
    case NodeKind::Choice:
      return createChoiceElement(parent, kind);
    case NodeKind::Divider:
      return createDividerElement(parent, kind);
    case NodeKind::Spacer:
      return createSpacerElement(parent, kind);
    case NodeKind::Badge:
      return createBadgeElement(parent, kind);
    case NodeKind::Alert:
      return createAlertElement(parent, kind);
    case NodeKind::ProgressBar:
      return createProgressBarElement(parent, kind);
    case NodeKind::Table:
      return createTableElement(parent, kind);
    case NodeKind::Tabs:
      return createTabsElement(parent, kind);
    case NodeKind::Image:
      return createImageElement(parent, kind);
    case NodeKind::MenuBar:
      return createSpacerElement(parent, kind);
    case NodeKind::AlertDialog:
      // Alert dialogs are detached from normal layout and owned by the
      // reconciler's modal host, never by a child sizer.
      throw std::logic_error("AlertDialog must be hosted as a modal window.");
  }
  throw std::logic_error("Unknown compose node kind.");
}

}  // namespace simpleutils::gui::compose::wxbackend
