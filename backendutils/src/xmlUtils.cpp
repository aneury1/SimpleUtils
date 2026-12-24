#include "simpleutils/xmlUtils.h"

#include <libxml/parser.h>
#include <libxml/xmlschemas.h>

#include <climits>
#include <stdexcept>

namespace simpleutils::xml {
Doc Parse(std::string_view input, std::size_t limit, bool discardBlanks, const char* encoding) {
  Doc doc(nullptr, xmlFreeDoc);
  if (input.empty() || input.size() > limit || input.size() > INT_MAX) return doc;
  const int flags = XML_PARSE_NONET | XML_PARSE_NOERROR | XML_PARSE_NOWARNING |
                    (discardBlanks ? XML_PARSE_NOBLANKS : 0);
  doc.reset(xmlReadMemory(input.data(), static_cast<int>(input.size()), nullptr, encoding, flags));
  if (doc && (doc->intSubset || doc->extSubset || !Root(doc))) doc.reset();
  return doc;
}

std::string Name(Node node) {
  return node && node->name ? reinterpret_cast<const char*>(node->name) : "";
}
namespace {
std::string takeText(xmlChar* buffer) {
  std::unique_ptr<xmlChar, xmlFreeFunc> text(buffer, xmlFree);
  return text ? reinterpret_cast<const char*>(text.get()) : "";
}
}  // namespace
std::string Attr(Node node, const char* key) {
  return node ? takeText(xmlGetProp(node, X(key))) : "";
}
std::string Content(Node node) { return node ? takeText(xmlNodeGetContent(node)) : ""; }
std::vector<Node> Children(Node parent) {
  std::vector<Node> result;
  for (auto node = parent ? parent->children : nullptr; node; node = node->next)
    if (node->type == XML_ELEMENT_NODE) result.push_back(node);
  return result;
}
Node Child(Node parent, const char* name) {
  for (auto node = parent ? parent->children : nullptr; node; node = node->next)
    if (node->type == XML_ELEMENT_NODE && xmlStrEqual(node->name, X(name))) return node;
  return nullptr;
}
std::string Serialize(xmlDoc* document) {
  xmlChar* buffer = nullptr;
  int size = 0;
  xmlDocDumpMemoryEnc(document, &buffer, &size, "UTF-8");
  std::unique_ptr<xmlChar, xmlFreeFunc> contents(buffer, xmlFree);
  if (!contents || size <= 0) throw std::runtime_error("No se pudo serializar XML.");
  return {reinterpret_cast<const char*>(contents.get()), static_cast<std::size_t>(size)};
}

namespace {
// libxml2 changed the callback's error pointer to const in version 2.12.
template <class Error>
void capture(void* context, Error* error) noexcept {
  if (!error) return;
  auto& result = *static_cast<SchemaResult*>(context);
  try {
    if (result.field.empty() && error->node) result.field = Name(static_cast<Node>(error->node));
    if (error->message && result.message.size() < 8192)
      result.message.append(error->message, 0, 8192 - result.message.size());
  } catch (...) {
    // Diagnostics are optional. Never propagate an exception across the C callback.
  }
}
}  // namespace
SchemaResult Validate(xmlDoc* document, std::string_view text) {
  if (!document || text.empty() || text.size() > INT_MAX)
    throw std::invalid_argument("Invalid XML or schema input");
  std::unique_ptr<xmlSchemaParserCtxt, decltype(&xmlSchemaFreeParserCtxt)> parser(
      xmlSchemaNewMemParserCtxt(text.data(), static_cast<int>(text.size())),
      xmlSchemaFreeParserCtxt);
  if (!parser) throw std::runtime_error("Cannot initialize XSD parser");
  std::unique_ptr<xmlSchema, decltype(&xmlSchemaFree)> schema(xmlSchemaParse(parser.get()),
                                                              xmlSchemaFree);
  if (!schema) throw std::runtime_error("Invalid XSD");
  std::unique_ptr<xmlSchemaValidCtxt, decltype(&xmlSchemaFreeValidCtxt)> validator(
      xmlSchemaNewValidCtxt(schema.get()), xmlSchemaFreeValidCtxt);
  if (!validator) throw std::runtime_error("Cannot initialize XSD validator");
  SchemaResult result{};
  xmlSchemaSetValidStructuredErrors(validator.get(), capture, &result);
  result.valid = xmlSchemaValidateDoc(validator.get(), document) == 0;
  return result;
}
}  // namespace simpleutils::xml
