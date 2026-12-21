#include <compose/platform/System.h>
#include "../WxCommon.h"

namespace simpleutils::gui::compose {

using namespace wxbackend;

namespace platform {
std::string dataDirectory(const std::string& appName) {
  auto old = wxTheApp->GetAppName();
  if (!appName.empty())
    wxTheApp->SetAppName(toWx(appName));
  auto path = wxStandardPaths::Get().GetUserLocalDataDir();
  if (!appName.empty())
    wxTheApp->SetAppName(old);
  return fromWx(path);
}
std::string executable() {
  return fromWx(wxStandardPaths::Get().GetExecutablePath());
}
std::string systemUser() {
  return fromWx(wxGetUserId());
}
std::string machineName() {
  return fromWx(wxGetFullHostName());
}
std::string operatingSystem() {
  return fromWx(wxGetOsDescription());
}
long long freeMemory() {
  return wxGetFreeMemory().GetValue();
}
std::string dateTime(const std::string& format, bool utc) {
  auto now = wxDateTime::Now();
  return fromWx((utc ? now.ToUTC() : now).Format(toWx(format)));
}
bool openBrowser(const std::string& url) {
  return wxLaunchDefaultBrowser(toWx(url));
}
bool copyText(const std::string& text) {
  wxClipboardLocker lock;
  if (!lock)
    return false;
  return wxTheClipboard->SetData(new wxTextDataObject(toWx(text)));
}
void ringBell() {
  wxBell();
}
void debug(const std::string& text) {
  wxLogDebug("%s", toWx(text));
}
void unsetEnvironment(const std::string& name) {
  wxUnsetEnv(toWx(name));
}
std::string decodeUtf8(const std::string& text) {
  return fromWx(wxString::FromUTF8(text.data(), text.size()));
}
std::string lower(const std::string& text) {
  return fromWx(toWx(text).Lower());
}
std::string upper(const std::string& text) {
  return fromWx(toWx(text).Upper());
}
std::string trim(const std::string& text) {
  return fromWx(toWx(text).Trim().Trim(false));
}
std::string fromLatin1(const std::string& text) {
  wxString value;
  value.reserve(text.size());
  for (unsigned char c : text)
    value += wxUniChar(static_cast<unsigned>(c));
  return fromWx(value);
}
std::vector<std::string> fontNames() {
  std::vector<std::string> result;
  for (const wxString& name : wxFontEnumerator::GetFacenames())
    result.push_back(fromWx(name));
  return result;
}
bool fontExists(const std::string& name) {
  return wxFontEnumerator::IsValidFacename(toWx(name));
}
}  // namespace platform

}  // namespace simpleutils::gui::compose
