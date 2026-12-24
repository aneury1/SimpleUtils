#pragma once
#include <openssl/evp.h>
#include <openssl/x509.h>

#include <cstdint>
#include <filesystem>
#include <memory>
#include <string_view>
#include <vector>

namespace simpleutils {
struct Pkcs12Pair {
  std::unique_ptr<X509, decltype(&X509_free)> certificate{nullptr, X509_free};
  std::unique_ptr<EVP_PKEY, decltype(&EVP_PKEY_free)> privateKey{nullptr, EVP_PKEY_free};
};
// Only supply a trusted absolute legacy provider path. Used if normal loading fails.
// Import in memory; no PEM or unencrypted key files are created.
Pkcs12Pair parseRsaPkcs12(const std::vector<std::uint8_t>& content, std::string_view password,
                          const std::filesystem::path& legacyModule = {});
}  // namespace simpleutils
