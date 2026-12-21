#include <wx/busyinfo.h>
#include <wx/choicdlg.h>
#include <wx/clipbrd.h>
#include <wx/config.h>
#include <wx/dataobj.h>
#include <wx/display.h>
#include <wx/file.h>
#include <wx/filename.h>
#include <wx/fontenum.h>
#include <wx/progdlg.h>
#include <wx/snglinst.h>
#include <wx/stdpaths.h>
#include <wx/wupdlock.h>
#include "DesktopPrivate.hpp"

namespace simpleutils::gui::desktop {
namespace {
struct Session final : wxApp {
  DesktopApp& app;
  explicit Session(DesktopApp& a) : app(a) {}
  bool OnInit() override {
    wxInitAllImageHandlers();
    return app.start();
  }
};
wxArrayString strings(const std::vector<String>& items) {
  wxArrayString arr;
  for (const auto& item : items)
    arr.Add(toNative(item));
  return arr;
}
std::vector<String> fromStrings(const wxArrayString& items) {
  std::vector<String> v;
  for (const auto& item : items)
    v.push_back(utf8(item));
  return v;
}
}  // namespace
int DesktopApp::run(int argc, char** argv) {
  if (wxTheApp)
    throw std::logic_error("A desktop session already exists");
  wxApp::SetInstance(new Session(*this));
  return wxEntry(argc, argv);
}
void DesktopApp::setName(const String& name) {
  wxTheApp->SetAppName(toNative(name));
}
void DesktopApp::setDisplayName(const String& text) {
  wxTheApp->SetAppDisplayName(toNative(text));
}
void DesktopApp::mainWindow(Widget* w) {
  wxTheApp->SetTopWindow(win(w));
}
FileDialog::FileDialog(Widget* p, const String& title, const String& dir,
                       const String& file, const String& pattern, Options o) {
  Bridge::assign(*this,
                 new wxFileDialog(win(p), toNative(title), toNative(dir),
                                  toNative(file), toNative(pattern), flags(o)));
}
String FileDialog::path() const {
  return utf8(control<wxFileDialog>(this).GetPath());
}
FolderDialog::FolderDialog(Widget* p, const String& title) {
  Bridge::assign(*this, new wxDirDialog(win(p), toNative(title)));
}
String FolderDialog::path() const {
  return utf8(control<wxDirDialog>(this).GetPath());
}
Prompt::Prompt(Widget* p, const String& message, const String& caption,
               const String& initial, bool secret) {
  if (secret)
    Bridge::assign(
        *this, new wxPasswordEntryDialog(win(p), toNative(message),
                                         toNative(caption), toNative(initial)));
  else
    Bridge::assign(*this,
                   new wxTextEntryDialog(win(p), toNative(message),
                                         toNative(caption), toNative(initial)));
}
void Prompt::setValue(const String& s) {
  control<wxTextEntryDialog>(this).SetValue(toNative(s));
}
String Prompt::value() const {
  return utf8(control<wxTextEntryDialog>(this).GetValue());
}
SelectDialog::SelectDialog(Widget* p, const String& msg, const String& title,
                           const std::vector<String>& choices) {
  Bridge::assign(
      *this, new wxSingleChoiceDialog(win(p), toNative(msg), toNative(title),
                                      strings(choices)));
}
int SelectDialog::selection() const {
  return control<wxSingleChoiceDialog>(this).GetSelection();
}
void SelectDialog::select(int n) {
  control<wxSingleChoiceDialog>(this).SetSelection(n);
}
MultiSelectDialog::MultiSelectDialog(Widget* p, const String& msg,
                                     const String& title,
                                     const std::vector<String>& choices) {
  Bridge::assign(*this,
                 new wxMultiChoiceDialog(win(p), toNative(msg), toNative(title),
                                         strings(choices)));
}
std::vector<int> MultiSelectDialog::selections() const {
  auto items = control<wxMultiChoiceDialog>(this).GetSelections();
  return {items.begin(), items.end()};
}
void MultiSelectDialog::setSelections(const std::vector<int>& items) {
  wxArrayInt a;
  for (auto n : items)
    a.Add(n);
  control<wxMultiChoiceDialog>(this).SetSelections(a);
}
Confirmation::Confirmation(Widget* p, const String& msg, const String& title,
                           Options o) {
  Bridge::assign(*this, new wxMessageDialog(win(p), toNative(msg),
                                            toNative(title), flags(o)));
}
void Confirmation::labels(const String& a, const String& b) {
  control<wxMessageDialog>(this).SetYesNoLabels(toNative(a), toNative(b));
}
Progress::Progress(const String& title, const String& msg, int maximum,
                   Widget* p, Options o) {
  Bridge::store(*this, new wxProgressDialog(toNative(title), toNative(msg),
                                            maximum, win(p), flags(o)));
}
bool Progress::pulse(const String& msg) {
  return resource<wxProgressDialog>(*this).Pulse(toNative(msg));
}
bool Progress::update(int n, const String& msg) {
  return resource<wxProgressDialog>(*this).Update(n, toNative(msg));
}
WaitCursor::WaitCursor() {
  Bridge::store(*this, new wxBusyCursor);
}
WaitNotice::WaitNotice(const String& msg, Widget* p) {
  Bridge::store(*this, new wxBusyInfo(toNative(msg), win(p)));
}
RedrawGuard::RedrawGuard(Widget* p) {
  Bridge::store(*this, new wxWindowUpdateLocker(win(p)));
}
Timer::Timer(Widget* p) {
  Bridge::store(*this, new wxTimer(win(p)));
}
void Timer::start(int n) {
  resource<wxTimer>(*this).Start(n);
}
void Timer::stop() {
  resource<wxTimer>(*this).Stop();
}
ProcessLock::ProcessLock(const String& name) {
  Bridge::store(*this, new wxSingleInstanceChecker(toNative(name)));
}
bool ProcessLock::alreadyRunning() const {
  return resource<wxSingleInstanceChecker>(*this).IsAnotherRunning();
}
Preferences::Preferences(const String& name) {
  Bridge::store(*this, new wxConfig(toNative(name)));
}
bool Preferences::read(const String& key, String* out) const {
  wxString value;
  if (!resource<wxConfig>(*this).Read(toNative(key), &value))
    return false;
  *out = utf8(value);
  return true;
}
bool Preferences::read(const String& key, long* out) const {
  return resource<wxConfig>(*this).Read(toNative(key), out);
}
bool Preferences::read(const String& key, bool* out) const {
  return resource<wxConfig>(*this).Read(toNative(key), out);
}
bool Preferences::readBool(const String& key, bool d) const {
  return resource<wxConfig>(*this).ReadBool(toNative(key), d);
}
bool Preferences::write(const String& key, const String& value) {
  return resource<wxConfig>(*this).Write(toNative(key), toNative(value));
}
bool Preferences::write(const String& key, long value) {
  return resource<wxConfig>(*this).Write(toNative(key), value);
}
bool Preferences::write(const String& key, bool value) {
  return resource<wxConfig>(*this).Write(toNative(key), value);
}
void Preferences::setPath(const String& path) {
  resource<wxConfig>(*this).SetPath(toNative(path));
}
bool Preferences::flush() {
  return resource<wxConfig>(*this).Flush();
}
Widget* activeWindow() {
  return Bridge::view(wxGetActiveWindow());
}
Rect screenArea(Widget* p) {
  return dimensions(p ? wxDisplay(win(p)).GetClientArea()
                      : wxGetClientDisplayRect());
}
Size screenSize() {
  return sizeOf(wxGetDisplaySize());
}
Point mousePosition() {
  return pos(wxGetMousePosition());
}
String dataDirectory() {
  return utf8(wxStandardPaths::Get().GetUserLocalDataDir());
}
String executable() {
  return utf8(wxStandardPaths::Get().GetExecutablePath());
}
String systemUser() {
  return utf8(wxGetUserId());
}
String machineName() {
  return utf8(wxGetFullHostName());
}
String operatingSystem() {
  return utf8(wxGetOsDescription());
}
long long freeMemory() {
  return wxGetFreeMemory().GetValue();
}
String dateTime(const String& format, bool utc) {
  auto now = wxDateTime::Now();
  return utf8((utc ? now.ToUTC() : now).Format(toNative(format)));
}
String tempFile(const String& prefix) {
  wxFile file;
  return utf8(wxFileName::CreateTempFileName(toNative(prefix), &file));
}
void unsetEnvironment(const String& name) {
  wxUnsetEnv(toNative(name));
}
bool openBrowser(const String& url) {
  return wxLaunchDefaultBrowser(toNative(url));
}
bool copyText(const String& value) {
  wxClipboardLocker lock;
  if (!lock)
    return false;
  return wxTheClipboard->SetData(new wxTextDataObject(toNative(value)));
}
void debug(const String& text) {
  wxLogDebug("%s", toNative(text));
}
int message(const String& text, const String& title, Options o, Widget* p) {
  const int result =
      wxMessageBox(toNative(text), toNative(title), flags(o), win(p));
  if (result == wxYES)
    return id::Yes;
  if (result == wxOK)
    return id::Accept;
  return id::Cancel;
}
String lower(const String& s) {
  return utf8(toNative(s).Lower());
}
String upper(const String& s) {
  return utf8(toNative(s).Upper());
}
String trim(const String& s) {
  return utf8(toNative(s).Trim().Trim(false));
}
String prefix(const String& s, size_t n) {
  return utf8(toNative(s).Left(n));
}
String character(int n) {
  return utf8(wxString(wxUniChar(n)));
}
String latin1(const String& s) {
  return utf8(wxString(s.data(), wxConvISO8859_1, s.size()));
}
String fromWide(const std::wstring& s) {
  return utf8(wxString(s));
}
String decode(const char* s, size_t n) {
  return utf8(wxString::FromUTF8(s, n));
}
std::vector<String> words(const String& s, char delimiter) {
  return fromStrings(wxSplit(toNative(s), delimiter));
}
std::vector<String> fontNames() {
  return fromStrings(wxFontEnumerator::GetFacenames());
}
bool fontExists(const String& name) {
  return wxFontEnumerator::IsValidFacename(toNative(name));
}
}  // namespace simpleutils::gui::desktop
