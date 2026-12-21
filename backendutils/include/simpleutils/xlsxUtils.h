#pragma once
#include <filesystem>
#include <functional>
#include <map>
#include <string>
#include <vector>

namespace simpleutils::xlsx {
using Fields = std::map<std::string, std::string>;
using Workbook = std::map<std::string, std::vector<Fields>>;
using Predicate = std::function<bool(const std::string&)>;
struct Options {
  std::size_t maxRows = 10000;
  std::function<std::string(const std::string&)> header;
  Predicate skipValue;
};
// Flat tables with a header in row 1. Reject formulas, error cells and booleans.
// Limit archives to 2048 entries, 64 MiB per XML part and 96 MiB of XML in total.
Workbook readWorkbook(const std::filesystem::path& path, const Predicate& select = {},
                      const Options& options = {});
}  // namespace simpleutils::xlsx
