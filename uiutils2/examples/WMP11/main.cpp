// Windows Media Player 11 style UI on the uiutils2 Compose API, with Subsonic.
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
#include <initializer_list>
#include <iomanip>
#include <map>
#include <memory>
#include <random>
#include <sstream>
#include <string>
#include <vector>

using namespace simpleutils::gui::compose;

namespace {

struct Track {
  std::string path;
  std::string title;
  int durationSec = 0;
};

// ----------------------------------------------------------------------------
// Subsonic / OpenSubsonic client (plain or token auth)
// ----------------------------------------------------------------------------
struct SubsonicConfig {
  std::string serverUrl;
  std::string user;
  std::string password;
  std::string clientName = "Wmp11Compose";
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
      outError = "Could not initialise libcurl.";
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
      return "Not a Subsonic response (check the URL): " + body.substr(0, 200);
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
      errorOut = "The server returned 0 songs.";
    return result;
  }
};

// ----------------------------------------------------------------------------
// Player state
// ----------------------------------------------------------------------------
constexpr int kNavH = 38, kSideW = 210, kPreviewH = 175, kHeaderH = 36,
              kBarH = 66;
constexpr int kRowH = 20, kScrollStep = 12;  // Canvas scroll unit in pixels.

std::string Clock(long long seconds) {
  char out[24];
  std::snprintf(out, sizeof out, "%lld:%02lld", seconds / 60, seconds % 60);
  return out;
}

class Player : public std::enable_shared_from_this<Player> {
 public:
  State<int> revision{0};
  std::vector<Track> tracks;
  int current = -1, selected = -1, activeTab = 0;
  bool playing = false, paused = false, shuffle = false, repeat = false,
       muted = false;
  double volume = 0.65;
  long long elapsedMs = 0;
  enum class Drag { None, Seek, Volume } drag = Drag::None;

  std::shared_ptr<Viewport> nav = std::make_shared<Viewport>();
  std::shared_ptr<Viewport> video = std::make_shared<Viewport>();
  std::shared_ptr<Viewport> preview = std::make_shared<Viewport>();
  std::shared_ptr<Viewport> header = std::make_shared<Viewport>();
  std::shared_ptr<Viewport> list = std::make_shared<Viewport>();
  std::shared_ptr<Viewport> bar = std::make_shared<Viewport>();

  void start() {
    std::weak_ptr<Player> weak = shared_from_this();
    media_.onFinished([weak] {
      if (auto self = weak.lock())
        self->finished();
    });
    timer_.start(250, [weak] {
      if (auto self = weak.lock())
        self->tick();
    });
  }

  void refresh() { revision.set(revision.value() + 1); }

  // Run after the current input event, so popups and dialogs are safe.
  void later(void (Player::*action)()) {
    std::weak_ptr<Player> weak = shared_from_this();
    post([weak, action] {
      if (auto self = weak.lock())
        ((*self).*action)();
    });
  }

  bool valid(int i) const {
    return i >= 0 && i < static_cast<int>(tracks.size());
  }

  long long durationMs() const {
    const long long real = media_.length();
    if (real > 0)
      return real;
    return valid(current) ? tracks[current].durationSec * 1000LL : 0;
  }

  void addFiles(const std::vector<std::string>& files) {
    for (const auto& f : files) {
      const auto name = std::filesystem::u8path(f).stem().u8string();
      tracks.push_back({f, std::string(name.begin(), name.end()), 0});
    }
    if (selected < 0 && !tracks.empty())
      selected = 0;
    refresh();
  }

  void openFiles() {
    const auto files = showOpenFilesDialog(
        "Open audio files",
        "Audio (*.mp3;*.wav;*.ogg;*.flac)|*.mp3;*.wav;*.ogg;*.flac|All "
        "(*.*)|*.*");
    if (files.empty())
      return;
    const int first = static_cast<int>(tracks.size());
    addFiles(files);
    playIndex(first);
  }

  void playIndex(int i) {
    if (!valid(i))
      return;
    current = selected = i;
    playing = true;
    paused = false;
    elapsedMs = 0;
    media_.setVolume(muted ? 0.0 : volume);
    media_.play(tracks[i].path);
    reveal(i);
    refresh();
  }

  void togglePlay() {
    if (playing) {
      paused = !paused;
      paused ? media_.pause() : media_.resume();
      refresh();
    } else if (!tracks.empty()) {
      playIndex(valid(selected) ? selected : 0);
    } else {
      later(&Player::menu);
    }
  }

  void stop() {
    playing = paused = false;
    elapsedMs = 0;
    media_.stop();
    refresh();
  }

  void step(int direction) {
    const int n = static_cast<int>(tracks.size());
    if (!n)
      return;
    if (shuffle && n > 1) {
      std::uniform_int_distribution<int> pick(1, n - 1);
      playIndex((std::max(0, current) + pick(random_)) % n);
    } else {
      playIndex((current + direction + n) % n);
    }
  }

  void seek(double ratio) {
    const long long total = durationMs();
    if (!playing || total <= 0)
      return;
    elapsedMs = static_cast<long long>(total * std::clamp(ratio, 0.0, 1.0));
    media_.seek(elapsedMs);
    refresh();
  }

  void setVolume(double v) {
    volume = std::clamp(v, 0.0, 1.0);
    muted = false;
    media_.setVolume(volume);
    refresh();
  }

  void toggleMute() {
    muted = !muted;
    media_.setVolume(muted ? 0.0 : volume);
    refresh();
  }

  void removeSelected() {
    if (!valid(selected))
      return;
    if (selected == current) {
      stop();
      current = -1;
    } else if (selected < current)
      --current;
    tracks.erase(tracks.begin() + selected);
    selected = std::min(selected, static_cast<int>(tracks.size()) - 1);
    refresh();
  }

  void clear() {
    tracks.clear();
    current = selected = -1;
    list->scrollTo = {0, 0};
    stop();
  }

  void menu() {
    showPopup(
        {entry("Subsonic: Connect...", [](Player& p) { p.connectDialog(); }),
         entry("Subsonic: Load random songs",
               [](Player& p) { p.fetchRandom(); }),
         entry("Subsonic: Search...", [](Player& p) { p.searchDialog(); }),
         separator(), entry("Open files...", [](Player& p) { p.openFiles(); }),
         entry("Remove selected", [](Player& p) { p.removeSelected(); }),
         entry("Clear playlist", [](Player& p) { p.clear(); })});
  }

  void connectDialog() {
    SubsonicConfig cfg = subsonic_.GetConfig();
    if (cfg.serverUrl.empty())
      cfg.serverUrl = "http://localhost:4533";

    DialogOptions options;
    options.title = "Connect to Subsonic";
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
        field("Server URL:", url, "url", false);
        field("User:", user, "user", false);
        field("Password:", pass, "pass", true);
        c.Checkbox("Plain authentication (p=password)", plain.get(),
                   [plain](bool v) { plain.set(v); });
        c.Spacer(Modifier().weight(1));
        c.Row(Modifier().fillMaxWidth().gap(8), [&] {
          c.Spacer(Modifier().weight(1));
          c.OutlineButton(
              "Cancel", [] { closeDialog(false); }, Modifier().minWidth(100),
              Variant::Secondary);
          c.Button("Connect", accept, Modifier().minWidth(100));
        });
      });
    });
    if (!accepted)
      return;
    subsonic_.SetConfig(cfg);

    std::string error;
    std::vector<SubsonicTrack> songs;
    {
      WaitCursor wait;
      if (subsonic_.Ping(error))
        songs = subsonic_.GetRandomSongs(50, error);
    }
    load(songs, error);
  }

  void fetchRandom() {
    if (!subsonic_.IsConfigured()) {
      connectDialog();
      return;
    }
    std::string error;
    std::vector<SubsonicTrack> songs;
    {
      WaitCursor wait;
      songs = subsonic_.GetRandomSongs(50, error);
    }
    load(songs, error);
  }

  void searchDialog() {
    if (!subsonic_.IsConfigured()) {
      connectDialog();
      return;
    }
    const auto query = showPrompt("Search Subsonic", "Song or artist:");
    if (!query || query->empty())
      return;
    std::string error;
    std::vector<SubsonicTrack> songs;
    {
      WaitCursor wait;
      songs = subsonic_.SearchSongs(*query, 100, error);
    }
    load(songs, error);
  }

 private:
  SubsonicClient subsonic_;
  MediaPlayer media_;
  Timer timer_;
  std::mt19937 random_{std::random_device{}()};

  void load(const std::vector<SubsonicTrack>& songs, const std::string& error) {
    if (songs.empty()) {
      showMessage("Subsonic", error, MessageKind::Warning);
      return;
    }
    tracks.clear();
    for (const auto& s : songs) {
      const std::string label =
          s.artist.empty() ? s.title : s.artist + " - " + s.title;
      tracks.push_back({subsonic_.BuildStreamUrl(s.id), label, s.duration});
    }
    playIndex(0);
  }

  // Scroll the playlist so row i is visible.
  void reveal(int i) {
    const int top = i * kRowH, height = list->size.y;
    const int offset = list->offset.y * kScrollStep;
    if (top < offset)
      list->scrollTo = {0, top / kScrollStep};
    else if (height > 0 && top + kRowH > offset + height)
      list->scrollTo = {0,
                        (top + kRowH - height + kScrollStep - 1) / kScrollStep};
  }

  void finished() {
    const bool last = current + 1 >= static_cast<int>(tracks.size());
    if (shuffle || !last || repeat)
      step(1);
    else
      stop();
  }

  void tick() {
    if (!playing || paused)
      return;
    const long long now = media_.position();
    if (now / 1000 == elapsedMs / 1000)
      return;
    elapsedMs = now;
    refresh();
  }

  MenuItem entry(const std::string& label,
                 std::function<void(Player&)> action) {
    std::weak_ptr<Player> weak = shared_from_this();
    MenuItem item;
    item.label = label;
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
};

using App = std::shared_ptr<Player>;

// ----------------------------------------------------------------------------
// Drawing helpers
// ----------------------------------------------------------------------------
void Polygon(DrawScope& g,
             std::initializer_list<std::pair<double, double>> points) {
  VectorPath path;
  for (const auto& p : points) {
    if (path.segments.empty())
      path.moveTo(p.first, p.second);
    else
      path.lineTo(p.first, p.second);
  }
  path.closePath();
  g.fillPath(path);
}
void Solid(DrawScope& g, const char* color) {
  g.fill(color);
  g.stroke("");
}
void Box(DrawScope& g, double x, double y, double w, double h) {
  g.rounded(x, y, w, h, 0);
}
void Line(DrawScope& g, const char* color, double width, double x1, double y1,
          double x2, double y2) {
  g.stroke(color, width);
  g.line(x1, y1, x2, y2);
}
void Font(DrawScope& g, int points, const char* color, bool bold = false) {
  g.setPointFont(points, bold, false, color);
}
void Centered(DrawScope& g, const std::string& text, double center, double y) {
  double w = 0, h = 0;
  g.measure(text, &w, &h);
  g.text(text, center - w / 2.0, y);
}

// ----------------------------------------------------------------------------
// Navigation bar
// ----------------------------------------------------------------------------
void PaintNav(DrawScope& g, const Player& p) {
  const int w = p.nav->size.x, h = kNavH;
  g.linearGradient(0, 0, 0, h, "#263042", "#05080e");
  g.stroke("");
  Box(g, 0, 0, w, h);
  g.linearGradient(0, 0, 0, h * 0.45, "#ffffff37", "#ffffff0a");
  Box(g, 0, 0, w, h * 0.45);
  Line(g, "#5a78a078", 1, 0, h - 1, w, h - 1);

  auto circle = [&](double cx, bool active, double dir) {
    const double cy = h / 2.0, r = 13;
    g.radialGradient(cx, cy - r * 0.3, cx, cy, r,
                     active ? "#6eb9ff" : "#787d87",
                     active ? "#0f4ba5" : "#2d323a");
    g.stroke("#ffffff8c", 1);
    g.ellipse(cx - r, cy - r, r * 2, r * 2);
    Line(g, "#ffffff", 2, cx - 4 * dir, cy, cx + 4 * dir, cy);
    Line(g, "#ffffff", 2, cx + 4 * dir, cy, cx + dir, cy - 3);
    Line(g, "#ffffff", 2, cx + 4 * dir, cy, cx + dir, cy + 3);
  };
  circle(24, true, -1);
  circle(54, false, 1);

  static const char* tabs[5] = {"Now Playing", "Library", "Rip", "Burn",
                                "Sync"};
  for (int i = 0; i < 5; ++i) {
    const double x = 95 + i * 105, width = 105;
    if (i == p.activeTab) {
      g.linearGradient(x, 4, x, h - 1, "#5f9be1e6", "#14468ceb");
      g.stroke("#a0d2ffc8", 1);
      g.rounded(x, 4, width, h - 5, 3);
      g.fill("");
      g.dashedStroke("#ffffffa0", 1, true);
      Box(g, x + 2, 6, width - 4, h - 9);
      Solid(g, "#ffffff");
      Polygon(g, {{x + width / 2 - 3, h - 8},
                  {x + width / 2 + 3, h - 8},
                  {x + width / 2, h - 4}});
    }
    Font(g, 9, "#ffffff");
    Centered(g, tabs[i], x + width / 2, 11);
  }
  Font(g, 9, "#ffffff");
  g.text("\u00BB", w - 22, (h - 14) / 2.0);
}

void PressNav(Player& p, Point at) {
  if (at.x >= p.nav->size.x - 30) {
    p.later(&Player::menu);
    return;
  }
  if (at.x < 95) {
    if (at.x >= 11 && at.x <= 37) {
      p.activeTab = 0;
      p.refresh();
    }
    return;
  }
  const int tab = (at.x - 95) / 105;
  if (tab > 4)
    return;
  p.activeTab = tab;
  p.refresh();
  if (tab == 1)
    p.later(&Player::menu);
}

// ----------------------------------------------------------------------------
// Video area and playlist pane
// ----------------------------------------------------------------------------
void PaintVideo(DrawScope& g, const Player& p) {
  const Point size = p.video->size;
  Solid(g, "#000000");
  Box(g, 0, 0, size.x, size.y);
  if (!p.playing || !p.valid(p.current))
    return;
  Font(g, 12, "#e6f0ff", true);
  Centered(g, p.tracks[p.current].title, size.x / 2.0, size.y / 2.0 - 20);
  Font(g, 9, "#7fb2e8");
  const long long total = p.durationMs() / 1000;
  Centered(g, Clock(p.elapsedMs / 1000) + (total ? " / " + Clock(total) : ""),
           size.x / 2.0, size.y / 2.0 + 8);
}

void PaintPreview(DrawScope& g, const Player& p) {
  const int w = p.preview->size.x, h = kPreviewH;
  Solid(g, "#f5f8fc");
  Box(g, 0, 0, w, h);
  Solid(g, "#2d91eb");
  Polygon(g, {{w - 24.0, 15},
              {w - 16.0, 15},
              {w - 16.0, 11},
              {w - 10.0, 17.5},
              {w - 16.0, 24},
              {w - 16.0, 20},
              {w - 24.0, 20}});
  const double dx = (w - 68) / 2.0, dy = 28;
  g.fill("#ffffff");
  g.stroke("#bec3cd", 1.5);
  Box(g, dx, dy, 68, 86);
  g.linearGradient(dx + 18, dy + 22, dx + 52, dy + 62, "#5fb9ff", "#0f5fdc");
  g.stroke("");
  Polygon(g, {{dx + 20, dy + 20}, {dx + 54, dy + 42}, {dx + 20, dy + 64}});
  Font(g, 9, "#50555f");
  Centered(g,
           p.tracks.empty() ? "No items"
                            : std::to_string(p.tracks.size()) + " item(s)",
           w / 2.0, 126);
  Line(g, "#b4becd", 1, 0, 0, 0, h);
  Line(g, "#c8d2de", 1, 0, h - 1, w, h - 1);
}

void PaintHeader(DrawScope& g, const Player& p) {
  const int w = p.header->size.x;
  Solid(g, "#ffffff");
  Box(g, 0, 0, w, kHeaderH);
  Font(g, 9, "#000000");
  g.text("Now Playing  \u25BC", 14, 11);
  Line(g, "#8c919b", 2, w - 22, 13, w - 12, 23);
  Line(g, "#8c919b", 2, w - 12, 13, w - 22, 23);
  Line(g, "#b4becd", 1, 0, 0, 0, kHeaderH);
}

// The canvas shows a native scrollbar once extent exceeds its height.
void PaintList(DrawScope& g, const Player& p) {
  const Point size = p.list->size;
  const int count = static_cast<int>(p.tracks.size());
  const int height = std::max(size.y, count * kRowH);
  p.list->extent = {size.x, height};
  Solid(g, "#ffffff");
  Box(g, 0, 0, size.x, height);
  Line(g, "#b4becd", 1, 0, 0, 0, height);
  if (!count) {
    Font(g, 9, "#1e1e1e", true);
    Centered(g, "Drag items here", size.x / 2.0, 58);
    Font(g, 9, "#3c3c3c");
    Centered(g, "to create a playlist.", size.x / 2.0, 76);
    return;
  }
  for (int i = 0; i < count; ++i) {
    const int y = i * kRowH;
    if (i == p.selected) {
      Solid(g, "#cfe3fb");
      Box(g, 2, y, size.x - 4, kRowH);
    }
    const Track& t = p.tracks[i];
    const std::string time = t.durationSec ? Clock(t.durationSec) : "";
    Font(g, 9, i == p.current ? "#0a62c9" : "#1e283c", i == p.current);
    double tw = 0, th = 0;
    g.measure(time, &tw, &th);
    g.push();
    g.clip(10, y, std::max(0.0, size.x - tw - 24), kRowH);
    g.text(t.title, 10, y + 2);
    g.pop();
    g.text(time, size.x - tw - 8, y + 2);
  }
}

int RowAt(const Player& p, Point at) {
  const int row = at.y / kRowH;
  return at.y >= 0 && p.valid(row) ? row : -1;
}

// ----------------------------------------------------------------------------
// Transport bar
// ----------------------------------------------------------------------------
struct BarLayout {
  double width, pill, center, cy = 37;
  explicit BarLayout(const Player& p)
      : width(p.bar->size.x), pill((width - 390) / 2.0), center(width / 2.0) {}
};

void PaintBar(DrawScope& g, const Player& p) {
  const BarLayout m(p);
  const double w = m.width, h = kBarH, x = m.pill, c = m.center, cy = m.cy;
  g.linearGradient(0, 0, 0, h, "#e1ecf8", "#afc6e0");
  g.stroke("");
  Box(g, 0, 0, w, h);

  Line(g, "#96aac3", 2, 16, 7, w - 16, 7);
  const long long total = p.durationMs();
  if (p.playing && total > 0) {
    const double at =
        16 + (w - 32) * std::clamp(double(p.elapsedMs) / total, 0.0, 1.0);
    Line(g, "#2878e1", 3, 16, 7, at, 7);
    g.fill("#2878e1");
    g.stroke("#ffffff", 1);
    g.ellipse(at - 5, 2, 10, 10);
  }

  g.linearGradient(0, cy - 16, 0, cy + 16, "#f5f9ffdc", "#c3d4e8dc");
  g.stroke("#879bb4", 1);
  g.rounded(x, cy - 16, 390, 32, 16);

  Font(g, 11, p.shuffle ? "#f07000" : "#144b96", true);
  g.text("\u21C4", x + 18, cy - 9);
  Font(g, 11, p.repeat ? "#f07000" : "#144b96", true);
  g.text("\u21BB", x + 46, cy - 9);
  Line(g, "#9baabe", 1, x + 74, cy - 9, x + 74, cy + 9);
  Solid(g, "#788291");
  Box(g, x + 92, cy - 5, 10, 10);

  g.linearGradient(0, cy - 11, 0, cy + 11, "#f0f6fc", "#b4c3d7");
  g.stroke("#6e7d91", 1);
  g.rounded(c - 68, cy - 11, 56, 22, 6);
  g.rounded(c + 12, cy - 11, 56, 22, 6);
  Font(g, 9, "#4b5564", true);
  g.text("|\u25C0\u25C0", c - 54, cy - 7);
  g.text("\u25B6\u25B6|", c + 26, cy - 7);

  g.radialGradient(c, cy - 6, c, cy, 21, "#78c8ff", "#0c48a5");
  g.stroke("#ffffffd2", 1.5);
  g.ellipse(c - 21, cy - 21, 42, 42);
  g.linearGradient(0, cy - 21, 0, cy, "#ffffffa0", "#ffffff0f");
  g.stroke("");
  g.ellipse(c - 15, cy - 18, 30, 19);
  Solid(g, "#ffffff");
  if (p.playing && !p.paused) {
    Box(g, c - 6, cy - 8, 4, 16);
    Box(g, c + 2, cy - 8, 4, 16);
  } else {
    Polygon(g, {{c - 5, cy - 9}, {c + 10, cy}, {c - 5, cy + 9}});
  }

  Font(g, 12, "#144b96");
  g.text("\U0001F50A", x + 280, cy - 10);
  if (p.muted)
    Line(g, "#d02020", 2, x + 280, cy + 8, x + 298, cy - 8);
  const double vx = x + 308;
  Line(g, "#8291a5", 3, vx, cy, vx + 64, cy);
  g.fill("#2878e1");
  g.stroke("#ffffff", 1);
  g.ellipse(vx + 64 * p.volume - 6, cy - 6, 12, 12);

  g.fill("");
  g.stroke("#5a6e87", 1.2);
  Box(g, w - 28, h - 38, 13, 12);
  Font(g, 9, "#1950a0", true);
  g.text("\u2199", w - 26, h - 19);
}

void DragBar(Player& p, Point at) {
  const BarLayout m(p);
  if (p.drag == Player::Drag::Seek)
    p.seek((at.x - 16) / std::max(1.0, m.width - 32));
  else if (p.drag == Player::Drag::Volume)
    p.setVolume((at.x - (m.pill + 308)) / 64.0);
}

void PressBar(Player& p, Point at) {
  const BarLayout m(p);
  const double x = at.x - m.pill, dx = at.x - m.center, dy = at.y - m.cy;
  if (at.y <= 13) {
    p.drag = Player::Drag::Seek;
    DragBar(p, at);
    return;
  }
  if (dx * dx + dy * dy <= 22 * 22) {
    p.togglePlay();
    return;
  }
  if (std::abs(dy) > 14)
    return;
  if (dx >= -68 && dx < -12)
    p.step(-1);
  else if (dx > 12 && dx <= 68)
    p.step(1);
  else if (x >= 12 && x < 40) {
    p.shuffle = !p.shuffle;
    p.refresh();
  } else if (x >= 40 && x < 72) {
    p.repeat = !p.repeat;
    p.refresh();
  } else if (x >= 84 && x < 110)
    p.stop();
  else if (x >= 276 && x < 300)
    p.toggleMute();
  else if (x >= 302 && x <= 378) {
    p.drag = Player::Drag::Volume;
    DragBar(p, at);
  }
}

// ----------------------------------------------------------------------------
// Components
// ----------------------------------------------------------------------------
DrawingSpec Surface(const App& app, const std::shared_ptr<Viewport>& view,
                    void (*paint)(DrawScope&, const Player&)) {
  DrawingSpec spec;
  spec.viewport = view;
  spec.draw = [app, paint](DrawScope& g) {
    paint(g, *app);
  };
  spec.onContext = [app] {
    app->later(&Player::menu);
  };
  return spec;
}

void NavBar(Composer& c, const App& app) {
  auto spec = Surface(app, app->nav, PaintNav);
  spec.onPress = [app](Point at) {
    PressNav(*app, at);
  };
  c.Canvas(spec, Modifier().key("nav").fillMaxWidth().height(kNavH));
}

void PlaylistPane(Composer& c, const App& app) {
  c.Column(
      Modifier().key("side").width(kSideW).fillMaxHeight().background(
          "#ffffff"),
      [&] {
        c.Canvas(Surface(app, app->preview, PaintPreview),
                 Modifier().key("preview").fillMaxWidth().height(kPreviewH));

        auto header = Surface(app, app->header, PaintHeader);
        header.onPress = [app](Point at) {
          if (at.x >= app->header->size.x - 30)
            app->clear();
          else
            app->later(&Player::menu);
        };
        c.Canvas(header,
                 Modifier().key("header").fillMaxWidth().height(kHeaderH));

        auto list = Surface(app, app->list, PaintList);
        list.onPress = [app](Point at) {
          const int row = RowAt(*app, at);
          if (row >= 0) {
            app->selected = row;
            app->refresh();
          }
        };
        list.onDoubleClick = [app](Point at) {
          const int row = RowAt(*app, at);
          if (row >= 0)
            app->playIndex(row);
        };
        c.Canvas(list,
                 Modifier().key("list").fillMaxWidth().minHeight(40).weight(1));
      });
}

void TransportBar(Composer& c, const App& app) {
  auto spec = Surface(app, app->bar, PaintBar);
  spec.onPress = [app](Point at) {
    PressBar(*app, at);
  };
  spec.onDrag = [app](Point at) {
    DragBar(*app, at);
  };
  spec.onRelease = [app](Point) {
    app->drag = Player::Drag::None;
  };
  c.Canvas(spec, Modifier().key("bar").fillMaxWidth().height(kBarH));
}

}  // namespace

int main(int argc, char** argv) {
  curl_global_init(CURL_GLOBAL_DEFAULT);
#ifdef __unix__
  // Keep the playlist scrollbar visible: GTK hides overlay scrollbars.
  setenv("GTK_OVERLAY_SCROLLING", "0", 0);
#endif

  // Released on close so timer and media never outlive the application.
  auto app = std::make_shared<App>();
  auto closed = std::make_shared<bool>(false);

  WindowOptions options;
  options.title = "Windows Media Player";
  options.appName = "Wmp11Compose";
  options.width = 760;
  options.height = 520;
  options.minWidth = 620;
  options.minHeight = 400;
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
          *app = std::make_shared<Player>();
          (*app)->start();
        }
        const App& player = *app;
        player->revision.get();
        c.Column(Modifier().fill().background("#000000"), [&] {
          NavBar(c, player);
          c.Row(Modifier().key("middle").fillMaxWidth().weight(1), [&] {
            c.Canvas(Surface(player, player->video, PaintVideo),
                     Modifier()
                         .key("video")
                         .minWidth(100)
                         .minHeight(100)
                         .weight(1)
                         .fillMaxHeight());
            PlaylistPane(c, player);
          });
          TransportBar(c, player);
        });
      },
      argc, argv);

  curl_global_cleanup();
  return code;
}
