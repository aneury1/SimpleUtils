#include <simpleutils/CurlClient.h>
#include <simpleutils/MailClient.h>

#include <iostream>
#include <stdexcept>

using namespace simpleutils;
void require(bool ok, const char* message) {
  if (!ok) throw std::runtime_error(message);
}
int main(int argc, char** argv) try {
  if (argc != 6) return 2;
  CurlOptions options;
  options.requestTimeout = std::chrono::seconds(4);
  options.caBundle = argv[1];
  auto base = std::string("https://127.0.0.1:") + argv[2];
  require(!CurlClient().get(base).transportError.empty(), "Untrusted TLS accepted");
  CurlClient http(options);
  auto reply = http.get(base);
  if (!reply.ok()) std::cerr << "HTTPS " << reply.status << " " << reply.transportError << "\n";
  require(reply.ok() && reply.body == "GET:" && reply.headers.count("x-extra") == 2, "GET headers");
  require(http.post(base, std::string("a\0b", 3)).body == std::string("POST:a\0b", 8),
          "Binary POST");
  require(http.put(base, "x").body == "PUT:x", "PUT");
  require(http.patch(base, "p").body == "PATCH:p", "PATCH");
  require(http.remove(base).body == "DELETE:", "DELETE");
  require(http.get(base + "/redirect").status == 302, "Followed redirect");
  auto failed = http.get(base + "/missing");
  require(!failed.ok() && failed.status == 404 && failed.transportError.empty(), "Status mapping");
  HttpRequest form;
  form.url = base + "/upload";
  form.method = HttpMethod::Post;
  form.setBearer("example");
  form.addField("first", "value");
  form.addFile("file", "example.bin", std::string("a\0b", 3));
  require(http.execute(form).ok(), "multipart POST");
  options.maxResponseSize = 3;
  require(!CurlClient(options).get(base).transportError.empty(), "Exceeded body limit");
  options.maxResponseSize = 65536;

  MailClient mail(options);
  MailAccount smtp{"127.0.0.1", static_cast<std::uint16_t>(std::stoi(argv[3])), "user",
                   "test-only"};
  Email email;
  email.from = "sender@example.test";
  email.to = {"to@example.test"};
  email.cc = {"cc@example.test"};
  email.bcc = {"hidden@example.test"};
  email.subject = "Confirmación de recepción";
  email.body = "Mensaje de prueba";
  email.attachments.push_back({"data.bin", std::string("a\0b", 3)});
  mail.sendEmail(smtp, email);
  MailAccount imap = smtp;
  imap.port = static_cast<std::uint16_t>(std::stoi(argv[4]));
  require(mail.listUids(imap, "INBOX", true) == std::vector<std::uint32_t>{42},
          "UID SEARCH UNSEEN");
  require(mail.listUids(imap) == std::vector<std::uint32_t>({12, 42}), "UID SEARCH ALL");
  auto message = mail.readEmail(imap, 42);
  require(message.uid == 42 && message.subject == email.subject && message.text == email.body &&
              message.from == "<sender@example.test>" && message.headers.count("bcc") == 0,
          "IMAP read");
  require(message.attachments.size() == 1 && message.attachments.front().filename == "data.bin" &&
              message.attachments.front().data == email.attachments.front().data,
          "IMAP attachment");
  smtp.security = MailSecurity::StartTls;
  smtp.port = static_cast<std::uint16_t>(std::stoi(argv[5]));
  smtp.accessToken = "synthetic-access-token";
  smtp.password.clear();
  email.body = "<p>Hello</p>";
  email.html = true;
  email.attachments.clear();
  mail.sendEmail(smtp, email);
  std::cout << "HTTPS, SMTPS, IMAPS and SMTP STARTTLS passed\n";
} catch (const std::exception& e) {
  std::cerr << e.what() << '\n';
  return 1;
}
