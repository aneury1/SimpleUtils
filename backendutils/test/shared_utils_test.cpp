#include <fstream>

#include "test_support.h"

using namespace simpleutils;

TEST(SharedUtilities, TextAndNumbers) {
  EXPECT_TRUE(isAsciiDigits("00123"));
  EXPECT_FALSE(isAsciiDigits(""));
  EXPECT_FALSE(isAsciiDigits("１２"));
  EXPECT_EQ(trim(" \fX \r", " \r"), "\fX");
  EXPECT_EQ(asciiLower("ABCé"), toLower("ABCé"));
  EXPECT_EQ(getOr((std::map<int, std::string>{{1, "x"}}), 2), "");
  EXPECT_EQ(number("FF", 16), 255u);
  EXPECT_THROW(parseUnsigned("3.1"), std::invalid_argument);
  EXPECT_THROW(parseUnsigned("-1"), std::invalid_argument);
  EXPECT_TRUE(inRange(1, 1, 1));
  EXPECT_FALSE(inRange(5, 1, 4));
}

TEST(SharedUtilities, GregorianDatesAndZones) {
  EXPECT_EQ(daysBetween(Date::parse("1900-02-28"), Date::parse("1900-03-01")), 1);
  EXPECT_EQ(daysBetween(Date::parse("2000-03-01"), Date::parse("2000-02-28")), -2);
  EXPECT_THROW(daysBetween(Date{}, Date::parse("2023-02-29")), std::invalid_argument);
  EXPECT_TRUE(Date::parse("1899-12-31").valid());
  auto utc = parseTimestamp("2025-01-01T04:30:01Z");
  ASSERT_TRUE(utc);
  EXPECT_EQ(utc, parseTimestamp("2025-01-01T00:30:01.123-04:00"));
  EXPECT_EQ(utc, parseTimestamp("2025-01-01T10:00:01+05:30"));
  EXPECT_FALSE(parseTimestamp("2025-01-01T10:00:01"));
  EXPECT_FALSE(parseTimestamp("2025-02-29T10:00:01Z"));
  EXPECT_FALSE(parseTimestamp("2025-01-01T10:00:01-24:00"));
}

TEST(SharedUtilities, CanonicalBase64) {
  EXPECT_EQ(base64Encode({0, 255, 1, 0}), "AP8BAA==");
  EXPECT_EQ(base64Decode("AP8BAA=="), (std::vector<std::uint8_t>{0, 255, 1, 0}));
  EXPECT_TRUE(base64Decode("").empty());
  for (auto bad : {"AA", "AB==", "AA=Z", "====", " AA=", "AA==AA=="})
    EXPECT_THROW(base64Decode(bad), std::invalid_argument);
}

TEST(SharedUtilities, NativePathsAndExclusiveReplacement) {
  test_support::TempDir dir;
  const auto file = dir.path / PathFromUtf8("café.txt");
  EXPECT_EQ(PathFromUtf8(PathToUtf8(file)), file);
  writeFileAtomic(file, "old");
  auto tmp = file;
  tmp += ".tmp";
  writeFile(tmp, "reserved");
  EXPECT_THROW(writeFileAtomic(file, "new"), std::runtime_error);
  auto read = [](const auto& path) {
    std::ifstream in(path, std::ios::binary);
    return std::string(std::istreambuf_iterator<char>(in), {});
  };
  EXPECT_EQ(read(file), "old");
  EXPECT_EQ(read(tmp), "reserved");
  std::filesystem::remove(tmp);
  writeFileAtomic(file, std::string("new\0", 4));
  EXPECT_EQ(read(file), std::string("new\0", 4));
  EXPECT_FALSE(std::filesystem::exists(tmp));
  EXPECT_THROW(writeFileAtomic(dir.path, "failed"), std::filesystem::filesystem_error);
  EXPECT_FALSE(std::filesystem::exists(dir.path.string() + ".tmp"));
}

TEST(SharedUtilities, RejectInvalidContainers) {
  EXPECT_THROW(parseRsaPkcs12({}, ""), std::invalid_argument);
  EXPECT_THROW(parseRsaPkcs12({1, 2, 3}, "secret"), std::invalid_argument);
}
