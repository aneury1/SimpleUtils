#pragma once
#include <libxml/tree.h>

#include <memory>
#include <string>
#include <string_view>
#include <vector>

namespace simpleutils::xml {
using Doc = std::unique_ptr<xmlDoc, decltype(&xmlFreeDoc)>;
using Node = xmlNode*;
inline const xmlChar* X(const char* text) { return reinterpret_cast<const xmlChar*>(text); }
inline Node Root(const Doc& doc) { return xmlDocGetRootElement(doc.get()); }

// Empty, oversized, malformed and DTD-bearing inputs return a null document.
// Keep whitespace unless the caller explicitly requests normalization.
Doc Parse(std::string_view input, std::size_t limit, bool discardBlanks = false,
          const char* encoding = nullptr);
std::string Name(Node node);
std::string Attr(Node node, const char* key);
std::string Content(Node node);
std::vector<Node> Children(Node node);
Node Child(Node parent, const char* name);
std::string Serialize(xmlDoc* document);

// Schema text must be trusted, e.g. bundled with the application.
struct SchemaResult {
  bool valid;
  std::string field;
  std::string message;
};
SchemaResult Validate(xmlDoc* document, std::string_view schema);
}  // namespace simpleutils::xml
