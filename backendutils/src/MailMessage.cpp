#include <algorithm>
#include <stdexcept>

#include "simpleutils/MailClient.h"
#include "simpleutils/encodingUtils.h"
#include "simpleutils/stringUtils.h"

namespace simpleutils {
namespace {
using Headers = decltype(ReceivedEmail::headers);
std::string field(const Headers& headers, const std::string& name) {
  auto it = headers.find(name);
  return it == headers.end() ? "" : it->second;
}
std::string decode(std::string_view input, const std::string& encoding) {
  if (encoding == "base64" || encoding == "b") {
    std::string compact;
    for (char c : input)
      if (c != ' ' && c != '\r' && c != '\n' && c != '\t') compact += c;
    return toString(base64Decode(compact));
  }
  if (encoding != "quoted-printable" && encoding != "q") return std::string(input);
  std::string result;
  while (!input.empty()) {
    if (startsWith(input, "=\r\n"))
      input.remove_prefix(3);
    else if (startsWith(input, "=\n"))
      input.remove_prefix(2);
    else if (input.front() == '=' && input.size() >= 3) {
      result += static_cast<char>(fromHex(input.substr(1, 2)).front());
      input.remove_prefix(3);
    } else {
      result += encoding == "q" && input.front() == '_' ? ' ' : input.front();
      input.remove_prefix(1);
    }
  }
  return result;
}
// Decode common UTF-8 encoded words. Preserve unfamiliar fields verbatim.
std::string headerText(std::string_view value) {
  std::string result;
  bool previousWord = false;
  while (!value.empty()) {
    const auto pos = value.find("=?");
    if (pos == value.npos) break;
    auto word = value.substr(pos);
    if (word.size() < 12 || toLower(word.substr(0, 8)) != "=?utf-8?" || word[9] != '?' ||
        word.find("?=", 10) == word.npos)
      break;
    const auto encoding = toLower(word.substr(8, 1));
    if (encoding != "b" && encoding != "q") break;
    const auto end = word.find("?=", 10);
    try {
      auto text = decode(word.substr(10, end - 10), encoding);
      if (!previousWord || !trim(value.substr(0, pos)).empty()) result += value.substr(0, pos);
      result += text;
    } catch (const std::invalid_argument&) {
      break;
    }
    previousWord = true;
    value = word.substr(end + 2);
  }
  result += value;
  return result;
}

Headers parseHeaders(std::string_view& input) {
  Headers result;
  auto current = result.end();
  const auto original = input.size();
  while (true) {
    auto end = input.find('\n');
    if (end == input.npos || original - input.size() + end > 128 * 1024)
      throw std::invalid_argument("Invalid or oversized MIME headers");
    auto line = input.substr(0, end);
    input.remove_prefix(end + 1);
    if (!line.empty() && line.back() == '\r') line.remove_suffix(1);
    if (line.empty()) return result;
    if ((line.front() == ' ' || line.front() == '\t') && current != result.end()) {
      current->second += " " + trim(line);
      continue;
    }
    const auto colon = line.find(':');
    if (colon == line.npos || !colon) throw std::invalid_argument("Malformed email header");
    current = result.emplace(toLower(line.substr(0, colon)), trim(line.substr(colon + 1)));
  }
}

std::string parameterValue(const std::string& type, std::string_view key) {
  for (const auto& parameter : split(type, ";")) {
    auto eq = parameter.find('=');
    if (eq == parameter.npos || toLower(trim(parameter.substr(0, eq))) != key) continue;
    auto name = trim(parameter.substr(eq + 1));
    if (name.size() >= 2 && name.front() == '"' && name.back() == '"')
      name = name.substr(1, name.size() - 2);
    return name;
  }
  return {};
}
void readPart(ReceivedEmail& result, const Headers& headers, std::string_view body, unsigned depth,
              unsigned& count) {
  if (depth > 12 || ++count > 512) throw std::length_error("Too many MIME parts");
  const auto type = field(headers, "content-type");
  const auto media = toLower(trim(type.substr(0, type.find(';'))));
  const auto disposition = field(headers, "content-disposition");
  auto filename = parameterValue(disposition, "filename");
  if (filename.empty()) filename = parameterValue(type, "name");
  const auto encoding = toLower(field(headers, "content-transfer-encoding"));
  if (!filename.empty() || startsWith(toLower(disposition), "attachment")) {
    result.attachments.push_back({headerText(filename), decode(body, encoding), media});
    return;
  }
  if (startsWith(media, "multipart/")) {
    const auto boundary = parameterValue(type, "boundary");
    if (boundary.empty() || boundary.size() > 70) return;
    const auto delimiter = "--" + boundary;
    std::size_t begin = body.npos;
    for (auto pos = body.find(delimiter); pos != body.npos;
         pos = body.find(delimiter, pos + delimiter.size())) {
      if (pos && body[pos - 1] != '\n') continue;
      const auto end = body.find('\n', pos);
      const auto marker = trim(body.substr(pos, end - pos));
      if (marker != delimiter && marker != delimiter + "--") continue;
      if (begin != body.npos && pos > begin) {
        auto part = body.substr(begin, pos - begin);
        if (endsWith(part, "\r\n"))
          part.remove_suffix(2);
        else if (endsWith(part, "\n"))
          part.remove_suffix(1);
        auto partHeaders = parseHeaders(part);
        readPart(result, partHeaders, part, depth + 1, count);
      }
      if (marker != delimiter || end == body.npos) break;
      begin = end + 1;
    }
    return;
  }
  if (!media.empty() && media != "text/plain" && media != "text/html") return;
  auto& content = media == "text/html" ? result.html : result.text;
  if (content.empty()) content = decode(body, encoding);
}
}  // namespace

ReceivedEmail MailClient::parseEmail(std::string raw) {
  ReceivedEmail result;
  std::string_view body(raw);
  result.headers = parseHeaders(body);
  result.subject = headerText(field(result.headers, "subject"));
  result.from = headerText(field(result.headers, "from"));
  unsigned count = 0;
  readPart(result, result.headers, body, 0, count);
  result.raw = std::move(raw);
  return result;
}
}  // namespace simpleutils
