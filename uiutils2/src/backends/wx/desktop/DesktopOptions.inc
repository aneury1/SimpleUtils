namespace id {
const int Auto = wxID_ANY;
const int Accept = wxID_OK;
const int Cancel = wxID_CANCEL;
const int None = wxID_NONE;
const int Yes = wxID_YES;
const int Home = wxID_HOME;
const int About = wxID_ABOUT;
const int Quit = wxID_EXIT;
const int Preferences = wxID_PREFERENCES;
const int Close = wxID_CLOSE;
}  // namespace id
namespace key {
const int Escape = WXK_ESCAPE;
const int Enter = WXK_RETURN;
const int Tab = WXK_TAB;
const int KeypadEnter = WXK_NUMPAD_ENTER;
const int KeypadPlus = WXK_NUMPAD_ADD;
const int KeypadMinus = WXK_NUMPAD_SUBTRACT;
const int Space = WXK_SPACE;
const int Up = WXK_UP;
const int Down = WXK_DOWN;
const int NoKey = WXK_NONE;
}  // namespace key
long flags(Options mode) {
  long out = 0;
  if (mode & style::Fill)
    out |= wxEXPAND;
  if (mode & style::Top)
    out |= wxTOP;
  if (mode & style::Left)
    out |= wxLEFT;
  if (mode & style::Right)
    out |= wxRIGHT;
  if (mode & style::Bottom)
    out |= wxBOTTOM;
  if (mode & style::Around)
    out |= wxALL;
  if (mode & style::CenterX)
    out |= wxALIGN_CENTER_HORIZONTAL;
  if (mode & style::CenterY)
    out |= wxALIGN_CENTER_VERTICAL;
  if (mode & style::End)
    out |= wxALIGN_RIGHT;
  if (mode & style::Borderless)
    out |= wxBORDER_NONE;
  if (mode & style::Resizable)
    out |= wxRESIZE_BORDER;
  if (mode & style::VerticalScroll)
    out |= wxVSCROLL;
  if (mode & style::HorizontalScroll)
    out |= wxHSCROLL;
  if (mode & style::AlignTextLeft)
    out |= wxBU_LEFT;
  if (mode & style::Compact)
    out |= wxBU_EXACTFIT;
  if (mode & style::ReadOnly)
    out |= wxTE_READONLY;
  if (mode & style::Secret)
    out |= wxTE_PASSWORD;
  if (mode & style::Multiline)
    out |= wxTE_MULTILINE;
  if (mode & style::NoWrap)
    out |= wxTE_DONTWRAP;
  if (mode & style::AcceptEnter)
    out |= wxTE_PROCESS_ENTER;
  if (mode & style::SingleRow)
    out |= wxLC_SINGLE_SEL;
  if (mode & style::SaveFile)
    out |= wxFD_SAVE;
  if (mode & style::OpenFile)
    out |= wxFD_OPEN;
  if (mode & style::ExistingFile)
    out |= wxFD_FILE_MUST_EXIST;
  if (mode & style::ConfirmOverwrite)
    out |= wxFD_OVERWRITE_PROMPT;
  if (mode & style::ShowPath)
    out |= wxFLP_USE_TEXTCTRL;
  if (mode & style::PickFile)
    out |= wxFLP_OPEN;
  if (mode & style::RequireFile)
    out |= wxFLP_FILE_MUST_EXIST;
  if (mode & style::Accept)
    out |= wxOK;
  if (mode & style::Cancel)
    out |= wxCANCEL;
  if (mode & style::Close)
    out |= wxCLOSE;
  if (mode & style::YesNo)
    out |= wxYES_NO;
  if (mode & style::DefaultNo)
    out |= wxNO_DEFAULT;
  if (mode & style::Error)
    out |= wxICON_ERROR;
  if (mode & style::Warning)
    out |= wxICON_WARNING;
  if (mode & style::Question)
    out |= wxICON_QUESTION;
  if (mode & style::Info)
    out |= wxICON_INFORMATION;
  if (mode & style::Blocking)
    out |= wxPD_APP_MODAL;
  if (mode & style::AutoHide)
    out |= wxPD_AUTO_HIDE;
  if (mode & style::Elapsed)
    out |= wxPD_ELAPSED_TIME;
  if (mode & style::Abortable)
    out |= wxPD_CAN_ABORT;
  return out;
}
static wxEventType nativeAction(Action action) {
  switch (action) {
    case Action::Click:
      return wxEVT_BUTTON;
    case Action::Changed:
      return wxEVT_TEXT;
    case Action::Submit:
      return wxEVT_TEXT_ENTER;
    case Action::Choose:
      return wxEVT_CHOICE;
    case Action::Spin:
      return wxEVT_SPINCTRL;
    case Action::Command:
      return wxEVT_MENU;
    case Action::Focus:
      return wxEVT_SET_FOCUS;
    case Action::Blur:
      return wxEVT_KILL_FOCUS;
    case Action::Resize:
      return wxEVT_SIZE;
    case Action::Closing:
      return wxEVT_CLOSE_WINDOW;
    case Action::Paint:
      return wxEVT_PAINT;
    case Action::Move:
      return wxEVT_MOTION;
    case Action::Leave:
      return wxEVT_LEAVE_WINDOW;
    case Action::Press:
      return wxEVT_LEFT_DOWN;
    case Action::Key:
      return wxEVT_CHAR_HOOK;
    case Action::Context:
      return wxEVT_CONTEXT_MENU;
    case Action::ActivateRow:
      return wxEVT_LIST_ITEM_ACTIVATED;
    case Action::SelectRow:
      return wxEVT_LIST_ITEM_SELECTED;
    case Action::ActivateItem:
      return wxEVT_LISTBOX_DCLICK;
    case Action::Tick:
      return wxEVT_TIMER;
  }
  throw std::invalid_argument("Unknown desktop event");
}
