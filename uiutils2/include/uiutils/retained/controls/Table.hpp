#pragma once
#include <uiutils/retained/Component.hpp>
namespace simpleutils::gui::retained {
template <class T>
class Table : public Component {
 public:
  using Render = std::function<std::string(const T&)>;

 private:
  std::vector<T> rows;
  std::vector<std::pair<std::string, Render>> columns;
  std::function<void(const T&)> handler;
  int index = -1;

 public:
  Kind kind() const override { return Kind::Table; }
  Table& column(std::string title, Render display) {
    columns.emplace_back(std::move(title), std::move(display));
    notify(Change::Content);
    return *this;
  }
  void setRows(std::vector<T> values) {
    rows = std::move(values);
    index = -1;
    notify(Change::Content);
  }
  const auto& items() const { return rows; }
  const T& getValue() const { return rows.at(static_cast<std::size_t>(index)); }
  int selected() const override { return index; }
  void select(int i) {
    if (i < -1 || i >= static_cast<int>(rows.size()))
      throw std::out_of_range("Selección inválida");
    index = i;
    notify(Change::State);
  }
  Table& onSelect(std::function<void(const T&)> f) {
    handler = std::move(f);
    return *this;
  }
  virtual void onSelected(const T&) {}
  void onEvent(Event& e) override {
    if (e.type == Event::Select && e.index >= 0 &&
        e.index < static_cast<int>(rows.size())) {
      e.handled = true;
      index = e.index;
      const auto snapshot = getValue();
      onSelected(snapshot);
      if (handler)
        handler(snapshot);
    }
  }
  std::vector<std::string> headers() const override {
    std::vector<std::string> out;
    for (const auto& pair : columns)
      out.push_back(pair.first);
    return out;
  }
  std::vector<std::vector<std::string>> cells() const override {
    std::vector<std::vector<std::string>> out;
    for (const auto& row : rows) {
      auto& current = out.emplace_back();
      for (const auto& pair : columns)
        current.push_back(pair.second(row));
    }
    return out;
  }
};
template <class T>
class ComboBox : public Table<T> {
 public:
  explicit ComboBox(typename Table<T>::Render display) {
    this->column("", std::move(display));
  }
  Kind kind() const override { return Kind::Choice; }
};
}  // namespace simpleutils::gui::retained
