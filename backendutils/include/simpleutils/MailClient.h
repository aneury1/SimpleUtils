#pragma once
#include <cstdint>
#include <map>
#include <utility>
#include <vector>

#include "CurlOptions.h"

namespace simpleutils {
enum class MailSecurity { ImplicitTls, StartTls };
struct MailAccount {
  std::string host;        // Hostname only. No scheme or embedded credentials.
  std::uint16_t port = 0;  // 0 selects 465/587 (SMTP) or 993/143 (IMAP).
  std::string username;
  std::string password;
  std::string accessToken;  // Provide either a password or an OAuth access token.
  MailSecurity security = MailSecurity::ImplicitTls;
};
struct MailAttachment {
  std::string filename;
  std::string data;
  std::string contentType = "application/octet-stream";
};
struct Email {
  std::string from;
  std::vector<std::string> to, cc, bcc;
  std::string subject;
  std::string body;
  bool html = false;
  std::vector<MailAttachment> attachments;
};
struct ReceivedEmail {
  std::uint32_t uid = 0;
  std::string raw;  // Original RFC 5322 message, including MIME attachments.
  std::multimap<std::string, std::string> headers;
  std::string subject, from, text, html;
  // Untrusted filenames are metadata only. The reader never writes them to disk.
  std::vector<MailAttachment> attachments;
};
// Failures throw. Never retry a failed SMTP submission without checking delivery.
class MailClient {
 public:
  explicit MailClient(CurlOptions options = {}) : options_(std::move(options)) {}
  void sendEmail(const MailAccount& smtp, const Email& email) const;
  std::vector<std::uint32_t> listUids(const MailAccount& imap, const std::string& mailbox = "INBOX",
                                      bool unreadOnly = false) const;
  // UID is scoped to the selected mailbox. IMAP BODY[] can set the Seen flag.
  ReceivedEmail readEmail(const MailAccount& imap, std::uint32_t uid,
                          const std::string& mailbox = "INBOX") const;
  static ReceivedEmail parseEmail(std::string raw);

 private:
  CurlOptions options_;
};
}  // namespace simpleutils
