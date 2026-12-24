#include "simpleutils/xlsxUtils.h"

#include <archive.h>
#include <archive_entry.h>

#include <stdexcept>

#include "simpleutils/NumberUtils.h"
#include "simpleutils/stringUtils.h"
#include "simpleutils/xmlUtils.h"

namespace simpleutils::xlsx {
namespace {
using namespace simpleutils::xml;
Doc parsePart(const std::string& input) {
  auto doc = xml::Parse(input, 64 * 1024 * 1024, true);
  if (!doc) throw std::runtime_error("XML XLSX inválido o DTD prohibido.");
  return doc;
}
void Texts(Node n, std::string& s) {
  for (auto c : Children(n)) {
    if (Name(c) == "t")
      s += Content(c);
    else if (Name(c) == "r")
      Texts(c, s);
  }
}
std::map<std::string, std::string> ReadZip(const std::filesystem::path& path) {
  std::unique_ptr<archive, decltype(&archive_read_free)> a(archive_read_new(), archive_read_free);
  if (!a) throw std::runtime_error("No se pudo iniciar el lector XLSX.");
  archive_read_support_filter_none(a.get());
  archive_read_support_format_zip(a.get());
#ifdef _WIN32
  int rc = archive_read_open_filename_w(a.get(), path.c_str(), 10240);
#else
  int rc = archive_read_open_filename(a.get(), path.c_str(), 10240);
#endif
  if (rc != ARCHIVE_OK) throw std::runtime_error("No se pudo abrir XLSX.");
  std::map<std::string, std::string> files;
  archive_entry* e = nullptr;
  std::size_t total = 0;
  unsigned entries = 0;
  while ((rc = archive_read_next_header(a.get(), &e)) == ARCHIVE_OK) {
    if (++entries > 2048) throw std::runtime_error("Demasiadas entradas XLSX.");
    std::string name = archive_entry_pathname(e) ? archive_entry_pathname(e) : "";
    if (name.rfind("xl/", 0) != 0 || name.size() < 5 ||
        (name.substr(name.size() - 4) != ".xml" && name.substr(name.size() - 5) != ".rels")) {
      archive_read_data_skip(a.get());
      continue;
    }
    if (archive_entry_filetype(e) != AE_IFREG) throw std::runtime_error("Entrada XLSX no regular.");
    std::string data;
    char buf[16384];
    la_ssize_t n;
    while ((n = archive_read_data(a.get(), buf, sizeof buf)) > 0) {
      total += static_cast<std::size_t>(n);
      if (total > 96 * 1024 * 1024 || data.size() + n > 64 * 1024 * 1024)
        throw std::runtime_error("XLSX descomprimido demasiado grande.");
      data.append(buf, static_cast<std::size_t>(n));
    }
    if (n < 0 || !files.emplace(name, std::move(data)).second)
      throw std::runtime_error("XLSX corrupto o entrada duplicada.");
  }
  if (rc != ARCHIVE_EOF) throw std::runtime_error("XLSX corrupto.");
  return files;
}
std::string Column(const std::string& ref) {
  auto p = ref.find_first_not_of("ABCDEFGHIJKLMNOPQRSTUVWXYZ");
  if (p == 0 || p == ref.npos) throw std::runtime_error("Referencia de celda inválida.");
  return ref.substr(0, p);
}
std::vector<Fields> ReadSheet(const std::string& xml, const std::vector<std::string>& strings,
                              const Options& options) {
  auto d = parsePart(xml);
  auto rows = Children(Child(Root(d), "sheetData"));
  std::map<std::string, std::string> header;
  std::vector<Fields> result;
  for (auto row : rows) {
    if (Name(row) != "row") continue;
    Fields f;
    for (auto c : Children(row)) {
      if (Name(c) != "c") continue;
      auto col = Column(Attr(c, "r"));
      auto type = Attr(c, "t");
      auto v = Content(Child(c, "v"));
      if (Child(c, "f"))
        throw std::runtime_error("El conjunto de datos no debe contener fórmulas.");
      if (type == "s") {
        const auto i = parseUnsigned(v);
        if (i >= strings.size()) throw std::runtime_error("Referencia de texto XLSX inválida.");
        v = strings[i];
      } else if (type == "inlineStr") {
        v.clear();
        Texts(Child(c, "is"), v);
      } else if (type == "e" || type == "b")
        throw std::runtime_error("Celda con error o tipo booleano no soportado.");
      if (header.empty() && result.empty() && Attr(row, "r") != "1")
        throw std::runtime_error("Se requiere cabecera en fila 1.");
      if (Attr(row, "r") == "1") {
        auto key = options.header ? options.header(v) : v;
        if (!key.empty()) header.emplace(col, key);
        continue;
      }
      if (v.empty() || (options.skipValue && options.skipValue(v))) continue;
      auto h = header.find(col);
      if (h == header.end()) throw std::runtime_error("Columna activa sin cabecera.");
      if (!f.emplace(h->second, v).second)
        throw std::runtime_error("Columna duplicada: " + h->second);
    }
    if (!f.empty()) {
      result.push_back(std::move(f));
      if (result.size() > options.maxRows) throw std::runtime_error("Demasiadas filas.");
    }
  }
  if (result.empty()) throw std::runtime_error("Hoja sin filas.");
  return result;
}
}  // namespace

Workbook readWorkbook(const std::filesystem::path& path, const Predicate& select,
                      const Options& options) {
  auto files = ReadZip(path);
  auto book = parsePart(files.at("xl/workbook.xml"));
  auto rel = parsePart(files.at("xl/_rels/workbook.xml.rels"));
  std::map<std::string, std::string> targets;
  for (auto n : Children(Root(rel))) {
    auto t = Attr(n, "Target");
    if (Attr(n, "TargetMode") == "External") continue;
    if (!t.empty() && t.front() == '/')
      t.erase(0, 1);
    else
      t = "xl/" + t;
    targets.emplace(Attr(n, "Id"), t);
  }
  std::vector<std::string> strings;
  if (files.count("xl/sharedStrings.xml")) {
    auto d = parsePart(files.at("xl/sharedStrings.xml"));
    for (auto n : Children(Root(d))) {
      std::string v;
      Texts(n, v);
      strings.push_back(std::move(v));
    }
  }
  std::map<std::string, std::vector<Fields>> result;
  for (auto n : Children(Child(Root(book), "sheets"))) {
    auto name = Attr(n, "name");
    if (select && !select(name)) continue;
    std::unique_ptr<xmlChar, xmlFreeFunc> id(
        xmlGetNsProp(n, X("id"),
                     X("http://schemas.openxmlformats.org/officeDocument/2006/relationships")),
        xmlFree);
    std::string key = id ? reinterpret_cast<const char*>(id.get()) : "";
    if (!result.emplace(name, ReadSheet(files.at(targets.at(key)), strings, options)).second)
      throw std::runtime_error("Hoja duplicada.");
  }
  return result;
}
}  // namespace simpleutils::xlsx
