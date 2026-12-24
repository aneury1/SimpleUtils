#include <gtest/gtest.h>
#include <simpleutils/CurlClient.h>
#include <simpleutils/MailClient.h>

#include <stdexcept>

using namespace simpleutils;

TEST(CurlClient, RejectsInvalidRequestsBeforeConnecting) {
  CurlClient client;
  EXPECT_THROW(client.get("file:///example"), std::invalid_argument);
  EXPECT_THROW(client.get("http://127.0.0.1"), std::invalid_argument);
  EXPECT_THROW(client.get("https://127.0.0.1", {{"X-Test", "a\r\nB: 1"}}), std::invalid_argument);
  EXPECT_THROW(client.get("https://127.0.0.1", {{"Content-Length", "42"}}), std::invalid_argument);
  HttpRequest form;
  form.url = "https://127.0.0.1";
  form.addField("text", "x");
  EXPECT_THROW(client.execute(form), std::invalid_argument);
  form.method = HttpMethod::Post;
  form.body = "x";
  EXPECT_THROW(client.execute(form), std::invalid_argument);
  CurlOptions options;
  options.requestTimeout = std::chrono::milliseconds(0);
  EXPECT_THROW(CurlClient(options).get(form.url), std::invalid_argument);
}

TEST(CurlClient, NoRedirectWithSecrets) {
  CurlOptions options;
  options.followRedirects = true;
  EXPECT_THROW(CurlClient(options).get("https://127.0.0.1", {{"X-Auth", "example"}}),
               std::invalid_argument);
}

TEST(MailClient, RejectsInvalidEnvelopeAndHeaders) {
  MailClient client;
  MailAccount account{"127.0.0.1", 0, "user", "test-only"};
  Email email;
  email.from = "sender@example.test";
  EXPECT_THROW(client.sendEmail(account, email), std::invalid_argument);
  email.to = {"to@example.test"};
  email.subject = "test\r\nBcc: other@example.test";
  EXPECT_THROW(client.sendEmail(account, email), std::invalid_argument);
  email.subject = "test";
  email.cc = {"other@example.test\n"};
  EXPECT_THROW(client.sendEmail(account, email), std::invalid_argument);
  EXPECT_THROW(client.readEmail(account, 0), std::invalid_argument);
  EXPECT_THROW(client.listUids(account, "INBOX\r\n"), std::invalid_argument);
  account.accessToken = "token";
  EXPECT_THROW(client.listUids(account), std::invalid_argument);
}

TEST(MailClient, ReadsMultipartAlternativeAndEncodedSubject) {
  const std::string raw =
      "Subject: =?UTF-8?Q?Prueba_de_?=\r\n =?UTF-8?B?Y2Fmw6k=?=\r\n"
      "Content-Type: multipart/alternative; boundary=\"abc\"\r\n\r\n"
      "--abc\r\nContent-Type: text/plain; charset=UTF-8\r\n"
      "Content-Transfer-Encoding: quoted-printable\r\n\r\nCaf=C3=A9=\r\n!\r\n"
      "--abc\r\nContent-Type: text/html\r\n\r\n<p>Hello</p>\r\n--abc--\r\n";
  auto email = MailClient::parseEmail(raw);
  EXPECT_EQ(email.raw, raw);
  EXPECT_EQ(email.subject, "Prueba de café");
  EXPECT_EQ(email.text, "Café!");
  EXPECT_EQ(email.html, "<p>Hello</p>");
}
TEST(MailClient, RejectsMalformedMessage) {
  EXPECT_THROW(MailClient::parseEmail("no headers"), std::invalid_argument);
  EXPECT_THROW(MailClient::parseEmail("Content-Transfer-Encoding: base64\n\n????"),
               std::invalid_argument);
  EXPECT_THROW(MailClient::parseEmail("X: " + std::string(131072, 'x') + "\n\n"),
               std::invalid_argument);
}
