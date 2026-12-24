#pragma once
#include <compose/Compose.hpp>
#include <functional>
#include <optional>
#include <string>
#include <vector>

namespace simpleutils::gui::compose {

ST_COMPOSE_API void showPopup(const std::vector<MenuItem>& items);
enum class MessageKind { Info, Warning, Error, Question };

struct DialogOptions {
  std::string title;
  int width = 560;
  int height = 460;
  int minWidth = 360;
  int minHeight = 220;
  bool resizable = true;
  bool center = true;
  bool scrollRoot = false;
  Theme theme = Theme::bootstrap();
};

/// Show a modal window whose content is another Compose tree. Returns true when
/// the dialog was accepted with closeDialog(true), false when cancelled/closed.
ST_COMPOSE_API bool showDialog(const DialogOptions& options,
                               Composition::Composable root);

/// Close the dialog currently executing the callback. Must be called from a
/// callback inside showDialog; nested dialogs restore their parent context.
ST_COMPOSE_API void closeDialog(bool accepted = true);

/// Request the native application loop to terminate.
ST_COMPOSE_API void closeWindow();

/// Post a callback to the main loop; safe to call from any thread.
ST_COMPOSE_API void post(std::function<void()> callback);

ST_COMPOSE_API void showMessage(const std::string& title,
                                const std::string& text,
                                MessageKind kind = MessageKind::Info);
ST_COMPOSE_API bool showConfirm(const std::string& title,
                                const std::string& text,
                                const std::string& acceptLabel = {},
                                const std::string& cancelLabel = {},
                                bool dangerous = false);
ST_COMPOSE_API std::optional<std::string> showPrompt(
    const std::string& title, const std::string& text,
    const std::string& initial = {}, bool secret = false,
    const std::string& acceptLabel = {});
ST_COMPOSE_API std::optional<int> showSelect(
    const std::string& title, const std::string& text,
    const std::vector<std::string>& options, int selected = -1,
    const std::string& acceptLabel = {});
ST_COMPOSE_API std::optional<std::string> showFileDialog(
    const std::string& title, const std::string& defaultName,
    const std::string& wildcard, bool save, bool confirmOverwrite = true);
ST_COMPOSE_API std::optional<std::string> showFolderDialog(
    const std::string& title);

/// Resize the client area of the main window.
ST_COMPOSE_API void setContentSize(int width, int height);
/// Multi-selection open dialog; empty when cancelled.
ST_COMPOSE_API std::vector<std::string> showOpenFilesDialog(
    const std::string& title, const std::string& wildcard);

/// Repeating timer running on the GUI thread. Destroy before the app exits.
class ST_COMPOSE_API Timer {
 public:
  Timer();
  ~Timer();
  Timer(const Timer&) = delete;
  Timer& operator=(const Timer&) = delete;
  void start(int milliseconds, std::function<void()> tick);
  void stop();

 private:
  struct Impl;
  Impl* impl_ = nullptr;
};

/// Audio playback of local files and http(s) URLs. Every call is a no-op when
/// the library is built without UIUTILS_ENABLE_MEDIA.
class ST_COMPOSE_API MediaPlayer {
 public:
  MediaPlayer();
  ~MediaPlayer();
  MediaPlayer(const MediaPlayer&) = delete;
  MediaPlayer& operator=(const MediaPlayer&) = delete;
  /// Load a source and start playing as soon as it is ready.
  bool play(const std::string& pathOrUrl);
  void pause();
  void resume();
  void stop();
  void setVolume(double volume);
  long long length() const;
  void seek(long long milliseconds);
  /// Current playback position in milliseconds.
  long long position() const;
  /// Called on the GUI thread when a source plays to its end.
  void onFinished(std::function<void()> callback);

 private:
  struct Impl;
  Impl* impl_ = nullptr;
};

/// Toolkit-free RGB image container used for logos and image import/export.
class ST_COMPOSE_API ImageData {
 public:
  ImageData();
  ~ImageData();
  ImageData(const ImageData&);
  ImageData& operator=(const ImageData&);
  ImageData(ImageData&&) noexcept;
  ImageData& operator=(ImageData&&) noexcept;

  bool load(const std::string& path);
  bool loadEncoded(const std::string& bytes);
  static ImageData fromPng(const std::string& png);
  static ImageData fromPixels(int width, int height, const unsigned char* rgb,
                              const unsigned char* alpha = nullptr);
  static ImageData fromSvg(const std::string& svg, int width, int height);
  bool valid() const;
  int width() const;
  int height() const;
  bool hasAlpha() const;
  bool hasMask() const;
  unsigned char maskRed() const;
  unsigned char maskGreen() const;
  unsigned char maskBlue() const;
  const unsigned char* pixels() const;
  const unsigned char* alpha() const;
  void resize(int width, int height);
  ImageData scaled(int width, int height) const;
  std::string encodePng() const;

 private:
  struct Impl;
  Impl* impl_ = nullptr;
};

class ST_COMPOSE_API Preferences {
 public:
  explicit Preferences(const std::string& applicationName);
  ~Preferences();
  Preferences(const Preferences&) = delete;
  Preferences& operator=(const Preferences&) = delete;
  bool read(const std::string& key, std::string* value) const;
  bool read(const std::string& key, long* value) const;
  bool read(const std::string& key, bool* value) const;
  bool readBool(const std::string& key, bool fallback = false) const;
  bool write(const std::string& key, const std::string& value);
  bool write(const std::string& key, bool value);
  bool write(const std::string& key, long value);
  bool write(const std::string& key, int value) {
    return write(key, static_cast<long>(value));
  }
  void setPath(const std::string& path);
  bool flush();

 private:
  struct Impl;
  Impl* impl_ = nullptr;
};

class ST_COMPOSE_API ProcessLock {
 public:
  explicit ProcessLock(const std::string& name);
  ~ProcessLock();
  ProcessLock(const ProcessLock&) = delete;
  ProcessLock& operator=(const ProcessLock&) = delete;
  bool alreadyRunning() const;

 private:
  struct Impl;
  Impl* impl_ = nullptr;
};

class ST_COMPOSE_API WaitCursor {
 public:
  WaitCursor();
  ~WaitCursor();
  WaitCursor(const WaitCursor&) = delete;
  WaitCursor& operator=(const WaitCursor&) = delete;
};

/// Blocking progress window for long-running operations.
class ST_COMPOSE_API ProgressDialog {
 public:
  ProgressDialog(const std::string& title, const std::string& message,
                 int maximum = 100, bool abortable = false);
  ~ProgressDialog();
  ProgressDialog(const ProgressDialog&) = delete;
  ProgressDialog& operator=(const ProgressDialog&) = delete;
  bool update(int value, const std::string& message = {});
  bool pulse(const std::string& message = {});
  bool cancelled() const;

 private:
  struct Impl;
  Impl* impl_ = nullptr;
};

namespace platform {
ST_COMPOSE_API std::string dataDirectory(const std::string& appName = {});
ST_COMPOSE_API std::string executable();
ST_COMPOSE_API std::string systemUser();
ST_COMPOSE_API std::string machineName();
ST_COMPOSE_API std::string operatingSystem();
ST_COMPOSE_API long long freeMemory();
ST_COMPOSE_API std::string dateTime(const std::string& format,
                                    bool utc = false);
ST_COMPOSE_API bool openBrowser(const std::string& url);
ST_COMPOSE_API bool copyText(const std::string& text);
ST_COMPOSE_API void debug(const std::string& text);
ST_COMPOSE_API void unsetEnvironment(const std::string& name);
ST_COMPOSE_API std::string decodeUtf8(const std::string& text);
ST_COMPOSE_API std::string lower(const std::string& text);
ST_COMPOSE_API std::string upper(const std::string& text);
ST_COMPOSE_API std::string trim(const std::string& text);
ST_COMPOSE_API std::string fromLatin1(const std::string& text);
ST_COMPOSE_API std::vector<std::string> fontNames();
ST_COMPOSE_API bool fontExists(const std::string& name);
}  // namespace platform

}  // namespace simpleutils::gui::compose
