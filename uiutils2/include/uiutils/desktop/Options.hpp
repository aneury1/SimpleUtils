#pragma once
#include <compose/Export.hpp>
#include <cstdint>
namespace simpleutils::gui::desktop {
using Options = std::uint64_t;
namespace style {
inline constexpr Options Fill = Options{1} << 0;
inline constexpr Options Top = Options{1} << 1;
inline constexpr Options Left = Options{1} << 2;
inline constexpr Options Right = Options{1} << 3;
inline constexpr Options Bottom = Options{1} << 4;
inline constexpr Options Around = Options{1} << 5;
inline constexpr Options CenterX = Options{1} << 6;
inline constexpr Options CenterY = Options{1} << 7;
inline constexpr Options End = Options{1} << 8;
inline constexpr Options Borderless = Options{1} << 9;
inline constexpr Options Resizable = Options{1} << 10;
inline constexpr Options VerticalScroll = Options{1} << 11;
inline constexpr Options HorizontalScroll = Options{1} << 12;
inline constexpr Options AlignTextLeft = Options{1} << 13;
inline constexpr Options Compact = Options{1} << 14;
inline constexpr Options ReadOnly = Options{1} << 15;
inline constexpr Options Secret = Options{1} << 16;
inline constexpr Options Multiline = Options{1} << 17;
inline constexpr Options NoWrap = Options{1} << 18;
inline constexpr Options AcceptEnter = Options{1} << 19;
inline constexpr Options SingleRow = Options{1} << 20;
inline constexpr Options SaveFile = Options{1} << 21;
inline constexpr Options OpenFile = Options{1} << 22;
inline constexpr Options ExistingFile = Options{1} << 23;
inline constexpr Options ConfirmOverwrite = Options{1} << 24;
inline constexpr Options ShowPath = Options{1} << 25;
inline constexpr Options PickFile = Options{1} << 26;
inline constexpr Options RequireFile = Options{1} << 27;
inline constexpr Options Accept = Options{1} << 28;
inline constexpr Options Cancel = Options{1} << 29;
inline constexpr Options Close = Options{1} << 30;
inline constexpr Options YesNo = Options{1} << 31;
inline constexpr Options DefaultNo = Options{1} << 32;
inline constexpr Options Error = Options{1} << 33;
inline constexpr Options Warning = Options{1} << 34;
inline constexpr Options Question = Options{1} << 35;
inline constexpr Options Info = Options{1} << 36;
inline constexpr Options Blocking = Options{1} << 37;
inline constexpr Options AutoHide = Options{1} << 38;
inline constexpr Options Elapsed = Options{1} << 39;
inline constexpr Options Abortable = Options{1} << 40;
/// Drawn panels can receive keyboard focus themselves, independently of their child controls.
inline constexpr Options KeyboardFocus = Options{1} << 41;
}  // namespace style
namespace id {
extern UIUTILS_API const int Auto;
extern UIUTILS_API const int Accept;
extern UIUTILS_API const int Cancel;
extern UIUTILS_API const int None;
extern UIUTILS_API const int Yes;
extern UIUTILS_API const int Home;
extern UIUTILS_API const int About;
extern UIUTILS_API const int Quit;
extern UIUTILS_API const int Preferences;
extern UIUTILS_API const int Close;
}  // namespace id
namespace key {
extern UIUTILS_API const int Escape;
extern UIUTILS_API const int Enter;
extern UIUTILS_API const int Tab;
extern UIUTILS_API const int KeypadEnter;
extern UIUTILS_API const int KeypadPlus;
extern UIUTILS_API const int KeypadMinus;
extern UIUTILS_API const int Space;
extern UIUTILS_API const int Up;
extern UIUTILS_API const int Down;
extern UIUTILS_API const int NoKey;
}  // namespace key
enum class Action {
  Click,
  Changed,
  Submit,
  Choose,
  Spin,
  Command,
  Focus,
  Blur,
  Resize,
  Closing,
  Paint,
  Move,
  Leave,
  Press,
  Key,
  Context,
  ActivateRow,
  SelectRow,
  ActivateItem,
  Tick
};
}  // namespace simpleutils::gui::desktop
