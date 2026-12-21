# HTTP and email with SimpleUtils 1.2

The optional `simpleutils::curl` target provides `CurlClient` and `MailClient`. They share the libcurl setup, TLS checks, timeouts, response limits and MIME handling. The base library works independently. Each operation runs synchronously. Neither client retries a failed submission automatically.

## Build and link

Use a C++17 compiler and libcurl 7.56 or newer with TLS. Email requires a libcurl build with SMTP and IMAP support. Check the protocol list of the corresponding `curl --version` installation. An HTTP-only build cannot send or retrieve email. The clients do not need the optional XML or spreadsheet libraries.

From the `backendutils` directory, run the following commands.

```sh
cmake -S . -B build -DSIMPLEUTILS_BUILD_CURL=ON
cmake --build build --parallel
cmake --install build --prefix "$PWD/stage"
```

Set `CMAKE_PREFIX_PATH` to that installation when configuring the consuming application.

```cmake
find_package(SimpleUtils 1.2 CONFIG REQUIRED COMPONENTS curl)
target_link_libraries(my_app PRIVATE simpleutils::curl)
```

## HTTP requests

```cpp
#include <simpleutils/CurlClient.h>
#include <stdexcept>

std::string createItem(const std::string& url, const std::string& accessToken) {
    simpleutils::HttpRequest request;
    request.url = url;
    request.method = simpleutils::HttpMethod::Post;
    request.headers["Content-Type"] = "application/json";
    request.setBearer(accessToken);
    request.body = R"({"name":"example"})";
    auto reply = simpleutils::CurlClient{}.execute(request);
    if (!reply.transportError.empty()) throw std::runtime_error(reply.transportError);
    if (!reply.ok()) throw std::runtime_error("HTTP " + std::to_string(reply.status));
    return reply.body;
}
```

Use `get`, `post`, `put`, `patch`, `remove` or `upload` for direct calls. For multipart POSTs set the method to `HttpMethod::Post`, call `addField(name, value)` or `addFile(field, filename, bytes, mediaType)`, and leave `body` empty. Files are supplied as in-memory bytes. An empty header value suppresses libcurl's default header.

`CurlResponse::ok()` requires a completed transfer and a 2xx status. An HTTP 404 is a completed response. A timeout or TLS failure sets `transportError` and the body may be incomplete. Response header keys are lowercase and repeated fields are preserved. Invalid arguments and setup failures throw exceptions.

HTTPS with certificate and hostname verification is the default. `CurlOptions::allowHttp` explicitly permits plaintext HTTP for non-sensitive requests. Cookie and Authorization headers require HTTPS. Redirects default to off. Enabling them permits at most five redirects to HTTPS on GET requests without custom headers.

## Send an email

```cpp
#include <simpleutils/MailClient.h>

void sendReport(const simpleutils::MailAccount& smtp, const std::string& recipient,
                const std::string& pdfBytes) {
    simpleutils::Email message;
    message.from = "sender@example.com";
    message.to = {recipient};
    message.subject = "Monthly report";
    message.body = "The report is attached.";
    message.attachments.push_back({"report.pdf", pdfBytes, "application/pdf"});
    simpleutils::MailClient{}.sendEmail(smtp, message);
}
```

Use bare ASCII addresses for the sender and recipients. The sender must be permitted by the provider. The `to`, `cc` and `bcc` vectors support multiple recipients. Blind copies are sent only in the SMTP envelope. The body defaults to UTF-8 plain text. Set `message.html = true` for HTML. Success means the SMTP server accepted the message. Mail failures throw exceptions. If the connection drops during submission, confirm the delivery status before retrying.

## Authenticate and read email

Supply account secrets at runtime from your credential store. The wrapper accepts a password or a provider-issued OAuth 2 access token, one at a time. It does not acquire or refresh tokens. Some providers require an app password or OAuth with the appropriate protocol permissions. Keep credentials and complete messages out of logs.

```cpp
#include <simpleutils/MailClient.h>
#include <optional>

simpleutils::MailAccount smtpAccount(const std::string& user, const std::string& password) {
    simpleutils::MailAccount smtp;
    smtp.host = "smtp.example.com";
    smtp.username = user;
    smtp.password = password;
    smtp.security = simpleutils::MailSecurity::StartTls;
    return smtp;
}

std::optional<simpleutils::ReceivedEmail> readUnread(const std::string& user,
                                                   const std::string& accessToken) {
    simpleutils::MailAccount imap;
    imap.host = "imap.example.com";
    imap.username = user;
    imap.accessToken = accessToken;
    simpleutils::MailClient client;
    const auto ids = client.listUids(imap, "INBOX", true);
    if (ids.empty()) return std::nullopt;
    return client.readEmail(imap, ids.front(), "INBOX");
}
```

| Security | SMTP default port | IMAP default port |
|---|---:|---:|
| `MailSecurity::ImplicitTls` (default) | 465 | 993 |
| `MailSecurity::StartTls` | 587 | 143 |

Set `account.port` to override a default. Use a DNS hostname or IPv4 address without a scheme. Both modes require verified TLS. STARTTLS fails if the server cannot upgrade. `CurlOptions::caBundle` can point to a trusted CA file for private servers. The default connection timeout is 6 seconds, total timeout 30 seconds, and response limit 16 MiB including the encoded mail content.

`listUids(imap)` lists all message UIDs in INBOX. Passing `true` as the third argument filters unread messages. UIDs are scoped to a mailbox and its UIDVALIDITY. Refresh the list if the mailbox is recreated. **Fetching a full message can mark it as read.** No messages are deleted or moved.

`ReceivedEmail` contains `uid`, `from`, `subject`, `headers`, `text`, `html`, `attachments` and `raw`. Use `MailClient::parseEmail(raw)` on saved messages. The reader handles common multipart messages, UTF-8 encoded words, Base64 and quoted-printable. It extracts the first plain-text and HTML body and common named attachments. It does not transcode legacy charsets or implement every MIME parameter extension. Use the original RFC 5322 bytes for specialized parsing. Treat HTML and attachment filenames as untrusted input. The client never renders HTML or saves attachments automatically.

## Local tests

With GoogleTest installed, configure with both `-DSIMPLEUTILS_BUILD_TESTS=ON` and `-DSIMPLEUTILS_BUILD_CURL=ON`, build, then run `ctest --test-dir build -R 'CurlClient|MailClient' --output-on-failure`. The round-trip test needs Python 3.8+ and an OpenSSL CLI supporting `req -addext`. It generates an ephemeral certificate and uses loopback servers with synthetic credentials.
