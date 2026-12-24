"""Loopback integration tests. Generate a temporary CA, never contact a provider."""
import base64
import contextlib
import email
import email.policy
import http.server
import pathlib
import socketserver
import ssl
import subprocess
import sys
import tempfile
import threading


class Web(http.server.BaseHTTPRequestHandler):
    def log_message(self, *_):
        pass

    def request_body(self):
        data = self.rfile.read(int(self.headers.get("Content-Length", 0)))
        if self.path == "/upload":
            assert self.headers["Authorization"] == "Bearer example"
            assert b'name="first"' in data and b'filename="example.bin"' in data
            assert b"a\0b" in data
        code = {"/redirect": 302, "/missing": 404}.get(self.path, 200)
        self.send_response(code)
        if code == 302:
            self.send_header("Location", "/")
        for value in ("one", "two"):
            self.send_header("X-Extra", value)
        self.send_header("Content-Length", str(len(self.command) + 1 + len(data)))
        self.end_headers()
        self.wfile.write(self.command.encode() + b":" + data)

    do_GET = do_POST = do_DELETE = do_PATCH = do_PUT = request_body


class LineServer(socketserver.StreamRequestHandler):
    def send(self, line):
        self.wfile.write(line + b"\r\n")

    def read(self):
        line = self.rfile.readline(65536)
        if not line:
            raise ConnectionError("Unexpected client disconnect")
        return line.rstrip(b"\r\n")


class SMTP(LineServer):
    def handle(self):
        secure = isinstance(self.connection, ssl.SSLSocket)
        authenticated = False
        recipients = []
        self.send(b"220 localhost")
        while True:
            line = self.read()
            cmd = line.split()[0].upper()
            if cmd == b"EHLO":
                self.send(b"250-localhost")
                self.send(b"250 AUTH PLAIN XOAUTH2" if secure else b"250 STARTTLS")
            elif cmd == b"STARTTLS":
                self.send(b"220 Ready")
                self.request = self.server.context.wrap_socket(self.request, server_side=True)
                self.setup()
                secure = True
            elif cmd == b"AUTH":
                assert secure
                fields = line.split()
                if len(fields) == 2:
                    self.send(b"334 ")
                    fields.append(self.read())
                secret = base64.b64decode(fields[2])
                if fields[1] == b"PLAIN":
                    assert secret == b"\x00user\x00test-only"
                else:
                    assert fields[1] == b"XOAUTH2" and b"Bearer synthetic-access-token" in secret
                authenticated = True
                self.send(b"235 OK")
            elif cmd == b"MAIL":
                assert authenticated and b"sender@example.test" in line
                self.send(b"250 OK")
            elif cmd == b"RCPT":
                recipients.append(line)
                self.send(b"250 OK")
            elif cmd == b"DATA":
                self.send(b"354 Proceed")
                lines = []
                while True:
                    line = self.read()
                    if line == b".":
                        break
                    lines.append(line)
                raw = b"\r\n".join(lines) + b"\r\n"
                assert len(recipients) == 3 and b"hidden@example.test" not in raw
                msg = email.message_from_bytes(raw, policy=email.policy.default)
                assert msg["Subject"] == "Confirmación de recepción"
                if self.server.starttls:
                    assert msg.get_body().get_content() == "<p>Hello</p>"
                else:
                    assert msg.get_body().get_content() == "Mensaje de prueba"
                    assert next(msg.iter_attachments()).get_payload(decode=True) == b"a\0b"
                    self.server.state["message"] = raw
                self.send(b"250 Queued")
            elif cmd == b"QUIT":
                self.send(b"221 Bye")
                return
            else:
                raise AssertionError(cmd)


class IMAP(LineServer):
    def handle(self):
        self.send(b"* OK IMAP4rev1")
        selected = False
        authenticated = False
        while True:
            tag, cmd = self.read().split(b" ", 1)
            if cmd == b"CAPABILITY":
                self.send(b"* CAPABILITY IMAP4rev1")
            elif cmd.startswith(b"LOGIN "):
                assert b"user" in cmd and b"test-only" in cmd
                authenticated = True
            elif cmd.startswith(b"SELECT "):
                assert authenticated and b"INBOX" in cmd
                selected = True
                self.send(b"* 2 EXISTS")
                self.send(b"* OK [UIDVALIDITY 123] Current")
            elif cmd.startswith(b"UID SEARCH "):
                assert selected
                self.send(b"* SEARCH 42" if cmd.endswith(b"UNSEEN") else b"* SEARCH 12 42")
            elif cmd.startswith(b"UID FETCH 42 "):
                assert selected
                msg = self.server.state["message"]
                self.send(b"* 2 FETCH (UID 42 BODY[] {%d}" % len(msg))
                self.wfile.write(msg)
                self.send(b")")
            elif cmd == b"LOGOUT":
                self.send(b"* BYE")
                self.send(tag + b" OK")
                return
            else:
                raise AssertionError(cmd)
            self.send(tag + b" OK completed")


@contextlib.contextmanager
def serve(handler, context, state, starttls=False):
    with socketserver.ThreadingTCPServer(("127.0.0.1", 0), handler) as server:
        server.state, server.context, server.starttls = state, context, starttls
        if not starttls:
            server.socket = context.wrap_socket(server.socket, server_side=True)
        worker = threading.Thread(target=server.serve_forever, args=(0.05,), daemon=True)
        worker.start()
        try:
            yield str(server.server_address[1])
        finally:
            server.shutdown()
            worker.join()


def main():
    with tempfile.TemporaryDirectory() as tmp, contextlib.ExitStack() as stack:
        cert = pathlib.Path(tmp) / "cert.pem"
        key = pathlib.Path(tmp) / "key.pem"
        subprocess.run([sys.argv[2], "req", "-newkey", "rsa:2048", "-nodes", "-x509",
                        "-days", "1", "-subj", "/CN=localhost", "-addext",
                        "subjectAltName=IP:127.0.0.1", "-keyout", key, "-out", cert],
                       check=True, stderr=subprocess.PIPE)
        context = ssl.SSLContext(ssl.PROTOCOL_TLS_SERVER)
        context.load_cert_chain(cert, key)
        state = {}
        ports = [stack.enter_context(serve(h, context, state, tls))
                 for h, tls in [(Web, False), (SMTP, False), (IMAP, False), (SMTP, True)]]
        subprocess.run([sys.argv[1], cert, *ports], check=True, timeout=30)


if __name__ == "__main__":
    main()
