#include <gtest/gtest.h>
#include <simpleutils/CursorPager.h>
#include <simpleutils/Search.h>
#include <simpleutils/fileUtils.h>
namespace {
TEST(Search, AccentInsensitiveTermsAcrossColumns) {
  using simpleutils::SearchQuery;
  EXPECT_TRUE(SearchQuery("lopez 42").matches(std::vector<std::string>{"María LÓPEZ", "ID-42"}));
  EXPECT_TRUE(
      SearchQuery("PENA").matches("Pen\xcc\x83"
                                  "a"));
  EXPECT_FALSE(SearchQuery("luz 43").matches("Luz ID 42"));
  EXPECT_TRUE(SearchQuery("  ").matches(""));
  EXPECT_TRUE(SearchQuery("東京").matches("01 東京"));
}
TEST(Pager, TransactionalCursorNavigation) {
  struct Page {
    std::vector<int> rows;
    bool hasNext = false;
  };
  simpleutils::CursorPager<int, Page> pages(2, [](auto& query, auto& after, auto limit) -> Page {
    EXPECT_EQ(limit, 2u);
    if (query == "failed") throw std::runtime_error("read failed");
    if (after) return {{3}, true};
    return {{1, 2}, true};
  });
  pages.search("");
  EXPECT_FALSE(pages.hasPrevious());
  pages.next();
  EXPECT_EQ(pages.number(), 2u);
  EXPECT_THROW(pages.search("failed"), std::runtime_error);
  EXPECT_EQ(pages.number(), 2u);
  EXPECT_EQ(pages.page().rows.at(0), 3);
  pages.previous();
  EXPECT_EQ(pages.number(), 1u);
  pages.previous();
  EXPECT_EQ(pages.page().rows.size(), 2u);
}
TEST(Pager, EndOfChangedResults) {
  struct Page {
    std::vector<int> rows;
    bool hasNext = false;
  };
  simpleutils::CursorPager<int, Page> pages(
      1, [](auto&, auto& cursor, auto) -> Page { return cursor ? Page{} : Page{{8}, true}; });
  pages.search("w");
  pages.next();
  EXPECT_FALSE(pages.page().hasNext);
  EXPECT_EQ(pages.number(), 1u);
  EXPECT_EQ(pages.filter(), "w");
}
TEST(Paths, MissingEnvironmentVariable) {
  EXPECT_FALSE(simpleutils::environmentPath("SIMPLEUTILS_TEST_UNDEFINED_92818"));
  EXPECT_THROW(simpleutils::environmentPath(""), std::invalid_argument);
}
}  // namespace
