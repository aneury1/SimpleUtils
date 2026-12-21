#include <gtest/gtest.h>
#include <simpleutils/xlsxUtils.h>
#include <simpleutils/xmlUtils.h>

namespace xml = simpleutils::xml;
TEST(XmlUtils, LimitsWhitespaceAndElements) {
  EXPECT_FALSE(xml::Parse("<a/>", 3));
  EXPECT_FALSE(xml::Parse("<a>", 10));
  EXPECT_FALSE(xml::Parse("<!DOCTYPE a><a/>", 32));
  auto doc = xml::Parse("<a> <b name='n'>x&amp;y</b> </a>", 128);
  ASSERT_TRUE(doc);
  auto root = xml::Root(doc);
  EXPECT_EQ(xml::Content(root), " x&y ");
  EXPECT_EQ(xml::Children(root).size(), 1u);
  auto child = xml::Child(root, "b");
  EXPECT_EQ(xml::Attr(child, "name"), "n");
  EXPECT_EQ(xml::Content(child), "x&y");
  EXPECT_EQ(xml::Child(nullptr, "b"), nullptr);
  EXPECT_TRUE(xml::Parse(xml::Serialize(doc.get()), 256));
}
TEST(XmlUtils, Schema) {
  const auto schema = R"(<xs:schema xmlns:xs="http://www.w3.org/2001/XMLSchema">
    <xs:element name="count" type="xs:integer"/></xs:schema>)";
  EXPECT_TRUE(xml::Validate(xml::Parse("<count>5</count>", 100).get(), schema).valid);
  auto error = xml::Validate(xml::Parse("<count>x</count>", 100).get(), schema);
  EXPECT_FALSE(error.valid);
  EXPECT_EQ(error.field, "count");
  EXPECT_FALSE(error.message.empty());
}
TEST(Workbook, RejectMissingFile) {
  EXPECT_THROW(simpleutils::xlsx::readWorkbook("missing-file.xlsx"), std::runtime_error);
}
