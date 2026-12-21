#pragma once
#include <compose/Export.hpp>
#include <string>
#include <vector>

namespace simpleutils::gui::compose {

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
/// Request the operating system notification bell on the GUI thread.
ST_COMPOSE_API void ringBell();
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
