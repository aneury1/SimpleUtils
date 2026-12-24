#include <openssl/crypto.h>
#include <openssl/err.h>
#include <openssl/evperr.h>
#include <openssl/opensslv.h>
#include <openssl/pkcs12.h>
#include <openssl/pkcs12err.h>
#include <simpleutils/Pkcs12.h>
#include <simpleutils/fileUtils.h>
#if OPENSSL_VERSION_NUMBER >= 0x30000000L
#include <openssl/provider.h>
#endif
#include <stdexcept>
#include <string>

namespace simpleutils {
namespace {
struct ParseError {
  bool unsupported = false;
  bool macFailure = false;
};
ParseError ReadErrors() {
  ParseError result;
  for (unsigned long error = ERR_get_error(); error; error = ERR_get_error()) {
    const int reason = ERR_GET_REASON(error);
    const int lib = ERR_GET_LIB(error);
    result.macFailure |= lib == ERR_LIB_PKCS12 && reason == PKCS12_R_MAC_VERIFY_FAILURE;
#if OPENSSL_VERSION_NUMBER >= 0x30000000L
    result.unsupported |=
        reason == ERR_R_UNSUPPORTED ||
        (lib == ERR_LIB_EVP &&
         (reason == EVP_R_UNSUPPORTED_ALGORITHM || reason == EVP_R_UNKNOWN_PBE_ALGORITHM ||
          reason == EVP_R_UNKNOWN_CIPHER || reason == EVP_R_UNSUPPORTED_CIPHER));
#endif
  }
  return result;
}
Pkcs12Pair TryParse(PKCS12* container, const char* secret, ParseError& error, bool& ok) {
  ERR_clear_error();
  EVP_PKEY* key = nullptr;
  X509* cert = nullptr;
  ok = PKCS12_parse(container, secret, &key, &cert, nullptr) == 1;
  Pkcs12Pair pair;
  pair.privateKey.reset(key);
  pair.certificate.reset(cert);
  error = ReadErrors();
  return pair;
}
#if OPENSSL_VERSION_NUMBER >= 0x30000000L
using Provider = std::unique_ptr<OSSL_PROVIDER, decltype(&OSSL_PROVIDER_unload)>;
Provider LoadLegacy(const std::filesystem::path& module) {
  Provider legacy(OSSL_PROVIDER_try_load(nullptr, "legacy", 1), OSSL_PROVIDER_unload);
  std::error_code ec;
  if (!legacy && module.is_absolute() && std::filesystem::is_regular_file(module, ec)) {
    ERR_clear_error();
    legacy.reset(OSSL_PROVIDER_try_load(nullptr, PathToUtf8(module).c_str(), 1));
  }
  return legacy;
}
#endif
}  // namespace
Pkcs12Pair parseRsaPkcs12(const std::vector<std::uint8_t>& content, std::string_view password,
                          [[maybe_unused]] const std::filesystem::path& legacyModule) {
  if (content.empty() || content.size() > 1024 * 1024 || password.size() > 1024 ||
      password.find('\0') != std::string_view::npos)
    throw std::invalid_argument("Archivo PKCS#12 o contraseña inválidos.");
  const auto* begin = content.data();
  auto* cursor = begin;
  ERR_clear_error();
  std::unique_ptr<PKCS12, decltype(&PKCS12_free)> container(
      d2i_PKCS12(nullptr, &cursor, static_cast<long>(content.size())), PKCS12_free);
  if (!container || cursor != begin + content.size()) {
    ERR_clear_error();
    throw std::invalid_argument("El archivo no contiene un PKCS#12 válido (.p12/.pfx).");
  }
  std::string secret(password);
  struct Cleanse {
    std::string& value;
    ~Cleanse() { OPENSSL_cleanse(value.data(), value.size()); }
  } cleanup{secret};
  ParseError error;
  bool ok = false;
  auto result = TryParse(container.get(), secret.c_str(), error, ok);
#if OPENSSL_VERSION_NUMBER >= 0x30000000L
  if (!ok && error.unsupported && !error.macFailure) {
    // Retain fallback providers; legacy is scoped to the import retry.
    Provider standard(OSSL_PROVIDER_try_load(nullptr, "default", 1), OSSL_PROVIDER_unload);
    auto legacy = LoadLegacy(legacyModule);
    if (!standard || !legacy) {
      ERR_clear_error();
      throw std::invalid_argument(
          "El PKCS#12 requiere algoritmos antiguos (p. ej. RC2). No se pudo "
          "cargar el proveedor legacy de OpenSSL. Compruebe OPENSSL_MODULES y "
          "el módulo de la misma versión y arquitectura de OpenSSL.");
    }
    result = TryParse(container.get(), secret.c_str(), error, ok);
  }
#endif
  if (!ok) {
    if (error.macFailure)
      throw std::invalid_argument(
          "Contraseña del PKCS#12 incorrecta o integridad MAC del archivo inválida.");
    if (error.unsupported)
      throw std::invalid_argument(
          "El PKCS#12 utiliza un algoritmo criptográfico no disponible en esta "
          "instalación de OpenSSL.");
    throw std::invalid_argument(
        "No se pudo descifrar o interpretar el contenido del PKCS#12. Compruebe el archivo y sus "
        "datos.");
  }
  if (!result.certificate || !result.privateKey ||
      EVP_PKEY_base_id(result.privateKey.get()) != EVP_PKEY_RSA ||
      X509_check_private_key(result.certificate.get(), result.privateKey.get()) != 1) {
    ERR_clear_error();
    throw std::invalid_argument(
        "El PKCS#12 debe contener un certificado y su llave privada RSA correspondiente.");
  }
  return result;
}
}  // namespace simpleutils
