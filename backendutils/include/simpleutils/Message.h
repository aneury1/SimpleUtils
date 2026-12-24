#pragma once
#include <cstdint>
#include <filesystem>
#include <functional>
#include <map>
#include <memory>
#include <mutex>
#include <sstream>
#include <stdexcept>
#include <string>
#include <string_view>
#include <type_traits>
#include <utility>
#include <variant>
#include <vector>

#include "DateTime.h"
#include "Money.h"

namespace simpleutils {

struct Error {
  std::string code, message, field;
};

template <class T>
class Result {
  std::variant<T, Error> data;

 public:
  Result(T value) : data(std::move(value)) {}
  Result(Error error) : data(std::move(error)) {}
  explicit operator bool() const noexcept { return std::holds_alternative<T>(data); }
  const T& value() const { return std::get<T>(data); }
  const Error& error() const { return std::get<Error>(data); }
};

using Binary = std::vector<std::uint8_t>;

struct Value;

using Parameters = std::map<std::string, Value, std::less<>>;

using Array = std::vector<Value>;
/// Recursive values have value semantics, including nested arrays and objects.
struct Value {
  using Storage = std::variant<std::monostate, bool, std::int64_t, double, std::string, Money, Date,
                               Binary, Parameters, Array>;
  Storage data;
  Value() = default;
  Value(const char* x) : data(std::string(x)) {}
  Value(std::nullptr_t) = delete;
  Value(std::string v) : data(std::move(v)) {}
  Value(bool v) : data(v) {}
  Value(double v) : data(v) {}
  template <class Integer,
            std::enable_if_t<std::is_integral_v<Integer> && std::is_signed_v<Integer>, int> = 0>
  Value(Integer v) : data(static_cast<std::int64_t>(v)) {}
  Value(Money v) : data(v) {}
  Value(Date v) : data(v) {}
  Value(Binary v) : data(std::move(v)) {}
  Value(Parameters v) : data(std::move(v)) {}
  Value(Array v) : data(std::move(v)) {}
  template <class T>
  const T& get() const {
    return std::get<T>(data);
  }
  template <class T>
  bool is() const noexcept {
    return std::holds_alternative<T>(data);
  }
};

template <class T>
const T& get(const Parameters& p, const std::string& field) {
  const auto it = p.find(field);
  if (it == p.end() || !it->second.is<T>())
    throw std::invalid_argument("Parámetro ausente o de tipo incorrecto: " + field);
  return it->second.get<T>();
}

/// Single-threaded signal. Keep the connection while listening.
class Connection {
  std::function<void()> remove;

 public:
  explicit Connection(std::function<void()> cleanup = {}) : remove(std::move(cleanup)) {}
  Connection(const Connection&) = delete;
  Connection& operator=(const Connection&) = delete;
  Connection(Connection&& other) noexcept : remove(std::exchange(other.remove, {})) {}
  Connection& operator=(Connection&& other) noexcept {
    if (this != &other) {
      disconnect();
      remove = std::exchange(other.remove, {});
    }
    return *this;
  }
  void disconnect() {
    if (remove) std::exchange(remove, {})();
  }
  ~Connection() { disconnect(); }
};

template <class... Args>
class Signal {
  using Slot = std::function<void(Args...)>;
  using Slots = std::map<std::size_t, std::shared_ptr<Slot>>;
  std::shared_ptr<Slots> slots = std::make_shared<Slots>();
  std::size_t next = 0;

 public:
  Signal() = default;
  Signal(const Signal&) = delete;
  Signal& operator=(const Signal&) = delete;
  [[nodiscard]] Connection connect(Slot fn) {
    const auto id = ++next;
    slots->emplace(id, std::make_shared<Slot>(std::move(fn)));
    return Connection([w = std::weak_ptr<Slots>(slots), id] {
      if (auto p = w.lock()) p->erase(id);
    });
  }
  void emit(Args... args) const {
    auto state = slots;
    auto snapshot = *state;
    for (const auto& item : snapshot)
      if (state->count(item.first)) (*item.second)(args...);
  }
};

namespace message_detail {
inline std::string toText(const std::string& value) { return value; }
inline std::string toText(std::string_view value) { return std::string(value); }
inline std::string toText(const char* value) { return value ? std::string(value) : std::string(); }
inline std::string toText(char value) { return std::string(1, value); }
inline std::string toText(bool value) { return value ? "true" : "false"; }
template <class T, std::enable_if_t<std::is_integral_v<T> && !std::is_same_v<T, bool> &&
                                        !std::is_same_v<T, char>,
                                    int> = 0>
std::string toText(T value) {
  return std::to_string(value);
}
template <class T, std::enable_if_t<std::is_floating_point_v<T>, int> = 0>
std::string toText(T value) {
  std::ostringstream out;
  out << value;
  return out.str();
}
template <class T, std::enable_if_t<!std::is_arithmetic_v<T> &&
                                        !std::is_convertible_v<T, std::string_view> &&
                                        !std::is_convertible_v<T, const char*>,
                                    int> = 0>
std::string toText(const T& value) {
  std::ostringstream out;
  out << value;
  return out.str();
}
}  // namespace message_detail

/// Process-wide registry of user-facing strings addressed by integer ID.
///
/// The API mirrors Android resources: a header declares stable integer IDs
/// (like generated `R.string` constants), each application registers its
/// strings once at startup with registerStrings(), and views resolve them by
/// ID with getString(). Keeping the text out of the view code lets an
/// application swap languages, audit unused strings, or reload a catalog
/// without touching layout logic.
class Message {
 public:
  using Entry = std::pair<int, std::string_view>;

  /// Register or replace one string. IDs are application-defined integers.
  static void registerString(int id, std::string_view text);

  /// Register a batch of strings. All entries are validated before any is
  /// stored, so a failed batch leaves the registry unchanged.
  static void registerStrings(std::initializer_list<Entry> entries);

  /// Resolve an ID. Throws std::out_of_range when the ID was not registered.
  static std::string getString(int id);

  /// Non-throwing lookup. Returns false and leaves `out` untouched if absent.
  static bool tryGetString(int id, std::string& out);

  static bool hasString(int id) noexcept;

  /// Remove a single string. Returns true when it existed.
  static bool unregisterString(int id) noexcept;

  /// Drop every registered string (useful for tests and language reloads).
  static void clear() noexcept;

  /// Number of currently registered strings.
  static std::size_t size() noexcept;

  /// Substitute `{0}`, `{1}`, ... in `pattern` with `args`. `{{` and `}}`
  /// produce literal braces. Throws std::out_of_range for a missing argument.
  static std::string formatText(std::string_view pattern, const std::vector<std::string>& args);

  /// Resolve `id` and substitute format arguments, like Android's
  /// Context.getString(id, args...).
  template <class... Args>
  static std::string format(int id, const Args&... args) {
    return formatText(getString(id), {message_detail::toText(args)...});
  }
};

/// Free-function shorthand: getString(id) == Message::getString(id).
inline std::string getString(int id) { return Message::getString(id); }

}  // namespace simpleutils
