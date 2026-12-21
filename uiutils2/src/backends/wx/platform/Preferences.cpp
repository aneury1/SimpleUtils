#include <compose/platform/Preferences.h>
#include "../WxCommon.h"

namespace simpleutils::gui::compose {

using namespace wxbackend;

struct Preferences::Impl {
  explicit Impl(const std::string& name) : config(toWx(name)) {}
  wxConfig config;
};
Preferences::Preferences(const std::string& applicationName)
    : impl_(new Impl(applicationName)) {}
Preferences::~Preferences() {
  delete impl_;
}
bool Preferences::read(const std::string& key, std::string* value) const {
  wxString text;
  if (!impl_->config.Read(toWx(key), &text))
    return false;
  *value = fromWx(text);
  return true;
}
bool Preferences::read(const std::string& key, long* value) const {
  return impl_->config.Read(toWx(key), value);
}
bool Preferences::read(const std::string& key, bool* value) const {
  return impl_->config.Read(toWx(key), value);
}
bool Preferences::readBool(const std::string& key, bool fallback) const {
  return impl_->config.ReadBool(toWx(key), fallback);
}
bool Preferences::write(const std::string& key, const std::string& value) {
  return impl_->config.Write(toWx(key), toWx(value));
}
bool Preferences::write(const std::string& key, bool value) {
  return impl_->config.Write(toWx(key), value);
}
bool Preferences::write(const std::string& key, long value) {
  return impl_->config.Write(toWx(key), value);
}
void Preferences::setPath(const std::string& path) {
  impl_->config.SetPath(toWx(path));
}
bool Preferences::flush() {
  return impl_->config.Flush();
}

}  // namespace simpleutils::gui::compose
