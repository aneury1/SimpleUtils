#include "simpleutils/MailClient.h"

#include <algorithm>
#include <ctime>
#include <iomanip>
#include <limits>
#include <sstream>

#include "CurlTransfer.hpp"
#include "simpleutils/NumberUtils.h"
#include "simpleutils/encodingUtils.h"
#include "simpleutils/httpUtils.h"
#include "simpleutils/stringUtils.h"

namespace simpleutils {
namespace {
using namespace curl_detail;
enum class Service { Smtp, Imap };

std::string endpoint(const MailAccount& account, Service service) {
  singleLine(account.host);
  singleLine(account.username);
  singleLine(account.password);
  singleLine(account.accessToken);
  if (account.host.empty() ||
      account.host.find_first_not_of(
          "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789.-") != std::string::npos)
    throw std::invalid_argument("Provide a mail hostname without a scheme or port");
  if (account.username.empty() || account.password.empty() == account.accessToken.empty())
    throw std::invalid_argument("Provide username and one password or OAuth access token");
  const bool smtp = service == Service::Smtp;
  const bool tls = account.security == MailSecurity::ImplicitTls;
  const int port = account.port ? account.port : smtp ? (tls ? 465 : 587) : (tls ? 993 : 143);
  std::string scheme = smtp ? "smtp" : "imap";
  return scheme + (tls ? "s://" : "://") + account.host + ":" + std::to_string(port) + "/";
}
void authenticate(Transfer& transfer, const MailAccount& account) {
  // For smtp:// and imap://, fail if the server does not offer STARTTLS.
  transfer.set(CURLOPT_USE_SSL, static_cast<long>(CURLUSESSL_ALL));
  transfer.set(CURLOPT_USERNAME, account.username.c_str());
  if (!account.accessToken.empty()) {
    transfer.set(CURLOPT_XOAUTH2_BEARER, account.accessToken.c_str());
    transfer.set(CURLOPT_LOGIN_OPTIONS, "AUTH=XOAUTH2");
  } else {
    transfer.set(CURLOPT_PASSWORD, account.password.c_str());
  }
}
std::string address(const std::string& value) {
  const auto at = value.find('@');
  if (value.size() > 254 || at == 0 || at == value.npos || at + 1 == value.size() ||
      value.find('@', at + 1) != value.npos ||
      value.find_first_not_of(
          "abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789.!#$%&'*+-/=?^_`{|}~@") !=
          value.npos)
    throw std::invalid_argument("Use a bare ASCII email address");
  return "<" + value + ">";
}
std::string dateHeader() {
  const auto time = std::time(nullptr);
  std::tm now{};
#ifdef _WIN32
  if (gmtime_s(&now, &time) != 0)
#else
  if (!gmtime_r(&time, &now))
#endif
    throw std::runtime_error("Cannot obtain mail date");
  std::ostringstream date;
  date.imbue(std::locale::classic());
  date << std::put_time(&now, "%a, %d %b %Y %H:%M:%S +0000");
  return date.str();
}
std::string subjectHeader(const std::string& text) {
  singleLine(text);
  if (!utf8(text) || text.size() > 600)
    throw std::invalid_argument("Invalid or oversized email subject");
  if (std::all_of(text.begin(), text.end(), [](unsigned char c) { return c < 128; }) &&
      text.find("=?") == text.npos)
    return text;
  std::string encoded;
  for (std::size_t start = 0; start < text.size();) {
    auto end = std::min(start + 45, text.size());
    while (end < text.size() && (static_cast<unsigned char>(text[end]) & 0xc0) == 0x80) --end;
    if (start) encoded += " ";
    encoded +=
        "=?UTF-8?B?" +
        base64Encode(reinterpret_cast<const std::uint8_t*>(text.data() + start), end - start) +
        "?=";
    start = end;
  }
  if (encoded.size() > 980) throw std::invalid_argument("Encoded subject too long");
  return encoded;
}
std::string mailboxUrl(const MailAccount& account, const std::string& mailbox) {
  singleLine(mailbox);
  if (mailbox.empty() || mailbox.find_first_of(";?") != mailbox.npos)
    throw std::invalid_argument("Invalid IMAP mailbox");
  return endpoint(account, Service::Imap) + urlEncode(mailbox);
}
std::string imapRequest(const CurlOptions& options, const MailAccount& account,
                        const std::string& url, const char* command) {
  Transfer transfer(options, url, "imap,imaps", CURLPROTO_IMAP | CURLPROTO_IMAPS);
  authenticate(transfer, account);
  transfer.set(CURLOPT_PATH_AS_IS, 1L);
  if (command) transfer.set(CURLOPT_CUSTOMREQUEST, command);
  auto response = transfer.perform();
  if (!response.transportError.empty())
    throw std::runtime_error("IMAP: " + response.transportError);
  return std::move(response.body);
}
}  // namespace

void MailClient::sendEmail(const MailAccount& smtp, const Email& email) const {
  Transfer transfer(options_, endpoint(smtp, Service::Smtp), "smtp,smtps",
                    CURLPROTO_SMTP | CURLPROTO_SMTPS);
  authenticate(transfer, smtp);
  const auto sender = address(email.from);
  transfer.set(CURLOPT_MAIL_FROM, sender.c_str());
  transfer.headers.append("Date: " + dateHeader());
  transfer.headers.append("From: " + sender);
  const auto recipients = [&](const std::vector<std::string>& values, const std::string& field) {
    std::vector<std::string> visible;
    for (const auto& value : values) {
      auto recipient = address(value);
      transfer.recipients.append(recipient);
      if (!field.empty()) visible.push_back(recipient);
    }
    if (!visible.empty()) {
      auto line = field + ": " + join(visible, ", ");
      if (line.size() > 998) throw std::invalid_argument("Recipient list too long");
      transfer.headers.append(line);
    }
  };
  recipients(email.to, "To");
  recipients(email.cc, "Cc");
  recipients(email.bcc, "");
  if (!transfer.recipients.get()) throw std::invalid_argument("Missing recipient");
  transfer.set(CURLOPT_MAIL_RCPT, transfer.recipients.get());
  transfer.headers.append("Subject: " + subjectHeader(email.subject));
  transfer.headers.append("MIME-Version: 1.0");
  auto* body = transfer.part(email.body,
                             email.html ? "text/html; charset=UTF-8" : "text/plain; charset=UTF-8");
  check(curl_mime_encoder(body, "base64"));
  for (const auto& attachment : email.attachments) {
    if (attachment.filename.empty()) throw std::invalid_argument("Missing attachment filename");
    auto* part = transfer.part(attachment.data, attachment.contentType, attachment.filename);
    check(curl_mime_encoder(part, "base64"));
  }
  auto response = transfer.perform();
  if (!response.ok())
    throw std::runtime_error("SMTP " + std::to_string(response.status) + ": " +
                             response.transportError);
}

std::vector<std::uint32_t> MailClient::listUids(const MailAccount& imap, const std::string& mailbox,
                                                bool unreadOnly) const {
  std::istringstream input(imapRequest(options_, imap, mailboxUrl(imap, mailbox),
                                       unreadOnly ? "UID SEARCH UNSEEN" : "UID SEARCH ALL"));
  std::vector<std::uint32_t> result;
  std::string line;
  while (std::getline(input, line)) {
    std::istringstream fields(line);
    std::string marker, tag, id;
    if (!(fields >> marker >> tag) || marker != "*" || toUpper(tag) != "SEARCH") continue;
    while (fields >> id) {
      const auto uid = parseUnsigned(id);
      if (!uid || uid > std::numeric_limits<std::uint32_t>::max())
        throw std::runtime_error("Invalid IMAP UID");
      result.push_back(static_cast<std::uint32_t>(uid));
    }
    return result;
  }
  throw std::runtime_error("Missing IMAP SEARCH response");
}

ReceivedEmail MailClient::readEmail(const MailAccount& imap, std::uint32_t uid,
                                    const std::string& mailbox) const {
  if (!uid) throw std::invalid_argument("Invalid IMAP UID");
  auto url = mailboxUrl(imap, mailbox) + "/;UID=" + std::to_string(uid);
  auto result = parseEmail(imapRequest(options_, imap, url, nullptr));
  result.uid = uid;
  return result;
}
}  // namespace simpleutils
