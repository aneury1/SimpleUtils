#pragma once
#include <functional>
#include <optional>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

namespace simpleutils {
// Page must expose rows and hasNext. Keep one page and one cursor per visited page.
// Fetch before committing navigation so an I/O failure leaves the old page usable.
template <class Record, class Page>
class CursorPager {
 public:
  using Cursor = std::optional<Record>;
  using Fetch = std::function<Page(const std::string&, const Cursor&, std::size_t)>;
  CursorPager(std::size_t limit, Fetch fetch) : limit_(limit), fetch_(std::move(fetch)) {
    if (!limit_ || !fetch_) throw std::invalid_argument("Invalid page size or fetch function");
  }
  void search(std::string filter) {
    auto page = fetch_(filter, {}, limit_);
    history_.assign(1, std::nullopt);
    filter_ = std::move(filter);
    page_ = std::move(page);
  }
  void next() {
    if (!page_.hasNext || page_.rows.empty()) return;
    Cursor cursor = page_.rows.back();
    auto page = fetch_(filter_, cursor, limit_);
    if (page.rows.empty()) {
      page_.hasNext = false;
      return;
    }
    history_.push_back(std::move(cursor));
    page_ = std::move(page);
  }
  void previous() {
    if (!hasPrevious()) return;
    auto page = fetch_(filter_, history_[history_.size() - 2], limit_);
    history_.pop_back();
    page_ = std::move(page);
  }
  bool hasPrevious() const { return history_.size() > 1; }
  std::size_t number() const { return history_.size(); }
  const Page& page() const { return page_; }
  const std::string& filter() const { return filter_; }

 private:
  std::size_t limit_;
  Fetch fetch_;
  std::string filter_;
  std::vector<Cursor> history_;
  Page page_{};
};
}  // namespace simpleutils
