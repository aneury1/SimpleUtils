#pragma once
#include <limits>
#include <locale>
#include <sstream>
#include <uiutils/retained/Component.hpp>
namespace simpleutils::gui::retained {
template <class T>
class Input : public Component {
  std::string placeholderText;
  std::function<void(const T&)> handler;
  std::function<void()> submit;

 protected:
  void changed(const T& value) {
    onValueChanged(value);
    if (handler)
      handler(value);
  }

 public:
  Kind kind() const override { return Kind::Text; }
  virtual T getValue() const = 0;
  virtual void setValue(const T& value) = 0;
  virtual bool validateValue(const T&) const { return true; }
  virtual void onValueChanged(const T&) {}
  bool validate() const override {
    try {
      return validateValue(getValue());
    } catch (const std::invalid_argument&) {
      return false;
    } catch (const std::out_of_range&) {
      return false;
    }
  }
  std::string hint() const override { return placeholderText; }
  Input& placeholder(std::string text) {
    placeholderText = std::move(text);
    notify(Change::Content);
    return *this;
  }
  Input& onChange(std::function<void(const T&)> f) {
    handler = std::move(f);
    return *this;
  }
  Input& onSubmit(std::function<void()> f) {
    submit = std::move(f);
    return *this;
  }
  void onEvent(Event& e) override {
    if (e.type == Event::Edit) {
      e.handled = true;
      setText(e.value);
      if (validate())
        changed(getValue());
    }
    if (e.type == Event::Submit && submit && validate()) {
      e.handled = true;
      submit();
    }
  }
};
class TextInput : public Input<std::string> {
 public:
  std::string getValue() const override { return getText(); }
  void setValue(const std::string& value) override { setText(value); }
};
class PasswordInput : public TextInput {
 public:
  Kind kind() const override { return Kind::Password; }
};
template <class T>
class NumberInput : public Input<T> {
  static_assert(std::is_arithmetic_v<T> && !std::is_same_v<T, bool>);

 public:
  T getValue() const override {
    std::istringstream input(this->getText());
    input.imbue(std::locale::classic());
    T value{};
    if constexpr (std::is_unsigned_v<T>) {
      if (this->getText().find('-') != std::string::npos)
        throw std::invalid_argument("Valor negativo");
    }
    if (!(input >> value) || !input.eof())
      throw std::invalid_argument("Número inválido");
    return value;
  }
  void setValue(const T& value) override {
    std::ostringstream s;
    s.imbue(std::locale::classic());
    s.precision(std::numeric_limits<T>::max_digits10);
    s << value;
    this->setText(s.str());
  }
};
class MoneyInput : public Input<core::Money> {
 public:
  core::Money getValue() const override {
    return core::Money::parse(getText());
  }
  void setValue(const core::Money& value) override { setText(value.str()); }
};
class DateInput : public Input<core::Date> {
 public:
  core::Date getValue() const override { return core::Date::parse(getText()); }
  void setValue(const core::Date& value) override { setText(value.iso()); }
};
class CheckBox : public Input<bool> {
  bool checked = false;

 public:
  Kind kind() const override { return Kind::CheckBox; }
  int selected() const override { return checked ? 1 : 0; }
  bool getValue() const override { return checked; }
  void setValue(const bool& value) override {
    checked = value;
    notify(Change::Content);
  }
  void onEvent(Event& e) override {
    if (e.type == Event::Select) {
      e.handled = true;
      setValue(e.index > 0);
      changed(checked);
    }
  }
};
}  // namespace simpleutils::gui::retained
