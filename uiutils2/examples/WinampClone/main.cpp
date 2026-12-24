// Winamp clone built only on the uiutils2 Compose API (no direct toolkit use).
#include <compose/Compose.hpp>
#include <compose/Drawing.hpp>
#include <compose/Platform.hpp>

#include <curl/curl.h>
#include <openssl/evp.h>

#include <algorithm>
#include <array>
#include <cctype>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <functional>
#include <iomanip>
#include <map>
#include <memory>
#include <random>
#include <sstream>
#include <string>
#include <vector>

using namespace simpleutils::gui::compose;

namespace {

struct WaTrack {
  std::string path;
  std::string title;
  int durationSec = 0;
};

// ----------------------------------------------------------------------------
// Cliente Subsonic / OpenSubsonic (libcurl + OpenSSL EVP MD5 + plain auth)
// ----------------------------------------------------------------------------
struct SubsonicConfig {
  std::string serverUrl;
  std::string user;
  std::string password;
  std::string clientName = "WinampComposeClone";
  std::string apiVersion = "1.16.1";
  bool usePlainAuth = true;  // Forzar p=<password> por defecto
};

struct SubsonicTrack {
  std::string id;
  std::string title;
  std::string artist;
  int duration = 0;
};

class SubsonicClient {
 public:
  void SetConfig(const SubsonicConfig& cfg) {
    cfg_ = cfg;
    std::string& url = cfg_.serverUrl;
    url = platform::trim(url);
    cfg_.user = platform::trim(cfg_.user);
    auto chop = [&url](const std::string& end) {
      if (url.size() >= end.size() &&
          url.compare(url.size() - end.size(), end.size(), end) == 0)
        url.erase(url.size() - end.size());
    };
    chop("/");
    chop("/rest");
    chop("/");
    if (!url.empty() && url.find("://") == std::string::npos)
      url = "http://" + url;
  }

  const SubsonicConfig& GetConfig() const { return cfg_; }
  bool IsConfigured() const {
    return !cfg_.serverUrl.empty() && !cfg_.user.empty();
  }

  std::string BuildAuthQuery() const {
    std::ostringstream q;
    q << "u=" << UrlEncode(cfg_.user);
    if (cfg_.usePlainAuth) {
      q << "&p=" << UrlEncode(cfg_.password);
    } else {
      std::string salt = GenerateSalt();
      std::string token = Md5Hex(cfg_.password + salt);
      q << "&t=" << token << "&s=" << salt;
    }
    q << "&v=" << cfg_.apiVersion << "&c=" << UrlEncode(cfg_.clientName);
    return q.str();
  }

  std::string BuildStreamUrl(const std::string& songId) const {
    return cfg_.serverUrl + "/rest/stream.view?id=" + UrlEncode(songId) + "&" +
           BuildAuthQuery();
  }

  bool Ping(std::string& errorOut) const {
    std::string body;
    if (!HttpGet(BuildApiUrl("ping.view", "f=xml"), body, errorOut))
      return false;
    errorOut = ResponseError(body);
    return errorOut.empty();
  }

  std::vector<SubsonicTrack> GetRandomSongs(int count,
                                            std::string& errorOut) const {
    std::string params = "size=" + std::to_string(count) + "&f=xml";
    return ParseSongsXml(BuildApiUrl("getRandomSongs.view", params), errorOut);
  }

  std::vector<SubsonicTrack> SearchSongs(const std::string& query, int count,
                                         std::string& errorOut) const {
    std::string params = "query=" + UrlEncode(query) +
                         "&songCount=" + std::to_string(count) +
                         "&artistCount=0&albumCount=0&f=xml";
    return ParseSongsXml(BuildApiUrl("search3.view", params), errorOut);
  }

 private:
  SubsonicConfig cfg_;

  static std::string GenerateSalt(size_t len = 12) {
    static const char chars[] = "0123456789abcdef";
    std::random_device rd;
    std::mt19937 gen(rd());
    std::uniform_int_distribution<> dis(0, 15);
    std::string s;
    s.reserve(len);
    for (size_t i = 0; i < len; ++i)
      s.push_back(chars[dis(gen)]);
    return s;
  }

  static std::string Md5Hex(const std::string& input) {
    unsigned char digest[EVP_MAX_MD_SIZE];
    unsigned int digestLen = 0;
    EVP_Digest(input.data(), input.size(), digest, &digestLen, EVP_md5(),
               nullptr);
    std::ostringstream oss;
    for (unsigned int i = 0; i < digestLen; ++i) {
      oss << std::hex << std::setw(2) << std::setfill('0')
          << static_cast<int>(digest[i]);
    }
    return oss.str();
  }

  static std::string UrlEncode(const std::string& value) {
    CURL* curl = curl_easy_init();
    if (!curl)
      return value;
    char* out =
        curl_easy_escape(curl, value.c_str(), static_cast<int>(value.size()));
    std::string encoded = out ? out : value;
    if (out)
      curl_free(out);
    curl_easy_cleanup(curl);
    return encoded;
  }

  std::string BuildApiUrl(const std::string& endpoint,
                          const std::string& extraParams) const {
    std::string url =
        cfg_.serverUrl + "/rest/" + endpoint + "?" + BuildAuthQuery();
    if (!extraParams.empty())
      url += "&" + extraParams;
    return url;
  }

  static size_t WriteCb(void* contents, size_t size, size_t nmemb,
                        std::string* out) {
    out->append(static_cast<char*>(contents), size * nmemb);
    return size * nmemb;
  }

  static bool HttpGet(const std::string& url, std::string& outBody,
                      std::string& outError) {
    CURL* curl = curl_easy_init();
    if (!curl) {
      outError = "No se pudo inicializar libcurl.";
      return false;
    }
    curl_easy_setopt(curl, CURLOPT_URL, url.c_str());
    curl_easy_setopt(curl, CURLOPT_WRITEFUNCTION, WriteCb);
    curl_easy_setopt(curl, CURLOPT_WRITEDATA, &outBody);
    curl_easy_setopt(curl, CURLOPT_FOLLOWLOCATION, 1L);
    curl_easy_setopt(curl, CURLOPT_TIMEOUT, 12L);

    CURLcode res = curl_easy_perform(curl);
    if (res != CURLE_OK) {
      outError = curl_easy_strerror(res);
      curl_easy_cleanup(curl);
      return false;
    }
    long status = 0;
    curl_easy_getinfo(curl, CURLINFO_RESPONSE_CODE, &status);
    curl_easy_cleanup(curl);
    if (status >= 400) {
      outError = "HTTP " + std::to_string(status);
      return false;
    }
    return true;
  }

  // Decode the XML entities servers use inside attribute values.
  static std::string XmlDecode(const std::string& in) {
    std::string out;
    for (size_t i = 0; i < in.size(); ++i) {
      const size_t end = in[i] == '&' ? in.find(';', i) : std::string::npos;
      if (end == std::string::npos || end - i > 10) {
        out += in[i];
        continue;
      }
      const std::string e = in.substr(i + 1, end - i - 1);
      unsigned long cp = 0;
      if (e == "amp")
        cp = '&';
      else if (e == "lt")
        cp = '<';
      else if (e == "gt")
        cp = '>';
      else if (e == "quot")
        cp = '"';
      else if (e == "apos")
        cp = '\'';
      else if (e.size() > 1 && e[0] == '#')
        cp = e[1] == 'x' ? std::strtoul(e.c_str() + 2, nullptr, 16)
                         : std::strtoul(e.c_str() + 1, nullptr, 10);
      if (cp == 0 || cp > 0x10FFFF) {
        out += in[i];
        continue;
      }
      auto put = [&out](unsigned long v) {
        out += static_cast<char>(v);
      };
      if (cp < 0x80)
        put(cp);
      else if (cp < 0x800) {
        put(0xC0 | (cp >> 6));
        put(0x80 | (cp & 0x3F));
      } else if (cp < 0x10000) {
        put(0xE0 | (cp >> 12));
        put(0x80 | ((cp >> 6) & 0x3F));
        put(0x80 | (cp & 0x3F));
      } else {
        put(0xF0 | (cp >> 18));
        put(0x80 | ((cp >> 12) & 0x3F));
        put(0x80 | ((cp >> 6) & 0x3F));
        put(0x80 | (cp & 0x3F));
      }
      i = end;
    }
    return out;
  }

  // Attributes of every <tag ...>, whether self-closing or with children.
  static std::vector<std::map<std::string, std::string>> Elements(
      const std::string& xml, const std::string& tag) {
    std::vector<std::map<std::string, std::string>> found;
    const std::string open = "<" + tag;
    auto space = [](char c) {
      return std::isspace(static_cast<unsigned char>(c)) != 0;
    };
    for (size_t p = xml.find(open); p != std::string::npos;
         p = xml.find(open, p + 1)) {
      size_t i = p + open.size();
      if (i >= xml.size() || !(space(xml[i]) || xml[i] == '/' || xml[i] == '>'))
        continue;
      std::map<std::string, std::string> attrs;
      while (i < xml.size()) {
        while (i < xml.size() && space(xml[i]))
          ++i;
        if (i >= xml.size() || xml[i] == '>' || xml[i] == '/')
          break;
        const size_t eq = xml.find('=', i);
        if (eq == std::string::npos || eq + 1 >= xml.size())
          break;
        const char quote = xml[eq + 1];
        const size_t end = xml.find(quote, eq + 2);
        if ((quote != '"' && quote != '\'') || end == std::string::npos)
          break;
        attrs[xml.substr(i, eq - i)] =
            XmlDecode(xml.substr(eq + 2, end - eq - 2));
        i = end + 1;
      }
      found.push_back(std::move(attrs));
    }
    return found;
  }

  // Empty when the response is ok; otherwise a readable reason.
  static std::string ResponseError(const std::string& body) {
    const auto root = Elements(body, "subsonic-response");
    if (root.empty())
      return "La respuesta no es Subsonic (revise la URL): " +
             body.substr(0, 200);
    if (root[0].count("status") && root[0].at("status") == "ok")
      return "";
    auto errors = Elements(body, "error");
    if (errors.empty())
      return body.substr(0, 300);
    return "Error " + errors[0]["code"] + ": " + errors[0]["message"];
  }

  static std::vector<SubsonicTrack> ParseSongsXml(const std::string& url,
                                                  std::string& errorOut) {
    std::vector<SubsonicTrack> result;
    std::string body;
    errorOut.clear();
    if (!HttpGet(url, body, errorOut))
      return result;
    errorOut = ResponseError(body);
    if (!errorOut.empty())
      return result;

    for (auto& attrs : Elements(body, "song")) {
      SubsonicTrack t;
      t.id = attrs["id"];
      t.title = attrs["title"];
      t.artist = attrs["artist"];
      t.duration = std::atoi(attrs["duration"].c_str());
      if (!t.id.empty())
        result.push_back(t);
    }
    if (result.empty())
      errorOut = "El servidor devolvió 0 canciones.";
    return result;
  }
};

// ----------------------------------------------------------------------------
// Skins empotrados
// ----------------------------------------------------------------------------
enum class WaSkinStyle {
  Bevel,
  AquaSilver,
  VistaAero,
  Netscape98,
  TelnetAscii
};

struct Rgb {
  int r = 0, g = 0, b = 0;
  constexpr Rgb(int red, int green, int blue) : r(red), g(green), b(blue) {}
  std::string hex() const {
    char out[8];
    std::snprintf(out, sizeof out, "#%02x%02x%02x", r, g, b);
    return out;
  }
  // 100 = unchanged, <100 darker, >100 lighter.
  Rgb light(int amount) const {
    const double t = (amount - 100) / 100.0;
    auto mix = [t](int v) {
      return static_cast<int>(t < 0 ? v * (1.0 + t) : v + (255 - v) * t);
    };
    return {mix(r), mix(g), mix(b)};
  }
};
inline constexpr Rgb White{255, 255, 255};

struct WaSkin {
  const char* name;
  WaSkinStyle style;
  Rgb panelBg;
  Rgb panelLo;
  Rgb titleGradL;
  Rgb titleGradR;
  Rgb titleText;
  Rgb lcdBg;
  Rgb ledPrimary;
  Rgb ledPeak;
  Rgb ledDim;
  Rgb btnFace;
  Rgb btnHi;
  Rgb btnLo;
  Rgb btnText;
  Rgb seekThumb;
  Rgb volBar;
  Rgb panBar;
  Rgb selectBg;
  Rgb selectFg;
  Rgb listText;
  Rgb accent;
};

enum class WaSkinId {
  ClassicSlate = 0,
  AquaSilver,
  VistaAero,
  Netscape98,
  TelnetAscii,
  Carbon2,
  NeonCyber,
  AmberCrt,
  IceBento,
  Count
};

namespace WaSkins {
inline const std::array<WaSkin, static_cast<size_t>(WaSkinId::Count)>& All() {
  static const std::array<WaSkin, 9> skins = {
      {{"Classic Slate",
        WaSkinStyle::Bevel,
        Rgb(55, 61, 82),
        Rgb(28, 32, 46),
        Rgb(38, 44, 68),
        Rgb(74, 86, 122),
        White,
        Rgb(10, 12, 16),
        Rgb(42, 238, 72),
        Rgb(235, 140, 35),
        Rgb(85, 95, 112),
        Rgb(178, 184, 198),
        Rgb(228, 232, 240),
        Rgb(96, 102, 118),
        Rgb(20, 25, 35),
        Rgb(198, 178, 118),
        Rgb(210, 120, 45),
        Rgb(85, 165, 85),
        Rgb(0, 0, 196),
        White,
        Rgb(65, 195, 85),
        Rgb(72, 148, 235)},
       {"Aqua Silver",
        WaSkinStyle::AquaSilver,
        Rgb(198, 206, 218),
        Rgb(122, 132, 148),
        Rgb(88, 102, 124),
        Rgb(156, 170, 190),
        White,
        Rgb(22, 48, 108),
        Rgb(190, 232, 255),
        Rgb(255, 215, 110),
        Rgb(74, 108, 168),
        Rgb(224, 230, 240),
        White,
        Rgb(108, 118, 136),
        Rgb(24, 34, 52),
        Rgb(140, 185, 245),
        Rgb(72, 136, 224),
        Rgb(118, 166, 228),
        Rgb(54, 118, 204),
        White,
        Rgb(225, 242, 255),
        Rgb(42, 132, 238)},
       {"Winamp Vista",
        WaSkinStyle::VistaAero,
        Rgb(36, 44, 62),
        Rgb(12, 16, 26),
        Rgb(24, 32, 48),
        Rgb(56, 72, 104),
        White,
        Rgb(8, 14, 28),
        Rgb(115, 210, 255),
        Rgb(55, 165, 255),
        Rgb(54, 76, 112),
        Rgb(52, 64, 88),
        Rgb(138, 176, 228),
        Rgb(16, 22, 34),
        Rgb(225, 238, 255),
        Rgb(55, 155, 255),
        Rgb(45, 140, 245),
        Rgb(85, 175, 255),
        Rgb(22, 72, 148),
        White,
        Rgb(92, 225, 128),
        Rgb(32, 148, 255)},
       {"Netscape 98",
        WaSkinStyle::Netscape98,
        Rgb(212, 214, 222),
        Rgb(128, 130, 142),
        Rgb(188, 192, 206),
        Rgb(224, 226, 234),
        Rgb(20, 24, 48),
        Rgb(238, 242, 252),
        Rgb(64, 72, 172),
        Rgb(34, 128, 210),
        Rgb(136, 148, 198),
        Rgb(206, 208, 220),
        White,
        Rgb(112, 116, 134),
        Rgb(24, 26, 56),
        Rgb(156, 160, 214),
        Rgb(136, 140, 204),
        Rgb(112, 156, 198),
        Rgb(162, 184, 218),
        Rgb(18, 28, 72),
        Rgb(42, 92, 156),
        Rgb(98, 74, 178)},
       {"Telnet ASCII",     WaSkinStyle::TelnetAscii,
        Rgb(4, 6, 10),      Rgb(0, 0, 0),
        Rgb(8, 12, 18),     Rgb(8, 12, 18),
        Rgb(235, 242, 250), Rgb(4, 6, 10),
        Rgb(72, 228, 242),  Rgb(248, 226, 72),
        Rgb(36, 98, 118),   Rgb(12, 18, 26),
        Rgb(90, 225, 240),  Rgb(32, 72, 92),
        Rgb(130, 235, 245), Rgb(248, 226, 72),
        Rgb(72, 228, 242),  Rgb(110, 240, 145),
        Rgb(26, 54, 118),   Rgb(120, 240, 255),
        Rgb(96, 228, 132),  Rgb(248, 92, 188)},
       {"Winamp 2 Carbon",  WaSkinStyle::Bevel, Rgb(32, 34, 38),
        Rgb(16, 17, 20),    Rgb(22, 24, 28),    Rgb(54, 58, 66),
        Rgb(210, 255, 220), Rgb(8, 10, 9),      Rgb(56, 245, 92),
        Rgb(255, 210, 50),  Rgb(65, 72, 68),    Rgb(72, 76, 84),
        Rgb(118, 124, 134), Rgb(24, 26, 30),    Rgb(230, 236, 242),
        Rgb(90, 210, 120),  Rgb(56, 200, 92),   Rgb(120, 180, 240),
        Rgb(24, 92, 54),    Rgb(180, 255, 200), Rgb(95, 230, 125),
        Rgb(56, 245, 92)},
       {"Neon Cyber",
        WaSkinStyle::Bevel,
        Rgb(24, 18, 42),
        Rgb(12, 9, 24),
        Rgb(68, 18, 112),
        Rgb(0, 145, 195),
        White,
        Rgb(9, 7, 18),
        Rgb(0, 245, 255),
        Rgb(255, 55, 175),
        Rgb(80, 65, 115),
        Rgb(54, 42, 88),
        Rgb(138, 92, 215),
        Rgb(18, 14, 34),
        Rgb(225, 248, 255),
        Rgb(255, 70, 185),
        Rgb(255, 55, 175),
        Rgb(0, 210, 235),
        Rgb(120, 24, 138),
        White,
        Rgb(90, 235, 255),
        Rgb(255, 55, 175)},
       {"Amber CRT",        WaSkinStyle::Bevel, Rgb(48, 36, 24),
        Rgb(24, 17, 11),    Rgb(78, 46, 18),    Rgb(135, 78, 26),
        Rgb(255, 224, 165), Rgb(14, 10, 5),     Rgb(255, 176, 32),
        Rgb(255, 92, 20),   Rgb(95, 68, 24),    Rgb(145, 118, 86),
        Rgb(205, 176, 136), Rgb(64, 48, 32),    Rgb(28, 18, 10),
        Rgb(235, 165, 65),  Rgb(225, 125, 30),  Rgb(185, 155, 55),
        Rgb(145, 72, 12),   Rgb(255, 235, 185), Rgb(230, 158, 45),
        Rgb(255, 176, 32)},
       {"Ice Bento",
        WaSkinStyle::Bevel,
        Rgb(216, 224, 236),
        Rgb(176, 188, 205),
        Rgb(42, 92, 168),
        Rgb(86, 142, 216),
        White,
        Rgb(22, 29, 42),
        Rgb(110, 215, 255),
        Rgb(255, 150, 75),
        Rgb(92, 108, 134),
        Rgb(236, 241, 248),
        White,
        Rgb(142, 156, 178),
        Rgb(26, 36, 54),
        Rgb(58, 126, 224),
        Rgb(58, 126, 224),
        Rgb(52, 178, 148),
        Rgb(36, 98, 192),
        White,
        Rgb(145, 210, 245),
        Rgb(58, 126, 224)}}};
  return skins;
}

inline const WaSkin& Get(WaSkinId id) {
  return All()[static_cast<size_t>(id) % All().size()];
}

inline void Fill(DrawScope& g, const Rgb& c) {
  g.fill(c.hex());
  g.stroke("");
}
inline void Box(DrawScope& g, double x, double y, double w, double h) {
  g.rounded(x, y, w, h, 0);
}
inline void Line(DrawScope& g, const Rgb& c, double width, double x1, double y1,
                 double x2, double y2) {
  g.stroke(c.hex(), width);
  g.line(x1, y1, x2, y2);
}
inline void Font(DrawScope& g, int points, const Rgb& c, bool bold = true,
                 bool mono = true) {
  g.setPointFont(points, bold, mono, c.hex());
}

inline void DrawPanelFrame(DrawScope& g, const WaSkin& s, double w, double h) {
  if (s.style == WaSkinStyle::TelnetAscii) {
    Fill(g, s.panelBg);
    Box(g, 0, 0, w, h);
    g.dashedStroke(s.ledPrimary.hex(), 1.5, false);
    g.fill("");
    Box(g, 3, 3, w - 6, h - 6);
    return;
  }
  if (s.style == WaSkinStyle::AquaSilver) {
    g.linearGradient(0, 0, 0, h, s.btnHi.hex(), s.panelLo.hex());
    g.stroke(s.btnLo.hex(), 1.5);
    g.rounded(1, 1, w - 2, h - 2, 10);
    return;
  }
  Fill(g, s.panelBg);
  Box(g, 0, 0, w, h);
  Line(g, s.btnHi, 1.5, 0, h, 0, 0);
  Line(g, s.btnHi, 1.5, 0, 0, w, 0);
  Line(g, s.btnLo, 1.5, w, 0, w, h);
  Line(g, s.btnLo, 1.5, w, h, 0, h);
}

inline void DrawBevelRect(DrawScope& g, const WaSkin& s, double x, double y,
                          double w, double h, const Rgb& face,
                          bool sunken = false) {
  if (s.style == WaSkinStyle::TelnetAscii) {
    g.fill(s.lcdBg.hex());
    g.dashedStroke(s.ledDim.hex(), 1, true);
    Box(g, x, y, w, h);
    return;
  }
  if (s.style == WaSkinStyle::AquaSilver || s.style == WaSkinStyle::VistaAero) {
    g.linearGradient(x, y, x, y + h, face.light(sunken ? 78 : 118).hex(),
                     face.light(sunken ? 112 : 78).hex());
    g.stroke(s.btnLo.hex(), 1);
    g.rounded(x, y, w, h, 3.5);
    return;
  }
  Fill(g, face);
  Box(g, x, y, w, h);
  const Rgb tl = sunken ? s.btnLo : s.btnHi;
  const Rgb br = sunken ? s.btnHi : s.btnLo;
  Line(g, tl, 1.5, x, y + h, x, y);
  Line(g, tl, 1.5, x, y, x + w, y);
  Line(g, br, 1.5, x + w, y, x + w, y + h);
  Line(g, br, 1.5, x + w, y + h, x, y + h);
}

inline void DrawAeroOrb(DrawScope& g, const WaSkin& s, double cx, double cy,
                        double r) {
  g.radialGradient(cx - r * 0.25, cy - r * 0.35, cx, cy, r,
                   Rgb(185, 235, 255).hex(), s.accent.light(65).hex());
  g.stroke(White.hex(), 1.2);
  g.ellipse(cx - r, cy - r, r * 2, r * 2);
}

inline void DrawTitle(DrawScope& g, const WaSkin& s, const std::string& title,
                      double w, double barHeight, double textY) {
  if (s.style != WaSkinStyle::TelnetAscii) {
    g.linearGradient(8, 5, w - 8, 5, s.titleGradL.hex(), s.titleGradR.hex());
    g.stroke("");
    Box(g, 8, 5, w - 16, barHeight);
  }
  Font(g, 8, s.titleText);
  double tw = 0, th = 0;
  g.measure(title, &tw, &th);
  g.text(title, (w - tw) * 0.5, textY);
}

inline std::string FormatTime(int sec) {
  if (sec < 0)
    sec = 0;
  char out[16];
  std::snprintf(out, sizeof out, "%d:%02d", sec / 60, sec % 60);
  return out;
}
}  // namespace WaSkins

// First `count` UTF-8 code points.
std::string Left(const std::string& text, size_t count) {
  size_t i = 0;
  for (size_t n = 0; i < text.size() && n < count; ++n) {
    ++i;
    while (i < text.size() &&
           (static_cast<unsigned char>(text[i]) & 0xC0) == 0x80)
      ++i;
  }
  return text.substr(0, i);
}

constexpr int kWidth = 410;
constexpr int kMainH = 178;
constexpr int kEqH = 166;
constexpr int kListH = 178;

// ----------------------------------------------------------------------------
// Estado y lógica de la aplicación
// ----------------------------------------------------------------------------
class Winamp : public std::enable_shared_from_this<Winamp> {
 public:
  // Bumped whenever something visible changes; reading it subscribes the UI.
  State<int> revision{0};

  WaSkinId skin = WaSkinId::AquaSilver;

  std::vector<WaTrack> tracks = {
      {"", "DJ Mike Llama - Llama Whipping Intro", 5},
      {"", "Marilyn Manson - Rock Is Dead", 191},
      {"", "Propellerheads - Spybreak! (Short One)", 240},
      {"", "Ministry - Bad Blood", 300}};
  int currentIdx = 2, selectedIdx = 0;

  // Main window
  int titleIdx = 2;
  std::string trackTitle =
      platform::upper("Propellerheads - Spybreak! (Short One)");
  bool playing = false, paused = false, shuffle = false, repeat = false;
  bool eqVisible = true, plVisible = true;
  int elapsed = 3;
  double posRatio = 0.14, volume = 0.65, pan = 0.0;
  std::array<double, 24> spectrum{};
  enum class Drag { None, Pos, Vol, Pan } drag = Drag::None;

  // Equalizer
  bool eqOn = true, autoEq = false;
  double preamp = 0.0;
  std::array<double, 10> bands{};
  int dragBand = -2;

  std::shared_ptr<Viewport> mainView = std::make_shared<Viewport>();
  std::shared_ptr<Viewport> eqView = std::make_shared<Viewport>();
  std::shared_ptr<Viewport> listView = std::make_shared<Viewport>();

  void start() {
    std::weak_ptr<Winamp> weak = shared_from_this();
    timer_.start(120, [weak] {
      if (auto self = weak.lock())
        self->tick();
    });
  }

  void refresh() { revision.set(revision.value() + 1); }

  // Run after the current input event, so popups and dialogs are safe.
  void later(void (Winamp::*action)()) {
    std::weak_ptr<Winamp> weak = shared_from_this();
    post([weak, action] {
      if (auto self = weak.lock())
        ((*self).*action)();
    });
  }

  void addFiles(const std::vector<std::string>& files) {
    for (const auto& f : files) {
      const auto name = std::filesystem::u8path(f).stem().u8string();
      tracks.push_back({f, std::string(name.begin(), name.end()), 180});
    }
    clampSelection();
    refresh();
  }

  void openFiles() {
    const auto files = showOpenFilesDialog(
        "Abrir archivos de audio",
        "Audio (*.mp3;*.wav;*.ogg;*.flac)|*.mp3;*.wav;*.ogg;*.flac|Todos "
        "(*.*)|*.*");
    if (files.empty())
      return;
    addFiles(files);
    playIndex(static_cast<int>(tracks.size() - files.size()));
  }

  void playIndex(int idx) {
    if (tracks.empty())
      return;
    currentIdx = std::clamp(idx, 0, static_cast<int>(tracks.size()) - 1);
    playing = true;
    paused = false;
    elapsed = 0;
    titleIdx = currentIdx;
    const auto& track = tracks[currentIdx];
    trackTitle = track.title.empty() ? "DJ MIKE LLAMA - LLAMA WHIPPING INTRO"
                                     : platform::upper(track.title);
    if (!track.path.empty()) {
      media_.setVolume(volume);
      media_.play(track.path);
    } else {
      media_.stop();
    }
    refresh();
  }

  void play() { playIndex(currentIdx < 0 ? 0 : currentIdx); }

  void togglePause() {
    if (!playing)
      return;
    paused = !paused;
    paused ? media_.pause() : media_.resume();
    refresh();
  }

  void stop() {
    playing = false;
    paused = false;
    elapsed = 0;
    posRatio = 0.0;
    spectrum.fill(0.0);
    media_.stop();
    refresh();
  }

  void previous() {
    const int n = static_cast<int>(tracks.size());
    if (n)
      playIndex((currentIdx - 1 + n) % n);
  }

  void next() {
    const int n = static_cast<int>(tracks.size());
    if (n)
      playIndex(shuffle ? std::rand() % n : (currentIdx + 1) % n);
  }

  void seek(double ratio) {
    posRatio = std::clamp(ratio, 0.0, 1.0);
    elapsed = static_cast<int>(posRatio * currentDuration());
    const auto length = media_.length();
    if (length > 0)
      media_.seek(static_cast<long long>(length * posRatio));
    refresh();
  }

  void setVolume(double value) {
    volume = std::clamp(value, 0.0, 1.0);
    media_.setVolume(volume);
    refresh();
  }

  void removeSelected() {
    if (selectedIdx < 0 || selectedIdx >= static_cast<int>(tracks.size()))
      return;
    tracks.erase(tracks.begin() + selectedIdx);
    currentIdx = std::min(currentIdx, static_cast<int>(tracks.size()) - 1);
    clampSelection();
    refresh();
  }

  void clearPlaylist() {
    tracks.clear();
    currentIdx = -1;
    clampSelection();
    stop();
  }

  void resizeWindow() {
    setContentSize(kWidth,
                   kMainH + (eqVisible ? kEqH : 0) + (plVisible ? kListH : 0));
  }

  // ---- menus -----------------------------------------------------------
  void skinMenu() {
    std::vector<MenuItem> items;
    const auto& all = WaSkins::All();
    for (size_t i = 0; i < all.size(); ++i) {
      MenuItem item = entry(all[i].name, [i](Winamp& w) {
        w.skin = static_cast<WaSkinId>(i);
        w.refresh();
      });
      item.checked = static_cast<size_t>(skin) == i;
      items.push_back(item);
    }
    items.push_back(separator());
    addSubsonicItems(items);
    showPopup(items);
  }

  void miscMenu() {
    std::vector<MenuItem> items = {
        entry("Clear playlist", [](Winamp& w) { w.clearPlaylist(); }),
        separator()};
    addSubsonicItems(items);
    showPopup(items);
  }

  void presetsMenu() {
    auto preset = [this](const char* name, std::array<double, 10> values) {
      return entry(name, [values](Winamp& w) {
        w.bands = values;
        w.refresh();
      });
    };
    showPopup(
        {preset("Flat", {}),
         preset("Rock", {0.6, 0.4, -0.3, -0.5, -0.2, 0.3, 0.5, 0.7, 0.7, 0.6}),
         preset("Bass Boost",
                {0.85, 0.7, 0.45, 0.15, 0.0, 0.0, 0.0, 0.0, 0.0, 0.0}),
         preset("Classical",
                {0.0, 0.0, 0.0, 0.0, 0.0, 0.0, -0.4, -0.4, -0.3, -0.5})});
  }

  // ---- Subsonic ---------------------------------------------------------
  void connectDialog() {
    const SubsonicConfig prev = subsonic_.GetConfig();
    SubsonicConfig cfg = prev;
    if (cfg.serverUrl.empty())
      cfg.serverUrl = "http://localhost:4533";

    DialogOptions options;
    options.title = "Conectar a Subsonic";
    options.width = 420;
    options.height = 400;
    options.minWidth = 360;
    options.minHeight = 360;

    const bool accepted = showDialog(options, [&cfg](Composer& c) {
      auto url = c.remember<std::string>("url", cfg.serverUrl);
      auto user = c.remember<std::string>("user", cfg.user);
      auto pass = c.remember<std::string>("pass", cfg.password);
      auto plain = c.remember<bool>("plain", cfg.usePlainAuth);
      auto accept = [&cfg, url, user, pass, plain] {
        cfg.serverUrl = url.value();
        cfg.user = user.value();
        cfg.password = pass.value();
        cfg.usePlainAuth = plain.value();
        closeDialog(true);
      };
      auto field = [&](const char* label, State<std::string> value,
                       const char* key, bool secret) {
        c.Text(label);
        c.TextField(
            value.get(), [value](const std::string& v) { value.set(v); }, "",
            Modifier().key(key).fillMaxWidth().onSubmit(accept), secret);
      };
      c.Column(Modifier().padding(12).gap(6).fill(), [&] {
        field("URL del servidor:", url, "url-field", false);
        field("Usuario:", user, "user-field", false);
        field("Contraseña:", pass, "pass-field", true);
        c.Checkbox("Forzar autenticación plana (p=password)", plain.get(),
                   [plain](bool v) { plain.set(v); });
        c.Spacer(Modifier().weight(1));
        c.Row(Modifier().fillMaxWidth().gap(8), [&] {
          c.Spacer(Modifier().weight(1));
          c.OutlineButton(
              "Cancelar", [] { closeDialog(false); }, Modifier().minWidth(100),
              Variant::Secondary);
          c.Button("Aceptar", accept, Modifier().minWidth(100));
        });
      });
    });
    if (!accepted)
      return;
    subsonic_.SetConfig(cfg);

    std::string err;
    bool ok = false;
    std::vector<SubsonicTrack> songs;
    {
      WaitCursor wait;
      ok = subsonic_.Ping(err);
      if (ok)
        songs = subsonic_.GetRandomSongs(25, err);
    }
    if (!ok) {
      showMessage("Subsonic", "Error conectando a Subsonic:\n" + err,
                  MessageKind::Error);
    } else if (songs.empty()) {
      showMessage("Subsonic",
                  "Conectado, pero no se recibieron canciones:\n" + err,
                  MessageKind::Warning);
    } else {
      loadSongs(songs);
    }
  }

  void fetchRandom() {
    if (!subsonic_.IsConfigured()) {
      connectDialog();
      return;
    }
    std::string err;
    std::vector<SubsonicTrack> songs;
    {
      WaitCursor wait;
      songs = subsonic_.GetRandomSongs(25, err);
    }
    if (songs.empty()) {
      showMessage("Subsonic", "No se pudieron cargar canciones:\n" + err,
                  MessageKind::Warning);
      return;
    }
    loadSongs(songs);
  }

  void searchDialog() {
    if (!subsonic_.IsConfigured()) {
      connectDialog();
      return;
    }
    const auto query =
        showPrompt("Buscar Subsonic", "Buscar canción o artista en Subsonic:");
    if (!query || query->empty())
      return;
    std::string err;
    std::vector<SubsonicTrack> songs;
    {
      WaitCursor wait;
      songs = subsonic_.SearchSongs(*query, 30, err);
    }
    if (songs.empty()) {
      showMessage("Subsonic", "Sin resultados o error:\n" + err);
      return;
    }
    loadSongs(songs);
  }

 private:
  SubsonicClient subsonic_;
  MediaPlayer media_;
  Timer timer_;
  double phase_ = 0.0;

  int currentDuration() const {
    return currentIdx >= 0 && currentIdx < static_cast<int>(tracks.size())
               ? std::max(1, tracks[currentIdx].durationSec)
               : 240;
  }

  void clampSelection() {
    if (selectedIdx < 0 && !tracks.empty())
      selectedIdx = 0;
    selectedIdx = std::min(selectedIdx, static_cast<int>(tracks.size()) - 1);
  }

  void loadSongs(const std::vector<SubsonicTrack>& songs) {
    tracks.clear();
    for (const auto& s : songs) {
      const std::string label =
          s.artist.empty() ? s.title : s.artist + " - " + s.title;
      tracks.push_back({subsonic_.BuildStreamUrl(s.id), label, s.duration});
    }
    selectedIdx = 0;
    playIndex(0);
  }

  void tick() {
    if (!playing || paused) {
      // Flatten the analyser once, then stay idle.
      if (spectrum[0] != 0.0) {
        spectrum.fill(0.0);
        refresh();
      }
      return;
    }
    phase_ += 0.35;
    elapsed += (static_cast<int>(phase_ * 10) % 8 == 0) ? 1 : 0;
    const int dur = currentDuration();
    posRatio = static_cast<double>(elapsed % dur) / dur;
    for (int i = 0; i < 24; ++i)
      spectrum[i] = 0.25 + 0.7 * std::abs(std::sin(phase_ + i * 0.45));
    refresh();
  }

  MenuItem entry(const std::string& label,
                 std::function<void(Winamp&)> action) {
    std::weak_ptr<Winamp> weak = shared_from_this();
    MenuItem item;
    item.label = label;
    // Posted so the popup is closed before the action opens a dialog.
    item.onSelect = [weak, action] {
      post([weak, action] {
        if (auto self = weak.lock())
          action(*self);
      });
    };
    return item;
  }

  static MenuItem separator() {
    MenuItem item;
    item.separator = true;
    return item;
  }

  void addSubsonicItems(std::vector<MenuItem>& items) {
    items.push_back(
        entry("Subsonic: Conectar...", [](Winamp& w) { w.connectDialog(); }));
    items.push_back(entry("Subsonic: Cargar aleatorias",
                          [](Winamp& w) { w.fetchRandom(); }));
    items.push_back(
        entry("Subsonic: Buscar...", [](Winamp& w) { w.searchDialog(); }));
  }
};

using App = std::shared_ptr<Winamp>;

// ----------------------------------------------------------------------------
// 1. Componente principal
// ----------------------------------------------------------------------------
const Rect kPos{24, 108, 362, 14}, kVol{172, 82, 92, 14}, kPan{274, 82, 54, 14};

Rect Grow(Rect r, int by) {
  return {r.x - by, r.y - by, r.width + 2 * by, r.height + 2 * by};
}
double RatioIn(const Rect& r, int x) {
  return std::clamp((x - r.x) / std::max(1.0, static_cast<double>(r.width)),
                    0.0, 1.0);
}

void DrawToggle(DrawScope& g, const WaSkin& s, int x, int y, int w, int h,
                const std::string& label, bool active) {
  WaSkins::DrawBevelRect(g, s, x, y, w, h, s.btnFace, active);
  WaSkins::Fill(g, active ? s.ledPrimary : s.ledDim);
  WaSkins::Box(g, x + 4, y + 4, 5, h - 8);
  WaSkins::Font(g, 7, s.btnText);
  g.text(label, x + 12, y + (h - 11) * 0.5);
}

void PaintMain(DrawScope& g, const Winamp& a) {
  using namespace WaSkins;
  const WaSkin& s = Get(a.skin);
  const int w = kWidth;
  DrawPanelFrame(g, s, w, kMainH);

  const std::string title =
      s.style == WaSkinStyle::TelnetAscii
          ? std::string("---telnet://130.89.230.12--- [") + s.name + "]"
          : std::string("WINAMP [") + s.name + "]";
  DrawTitle(g, s, title, w, 17, 7);

  DrawBevelRect(g, s, 12, 7, 56, 12, s.btnFace);
  Font(g, 7, s.btnText);
  g.text("SKINS", 22, 8);
  DrawBevelRect(g, s, w - 34, 7, 11, 12, s.btnFace);
  DrawBevelRect(g, s, w - 21, 7, 12, 12, s.btnFace);

  DrawBevelRect(g, s, 15, 29, 146, 70, s.lcdBg, true);
  for (int i = 0; i < 20; ++i) {
    const double bh = std::clamp(a.spectrum[i], 0.05, 1.0) * 52.0;
    Fill(g, bh > 36 ? s.ledPeak : s.ledPrimary);
    Box(g, 28.0 + i * 3.4, 92.0 - bh, 2.2, bh);
  }
  Font(g, 22, s.ledPrimary);
  g.text(FormatTime(a.elapsed), 96, 44);

  DrawBevelRect(g, s, 166, 29, 229, 44, s.lcdBg, true);
  Font(g, 8, s.ledPrimary);
  const std::string number = std::to_string(std::max(1, a.titleIdx + 1));
  g.text(Left(number + ")  " + number + ". " + a.trackTitle, 28), 174, 34);
  Font(g, 9, s.ledPrimary);
  g.text("128 kbps", 174, 54);
  g.text("44 kHz", 236, 54);
  Font(g, 8, s.ledDim, true, false);
  g.text("mono", 316, 55);
  Font(g, 8, s.ledPrimary, true, false);
  g.text("stereo", 348, 55);

  DrawToggle(g, s, 333, 82, 27, 15, "EQ", a.eqVisible);
  DrawToggle(g, s, 364, 82, 27, 15, "PL", a.plVisible);

  auto knob = [&](const Rect& r, double ratio, int half, double orb,
                  const Rgb& bar) {
    DrawBevelRect(g, s, r.x, r.y + 4, r.width, 6, bar, true);
    const double x = r.x + r.width * ratio;
    if (s.style == WaSkinStyle::VistaAero)
      DrawAeroOrb(g, s, x, r.y + 7, orb);
    else
      DrawBevelRect(g, s, x - half, r.y, half * 2, 14, s.btnFace);
  };
  knob(kVol, a.volume, 7, 7.0, s.volBar);
  knob(kPan, 0.5 + a.pan * 0.5, 6, 6.5, s.panBar);

  DrawBevelRect(g, s, kPos.x, kPos.y, kPos.width, kPos.height, s.lcdBg, true);
  DrawBevelRect(g, s, kPos.x + (kPos.width - 34) * a.posRatio, kPos.y + 1, 34,
                kPos.height - 2, s.seekThumb);

  const int by = 132, bh = 28;
  const int bx[6] = {16, 48, 80, 112, 144, 184};
  const char* glyphs[6] = {"|<", ">", "||", "[]", ">|", "^"};
  for (int i = 0; i < 6; ++i) {
    if (s.style == WaSkinStyle::VistaAero && i == 1) {
      DrawAeroOrb(g, s, bx[i] + 14, by + 14, 14);
      Font(g, 9, White);
      g.text(">", bx[i] + 10, by + 7);
      continue;
    }
    const bool pressed =
        (i == 1 && a.playing && !a.paused) || (i == 2 && a.paused);
    DrawBevelRect(g, s, bx[i], by, 28, bh, s.btnFace, pressed);
    Font(g, 9, s.btnText);
    g.text(glyphs[i], bx[i] + 7, by + 8);
  }
  DrawToggle(g, s, 232, by + 3, 74, 22, "SHUFFLE", a.shuffle);
  DrawToggle(g, s, 310, by + 3, 44, 22, "REP", a.repeat);

  VectorPath bolt;
  bolt.moveTo(378, 134);
  bolt.lineTo(392, 134);
  bolt.lineTo(384, 146);
  bolt.lineTo(396, 146);
  bolt.lineTo(374, 162);
  bolt.lineTo(381, 149);
  bolt.closePath();
  Fill(g, s.accent);
  g.fillPath(bolt);
  g.stroke(s.panelLo.hex(), 1.5);
  g.strokePath(bolt);
}

void DragMain(Winamp& a, Point p) {
  if (a.drag == Winamp::Drag::Pos)
    a.seek(RatioIn(kPos, p.x));
  else if (a.drag == Winamp::Drag::Vol)
    a.setVolume(RatioIn(kVol, p.x));
  else if (a.drag == Winamp::Drag::Pan) {
    a.pan = RatioIn(kPan, p.x) * 2.0 - 1.0;
    a.refresh();
  }
}

void PressMain(Winamp& a, Point p) {
  auto hit = [&](int x, int y, int w, int h) {
    return Rect{x, y, w, h}.contains(p);
  };
  if (hit(12, 7, 56, 12)) {
    a.later(&Winamp::skinMenu);
    return;
  }
  if (hit(kWidth - 21, 7, 12, 12)) {
    post([] { closeWindow(); });
    return;
  }
  if (Grow(kPos, 4).contains(p)) {
    a.drag = Winamp::Drag::Pos;
    DragMain(a, p);
    return;
  }
  if (Grow(kVol, 4).contains(p)) {
    a.drag = Winamp::Drag::Vol;
    DragMain(a, p);
    return;
  }
  if (Grow(kPan, 4).contains(p)) {
    a.drag = Winamp::Drag::Pan;
    return;
  }
  if (hit(333, 82, 27, 15)) {
    a.eqVisible = !a.eqVisible;
    a.refresh();
    a.later(&Winamp::resizeWindow);
    return;
  }
  if (hit(364, 82, 27, 15)) {
    a.plVisible = !a.plVisible;
    a.refresh();
    a.later(&Winamp::resizeWindow);
    return;
  }

  if (hit(16, 132, 28, 28))
    a.previous();
  else if (hit(48, 132, 28, 28))
    a.play();
  else if (hit(80, 132, 28, 28))
    a.togglePause();
  else if (hit(112, 132, 28, 28))
    a.stop();
  else if (hit(144, 132, 28, 28))
    a.next();
  else if (hit(184, 132, 28, 28))
    a.later(&Winamp::openFiles);
  else if (hit(232, 135, 74, 22)) {
    a.shuffle = !a.shuffle;
    a.refresh();
  } else if (hit(310, 135, 44, 22)) {
    a.repeat = !a.repeat;
    a.refresh();
  }
}

void MainWindowComponent(Composer& c, const App& app) {
  DrawingSpec spec;
  spec.viewport = app->mainView;
  spec.draw = [app](DrawScope& g) {
    PaintMain(g, *app);
  };
  spec.onPress = [app](Point p) {
    PressMain(*app, p);
  };
  spec.onDrag = [app](Point p) {
    DragMain(*app, p);
  };
  spec.onRelease = [app](Point) {
    app->drag = Winamp::Drag::None;
  };
  spec.onContext = [app] {
    app->later(&Winamp::skinMenu);
  };
  c.Canvas(spec, Modifier().key("main").size(kWidth, kMainH));
}

// ----------------------------------------------------------------------------
// 2. Componente ecualizador
// ----------------------------------------------------------------------------
constexpr int kTopY = 58, kBotY = 136;
int BandX(int idx) {
  return idx < 0 ? 38 : 116 + idx * 27;
}

void PaintEq(DrawScope& g, const Winamp& a) {
  using namespace WaSkins;
  static const char* labels[10] = {"60", "170", "310", "600", "1K",
                                   "3K", "6K",  "12K", "14K", "16K"};
  const WaSkin& s = Get(a.skin);
  DrawPanelFrame(g, s, kWidth, kEqH);
  DrawTitle(g, s,
            s.style == WaSkinStyle::TelnetAscii ? "--- Equalizer ---"
                                                : "WINAMP EQUALIZER",
            kWidth, 15, 6);

  auto button = [&](int x, int w, const std::string& label, bool active,
                    bool led) {
    DrawBevelRect(g, s, x, 26, w, 18, s.btnFace, active);
    if (led) {
      Fill(g, active ? s.ledPrimary : s.ledDim);
      Box(g, x + 3, 30, 5, 10);
    }
    Font(g, 7, s.btnText);
    g.text(label, x + (led ? 11 : 8), 30);
  };
  button(16, 40, "ON", a.eqOn, true);
  button(62, 52, "AUTO", a.autoEq, true);
  button(326, 68, "PRESETS", false, false);

  DrawBevelRect(g, s, 124, 26, 192, 21, s.lcdBg, true);
  g.dashedStroke(s.ledDim.hex(), 1, true);
  g.line(128, 36, 312, 36);
  VectorPath curve;
  curve.moveTo(128.0, 36.0 - a.bands[0] * 9.0);
  for (int i = 1; i < 10; ++i)
    curve.lineTo(128.0 + i * 20.0, 36.0 - a.bands[i] * 9.0);
  g.stroke(s.ledPrimary.hex(), 1.8);
  g.strokePath(curve);

  Font(g, 7, s.titleText, false);
  g.text("+12 db", 64, 52);
  g.text("+0 db", 68, 92);
  g.text("-12 db", 64, 130);
  g.text("PREAMP", 20, 149);

  auto slider = [&](int idx, double val) {
    const int x = BandX(idx);
    const double thumbY = (kTopY + kBotY) * 0.5 - val * ((kBotY - kTopY) * 0.5);
    const Rgb bar =
        idx < 0 ? s.panBar
                : (val > 0.35 ? s.ledPeak
                              : (val < -0.35 ? s.ledPrimary : s.volBar));
    DrawBevelRect(g, s, x - 3, kTopY, 6, kBotY - kTopY, bar, true);
    if (s.style == WaSkinStyle::VistaAero || s.style == WaSkinStyle::Netscape98)
      DrawAeroOrb(g, s, x, thumbY, 6.2);
    else
      DrawBevelRect(g, s, x - 7, thumbY - 5, 14, 10, s.btnFace);
  };
  slider(-1, a.preamp);
  for (int i = 0; i < 10; ++i) {
    slider(i, a.bands[i]);
    Font(g, 7, s.titleText, false);
    g.text(labels[i], BandX(i) - 7, 149);
  }
}

void DragEq(Winamp& a, Point p) {
  if (a.dragBand == -2)
    return;
  const double v = std::clamp(
      ((kTopY + kBotY) * 0.5 - p.y) / ((kBotY - kTopY) * 0.5), -1.0, 1.0);
  if (a.dragBand == -1)
    a.preamp = v;
  else
    a.bands[a.dragBand] = v;
  a.refresh();
}

void PressEq(Winamp& a, Point p) {
  if (Rect{16, 26, 40, 18}.contains(p)) {
    a.eqOn = !a.eqOn;
    a.refresh();
    return;
  }
  if (Rect{62, 26, 52, 18}.contains(p)) {
    a.autoEq = !a.autoEq;
    a.refresh();
    return;
  }
  if (Rect{326, 26, 68, 18}.contains(p)) {
    a.later(&Winamp::presetsMenu);
    return;
  }
  if (p.y < kTopY - 8 || p.y > kBotY + 8)
    return;
  for (int i = -1; i < 10; ++i) {
    if (std::abs(p.x - BandX(i)) <= 12) {
      a.dragBand = i;
      DragEq(a, p);
      return;
    }
  }
}

void EqualizerComponent(Composer& c, const App& app) {
  DrawingSpec spec;
  spec.viewport = app->eqView;
  spec.draw = [app](DrawScope& g) {
    PaintEq(g, *app);
  };
  spec.onPress = [app](Point p) {
    PressEq(*app, p);
  };
  spec.onDrag = [app](Point p) {
    DragEq(*app, p);
  };
  spec.onRelease = [app](Point) {
    app->dragBand = -2;
  };
  c.Canvas(spec, Modifier().key("eq").size(kWidth, kEqH));
}

// ----------------------------------------------------------------------------
// 3. Componente playlist
// ----------------------------------------------------------------------------
constexpr int kListTop = 26, kRowH = 19, kButtonsY = kListH - 38;

void PaintList(DrawScope& g, const Winamp& a) {
  using namespace WaSkins;
  const WaSkin& s = Get(a.skin);
  DrawPanelFrame(g, s, kWidth, kListH);
  DrawTitle(g, s,
            s.style == WaSkinStyle::TelnetAscii ? "------- Play List -------"
                                                : "WINAMP PLAYLIST",
            kWidth, 15, 6);

  const int listW = kWidth - 38, listH = kListH - 68;
  DrawBevelRect(g, s, 12, kListTop, listW, listH, s.lcdBg, true);
  DrawBevelRect(g, s, 14 + listW, kListTop, 14, listH, s.panelLo, true);
  DrawBevelRect(g, s, 15 + listW, kListTop + 4, 12, 34, s.btnFace);

  const int count = static_cast<int>(a.tracks.size());
  int totalSec = 0;
  for (const auto& t : a.tracks)
    totalSec += t.durationSec;
  for (int i = 0; i < count; ++i) {
    const int ry = kListTop + 4 + i * kRowH;
    if (ry + kRowH > kListTop + listH)
      break;
    const bool sel = i == a.selectedIdx;
    if (sel) {
      Fill(g, s.selectBg);
      Box(g, 14, ry - 1, listW - 4, kRowH);
    }
    Font(g, 9,
         sel ? s.selectFg : (i == a.currentIdx ? s.ledPrimary : s.listText));
    const std::string dur = FormatTime(a.tracks[i].durationSec);
    double tw = 0, th = 0;
    g.measure(dur, &tw, &th);
    g.push();
    g.clip(20, ry, listW - tw - 30, kRowH);
    g.text(std::to_string(i + 1) + ". " + a.tracks[i].title, 20, ry);
    g.pop();
    g.text(dur, 12 + listW - tw - 10, ry);
  }

  const int by = kButtonsY;
  static const char* buttons[4] = {"ADD", "REM", "SEL", "MISC"};
  for (int i = 0; i < 4; ++i) {
    DrawBevelRect(g, s, 12 + i * 44, by, 40, 26, s.btnFace);
    Font(g, 7, s.btnText);
    g.text(buttons[i], 20 + i * 44, by + 8);
  }
  DrawBevelRect(g, s, 190, by, 148, 26, s.lcdBg, true);
  Font(g, 8, s.ledPrimary);
  const std::string selDur =
      a.selectedIdx >= 0 && a.selectedIdx < count
          ? FormatTime(a.tracks[a.selectedIdx].durationSec)
          : "0:00";
  g.text(selDur + "/" + FormatTime(totalSec), 198, by + 1);
  g.text("|< > || [] >| ^   0:01", 198, by + 13);

  DrawBevelRect(g, s, 344, by, 54, 26, s.btnFace);
  Font(g, 7, s.btnText);
  g.text("LIST", 358, by + 3);
  g.text("OPTS", 358, by + 13);
}

int RowAt(const Winamp& a, Point p) {
  if (p.y < kListTop + 4 || p.y >= kButtonsY)
    return -1;
  const int idx = (p.y - (kListTop + 4)) / kRowH;
  return idx < static_cast<int>(a.tracks.size()) ? idx : -1;
}

void PressList(Winamp& a, Point p) {
  if (p.y >= kListTop && p.y < kButtonsY) {
    const int idx = RowAt(a, p);
    if (idx >= 0) {
      a.selectedIdx = idx;
      a.refresh();
    }
    return;
  }
  auto hit = [&](int x) {
    return Rect{x, kButtonsY, 40, 26}.contains(p);
  };
  if (hit(12))
    a.later(&Winamp::openFiles);
  else if (hit(56))
    a.removeSelected();
  else if (hit(100) && !a.tracks.empty()) {
    a.selectedIdx = (a.selectedIdx + 1) % static_cast<int>(a.tracks.size());
    a.refresh();
  } else if (hit(144))
    a.later(&Winamp::miscMenu);
}

void PlaylistComponent(Composer& c, const App& app) {
  DrawingSpec spec;
  spec.viewport = app->listView;
  spec.draw = [app](DrawScope& g) {
    PaintList(g, *app);
  };
  spec.onPress = [app](Point p) {
    PressList(*app, p);
  };
  spec.onDoubleClick = [app](Point p) {
    const int idx = RowAt(*app, p);
    if (idx >= 0) {
      app->selectedIdx = idx;
      app->playIndex(idx);
    } else
      PressList(*app, p);  // fast clicks on buttons still count
  };
  c.Canvas(spec, Modifier().key("playlist").size(kWidth, kListH));
}

}  // namespace

// ----------------------------------------------------------------------------
// Entrada
// ----------------------------------------------------------------------------
int main(int argc, char** argv) {
  curl_global_init(CURL_GLOBAL_DEFAULT);

  // Created on first composition and released on close, so the timer and
  // media player never outlive the native application.
  auto app = std::make_shared<App>();
  auto closed = std::make_shared<bool>(false);

  WindowOptions options;
  options.title = "Winamp";
  options.appName = "WinampComposeClone";
  options.width = kWidth;
  options.height = kMainH + kEqH + kListH;
  options.minWidth = 0;
  options.minHeight = 0;
  options.sizeIsClient = true;
  options.resizable = false;
  options.scrollRoot = false;
  options.onFilesDropped = [app](const std::vector<std::string>& files) {
    if (*app)
      (*app)->addFiles(files);
  };
  options.onClose = [app, closed] {
    *closed = true;
    app->reset();
  };

  const int code = run(
      options,
      [app, closed](Composer& c) {
        if (*closed)
          return;
        if (!*app) {
          *app = std::make_shared<Winamp>();
          (*app)->start();
        }
        const App& winamp = *app;
        winamp->revision.get();
        c.Column(Modifier().fill().background(
                     WaSkins::Get(winamp->skin).panelLo.hex().c_str()),
                 [&] {
                   MainWindowComponent(c, winamp);
                   if (winamp->eqVisible)
                     EqualizerComponent(c, winamp);
                   if (winamp->plVisible)
                     PlaylistComponent(c, winamp);
                 });
      },
      argc, argv);

  curl_global_cleanup();
  return code;
}
