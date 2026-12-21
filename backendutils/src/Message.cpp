#include "simpleutils/Message.h"

#include <fstream>
#include <iomanip>
#include <sstream>
#include <string>
#include <string_view>
namespace simpleutils {

namespace {

struct StringRegistry {
  std::mutex guard;
  std::map<int, std::string> values;
};

StringRegistry& registry() {
  // Function-local static avoids initialization order problems when an
  // application registers strings before main() through static objects.
  static StringRegistry instance;
  return instance;
}
bool validText(std::string_view text) { return text.find('\0') == std::string_view::npos; }
}  // namespace

void Message::registerString(int id, std::string_view text) { registerStrings({{id, text}}); }

void Message::registerStrings(std::initializer_list<Entry> entries) {
  for (const auto& entry : entries)
    if (!validText(entry.second))
      throw std::invalid_argument("Message: string " + std::to_string(entry.first) +
                                  " contains an embedded NUL.");
  auto& store = registry();
  std::lock_guard<std::mutex> lock(store.guard);
  for (const auto& entry : entries) store.values[entry.first] = std::string(entry.second);
}

std::string Message::getString(int id) {
  auto& store = registry();
  std::lock_guard<std::mutex> lock(store.guard);
  const auto found = store.values.find(id);
  if (found == store.values.end())
    throw std::out_of_range("Message: string ID " + std::to_string(id) + " is not registered.");
  return found->second;
}

bool Message::tryGetString(int id, std::string& out) {
  auto& store = registry();
  std::lock_guard<std::mutex> lock(store.guard);
  const auto found = store.values.find(id);
  if (found == store.values.end()) return false;
  out = found->second;
  return true;
}

bool Message::hasString(int id) noexcept {
  auto& store = registry();
  std::lock_guard<std::mutex> lock(store.guard);
  return store.values.find(id) != store.values.end();
}

bool Message::unregisterString(int id) noexcept {
  auto& store = registry();
  std::lock_guard<std::mutex> lock(store.guard);
  return store.values.erase(id) != 0;
}
void Message::clear() noexcept {
  auto& store = registry();
  std::lock_guard<std::mutex> lock(store.guard);
  store.values.clear();
}

std::size_t Message::size() noexcept {
  auto& store = registry();
  std::lock_guard<std::mutex> lock(store.guard);
  return store.values.size();
}

std::string Message::formatText(std::string_view pattern, const std::vector<std::string>& args) {
  std::string out;
  out.reserve(pattern.size());
  for (std::size_t i = 0; i < pattern.size();) {
    const char c = pattern[i];
    if (c == '{' && i + 1 < pattern.size() && pattern[i + 1] == '{') {
      out.push_back('{');
      i += 2;
      continue;
    }
    if (c == '}' && i + 1 < pattern.size() && pattern[i + 1] == '}') {
      out.push_back('}');
      i += 2;
      continue;
    }
    if (c == '{') {
      std::size_t end = i + 1;
      std::size_t index = 0;
      while (end < pattern.size() && pattern[end] >= '0' && pattern[end] <= '9') {
        index = index * 10 + static_cast<std::size_t>(pattern[end] - '0');
        ++end;
      }
      if (end > i + 1 && end < pattern.size() && pattern[end] == '}') {
        if (index >= args.size())
          throw std::out_of_range("Message: format placeholder {" + std::to_string(index) +
                                  "} has no argument.");
        out += args[index];
        i = end + 1;
        continue;
      }
    }
    out.push_back(c);
    ++i;
  }
  return out;
}

}  // namespace simpleutils
