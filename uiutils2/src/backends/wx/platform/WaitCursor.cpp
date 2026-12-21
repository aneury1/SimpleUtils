#include <compose/platform/WaitCursor.h>
#include "../WxCommon.h"

namespace simpleutils::gui::compose {

using namespace wxbackend;

WaitCursor::WaitCursor() {
  wxBeginBusyCursor();
}
WaitCursor::~WaitCursor() {
  wxEndBusyCursor();
}

}  // namespace simpleutils::gui::compose
