#pragma once
#include <string_view>
#include <uiutils/desktop/Controls.hpp>
namespace simpleutils::gui::desktop {
class UIUTILS_API DesktopApp {
 public:
  virtual ~DesktopApp() = default;
  virtual bool start() = 0;
  int run(int argc, char** argv);
  void setName(const String&);
  void setDisplayName(const String&);
  void mainWindow(Widget*);
};
struct UIUTILS_API FileDialog : Dialog {
  FileDialog(Widget*, const String&, const String&, const String&,
             const String&, Options);
  String path() const;
};
struct UIUTILS_API FolderDialog : Dialog {
  FolderDialog(Widget*, const String&);
  String path() const;
};
struct UIUTILS_API Prompt : Dialog {
  Prompt(Widget*, const String&, const String&, const String& initial = {},
         bool secret = false);
  String value() const;
  void setValue(const String&);
};
struct UIUTILS_API Password : Prompt {
  Password(Widget* w, const String& text, const String& caption,
           const String& initial = {})
      : Prompt(w, text, caption, initial, true) {}
};
struct UIUTILS_API SelectDialog : Dialog {
  SelectDialog(Widget*, const String&, const String&,
               const std::vector<String>&);
  int selection() const;
  void select(int);
};
struct UIUTILS_API MultiSelectDialog : Dialog {
  MultiSelectDialog(Widget*, const String&, const String&,
                    const std::vector<String>&);
  std::vector<int> selections() const;
  void setSelections(const std::vector<int>&);
};
struct UIUTILS_API Confirmation : Dialog {
  Confirmation(Widget*, const String&, const String&, Options);
  void labels(const String&, const String&);
};
struct UIUTILS_API Progress : Resource {
  Progress(const String&, const String&, int, Widget*, Options);
  bool pulse(const String& msg = {});
  bool update(int, const String& msg = {});
};
struct UIUTILS_API WaitCursor : Resource {
  WaitCursor();
};
struct UIUTILS_API WaitNotice : Resource {
  explicit WaitNotice(const String&, Widget* parent = nullptr);
};
struct UIUTILS_API RedrawGuard : Resource {
  explicit RedrawGuard(Widget*);
};
struct UIUTILS_API Timer : Resource {
  explicit Timer(Widget*);
  void start(int);
  void stop();
};
struct UIUTILS_API ProcessLock : Resource {
  explicit ProcessLock(const String&);
  bool alreadyRunning() const;
};
struct UIUTILS_API Preferences : Resource {
  explicit Preferences(const String&);
  bool read(const String&, String*) const;
  bool read(const String&, long*) const;
  bool read(const String&, bool*) const;
  bool readBool(const String&, bool = false) const;
  bool write(const String&, const String&);
  bool write(const String&, bool);
  bool write(const String&, long);
  bool write(const String& k, int v) { return write(k, long(v)); }
  void setPath(const String&);
  bool flush();
};
UIUTILS_API Widget* activeWindow();
UIUTILS_API Rect screenArea(Widget* owner = nullptr);
UIUTILS_API Size screenSize();
UIUTILS_API Point mousePosition();
UIUTILS_API String dataDirectory();
UIUTILS_API String executable();
UIUTILS_API String systemUser();
UIUTILS_API String machineName();
UIUTILS_API String operatingSystem();
UIUTILS_API long long freeMemory();
UIUTILS_API String dateTime(const String& format, bool utc = false);
UIUTILS_API String tempFile(const String& prefix);
UIUTILS_API void unsetEnvironment(const String&);
UIUTILS_API bool openBrowser(const String&);
UIUTILS_API bool copyText(const String&);
UIUTILS_API void debug(const String&);
UIUTILS_API int message(const String&, const String&, Options = style::Accept,
                        Widget* parent = nullptr);
UIUTILS_API std::size_t codePoints(std::string_view text);
UIUTILS_API String lower(const String&);
UIUTILS_API String upper(const String&);
UIUTILS_API String trim(const String&);
UIUTILS_API String prefix(const String&, size_t);
UIUTILS_API String character(int);
UIUTILS_API String latin1(const String&);
UIUTILS_API String fromWide(const std::wstring&);
UIUTILS_API String decode(const char*, size_t);
UIUTILS_API std::vector<String> words(const String&, char);
UIUTILS_API std::vector<String> fontNames();
UIUTILS_API bool fontExists(const String&);
}  // namespace simpleutils::gui::desktop
