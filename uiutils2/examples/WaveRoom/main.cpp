#include <wx/sound.h>
#include <wx/wx.h>
#include <algorithm>
#include <cctype>
#include <compose/Compose.hpp>
#include <compose/OpenGL.hpp>
#include <compose/Platform.hpp>
#include <filesystem>
#include <memory>
#include <vector>
using namespace simpleutils::gui::compose;
namespace {
struct Track {
  std::string title, artist, collection, file;
};
const std::vector<Track> tracks = {
    {"First Light", "WaveRoom Originals", "Focus", "dawn.wav"},
    {"Quiet Drift", "WaveRoom Originals", "Focus", "drift.wav"},
    {"Small Orbit", "WaveRoom Originals", "Evening", "orbit.wav"}};
std::string lower(std::string s) {
  for (auto& ch : s)
    ch = char(std::tolower(static_cast<unsigned char>(ch)));
  return s;
}
std::string clockText(int s) {
  return std::to_string(s / 60) + ":" + (s % 60 < 10 ? "0" : "") +
         std::to_string(s % 60);
}
class Player : public wxEvtHandler {
 public:
  State<int> current{0}, seconds{0};
  State<bool> playing{false}, repeat{false};
  State<std::string> error{""};
  Player() : timer_(this) {
    Bind(
        wxEVT_TIMER,
        [this](wxTimerEvent&) {
          if (!playing.value())
            return;
          seconds.set(seconds.value() + 1);
          if (seconds.value() >= 10) {
            const int next =
                repeat.value() ? current.value() : current.value() + 1;
            stop();
            if (next < int(tracks.size()))
              play(next);
          }
        },
        timer_.GetId());
  }
  ~Player() override { stop(); }
  void stop() {
    timer_.Stop();
#if wxUSE_SOUND
    if (sound_) {
      wxSound::Stop();
      sound_.reset();
    }
#endif
    playing.set(false);
    seconds.set(0);
  }
  void play(int index) {
    stop();
    current.set(index);
    error.set("");
#if wxUSE_SOUND
    auto file = std::filesystem::u8path(platform::executable()).parent_path() /
                "waveroom_audio" / tracks.at(index).file;
    const auto utf8 = file.u8string();
    sound_ = std::make_unique<wxSound>(wxString::FromUTF8(
        reinterpret_cast<const char*>(utf8.data()), utf8.size()));
    if (!sound_->IsOk() || !sound_->Play(wxSOUND_ASYNC)) {
      sound_.reset();
      error.set(
          "Unable to play local WAV file. Check audio device and assets.");
      return;
    }
    playing.set(true);
    timer_.Start(1000);
#else
    error.set("This wxWidgets build does not provide wxSound.");
#endif
  }
  void advance(int offset) {
    int next =
        (current.value() + offset + int(tracks.size())) % int(tracks.size());
    play(next);
  }

 private:
  wxTimer timer_;
#if wxUSE_SOUND
  std::unique_ptr<wxSound> sound_;
#endif
};
const std::string ambient = R"GLSL(#version 330 core
uniform vec2 uResolution;
uniform float uTime;
uniform float uPlaying;
out vec4 color;
void main(){
    vec2 p=(gl_FragCoord.xy-.5*uResolution)/max(uResolution.y,1.);
    float t=uTime*uPlaying;
    float a=atan(p.y,p.x),r=length(p);
    float ring=exp(-35.*abs(r-.3-.04*sin(8.*a+t*2.)));
    vec3 bg=vec3(.035,.075,.045);
    color=vec4(bg+ring*mix(vec3(.11,.73,.33),vec3(.65,.95,.45),.5+.5*sin(a+t)),1);
}
)GLSL";
}  // namespace
int main(int argc, char** argv) {
  // Construct native timer only after wxApp initializes.
  std::shared_ptr<Player> player;
  WindowOptions o;
  o.title = "WaveRoom — Local music library";
  o.width = 1150;
  o.height = 780;
  o.minWidth = 1050;
  o.minHeight = 700;
  o.scrollRoot = false;
  o.theme.bodyBackground = "#000000";
  o.theme.surface = "#121212";
  o.theme.surfaceAlt = "#242424";
  o.theme.bodyText = "#ffffff";
  o.theme.mutedText = "#b3b3b3";
  o.theme.border = "#242424";
  o.theme.inputBackground = "#242424";
  o.theme.inputBorder = "#333333";
  o.theme.focusRing = "#1ed760";
  o.theme.radius = 8;
  o.onStart = [&] {
    if (!player)
      player = std::make_shared<Player>();
    return true;
  };
  o.onClose = [&] {
    if (player) {
      player->stop();
      player.reset();
    }
  };
  int result = run(
      o,
      [&](Composer& c) {
        // Some backends render before calling onStart.
        if (!player)
          player = std::make_shared<Player>();
        auto p = player;
        auto filter = c.remember<int>("filter", 0);
        auto search = c.remember<std::string>("search", "");
        auto favorites =
            c.remember<std::vector<bool>>("fav", {false, false, false});
        auto current = p->current.get();
        c.Column(Modifier().fill().padding(8).gap(8), [&] {
          c.Row(Modifier().fillMaxWidth().gap(10), [&] {
            c.Heading("WaveRoom", 2);
            c.Spacer(Modifier().weight(1));
            c.TextField(
                search.get(),
                [search](const std::string& value) { search.set(value); },
                "What do you want to play?", Modifier().width(340).radius(24));
            c.Spacer(Modifier().weight(1));
          });
          c.Row(Modifier().fillMaxWidth().weight(1).gap(12), [&] {
            c.Card(Modifier().width(205).fillMaxHeight().padding(12).gap(12),
                   [&] {
                     c.Heading("Your Library", 3);
                     const std::vector<std::string> tabs = {
                         "All tracks", "Favorites", "Focus", "Evening"};
                     for (int i = 0; i < int(tabs.size()); ++i)
                       c.Button(
                           tabs[i], [filter, i] { filter.set(i); },
                           Modifier()
                               .fillMaxWidth()
                               .textAlignLeft()
                               .radius(20)
                               .background(filter.get() == i ? "#ffffff"
                                                             : "#242424")
                               .textColor(filter.get() == i ? "#121212"
                                                            : "#ffffff"),
                           Variant::Dark);
                     c.Divider();
                     c.Text("Made for you", TextStyle::Muted);
                     c.Text("Local originals", TextStyle::Small);
                   });
            c.Scroll(
                Modifier()
                    .weight(1)
                    .fillMaxHeight()
                    .background("#121212")
                    .padding(16)
                    .gap(12),
                [&] {
                  c.Heading("Good evening", 1);
                  c.Row(Modifier().fillMaxWidth().gap(8), [&] {
                    for (int i = 0; i < 3; ++i)
                      c.Button(
                          tracks[i].title, [p, i] { p->play(i); },
                          Modifier()
                              .weight(1)
                              .height(64)
                              .radius(6)
                              .background("#282828")
                              .textColor("#ffffff"),
                          Variant::Dark);
                  });
                  c.Heading("Made for you", 2);
                  c.Row(Modifier().fillMaxWidth().gap(12), [&] {
                    for (int i = 0; i < 3; ++i)
                      c.Column(Modifier()
                                   .weight(1)
                                   .background("#181818")
                                   .radius(8)
                                   .padding(8)
                                   .gap(6),
                               [&] {
                                 c.Button(
                                     "♫", [p, i] { p->play(i); },
                                     Modifier()
                                         .fillMaxWidth()
                                         .height(100)
                                         .radius(6)
                                         .background(i == 0   ? "#176b48"
                                                     : i == 1 ? "#345c76"
                                                              : "#79476b")
                                         .textColor("#ffffff"),
                                     Variant::Dark);
                                 c.Text(tracks[i].title, TextStyle::Heading5);
                                 c.Text(tracks[i].collection, TextStyle::Small);
                               });
                  });
                  c.Heading("Popular tracks", 3);
                  for (size_t i = 0; i < tracks.size(); ++i) {
                    const auto& t = tracks[i];
                    const int f = filter.get();
                    if (f == 1 && !favorites.get()[i])
                      continue;
                    if (f == 2 && t.collection != "Focus")
                      continue;
                    if (f == 3 && t.collection != "Evening")
                      continue;
                    if (lower(t.title + " " + t.artist)
                            .find(lower(search.get())) == std::string::npos)
                      continue;
                    c.Row(Modifier().gap(10).fillMaxWidth().key(
                              "track" + std::to_string(i)),
                          [&] {
                            c.Container(
                                Modifier()
                                    .background(i == 0   ? "#176b48"
                                                : i == 1 ? "#345c76"
                                                         : "#79476b")
                                    .size(48, 48)
                                    .radius(9)
                                    .padding(8),
                                [&] { c.Text("0" + std::to_string(i + 1)); });
                            c.Column(Modifier().weight(1), [&] {
                              c.Text(t.title, TextStyle::Heading5);
                              c.Text(t.artist, TextStyle::Small);
                            });
                            c.Text("0:10");
                            c.OutlineButton(
                                favorites.get()[i] ? "♥" : "♡",
                                [favorites, i] {
                                  auto v = favorites.value();
                                  v[i] = !v[i];
                                  favorites.set(v);
                                },
                                Modifier()
                                    .textColor(favorites.get()[i] ? "#1ed760"
                                                                  : "#b3b3b3")
                                    .border("#242424"),
                                Variant::Dark, ButtonSize::Small);
                            c.Button(
                                int(i) == current && p->playing.get() ? "Stop"
                                                                      : "Play",
                                [p, i] {
                                  if (p->playing.value() &&
                                      p->current.value() == int(i))
                                    p->stop();
                                  else
                                    p->play(int(i));
                                },
                                Modifier()
                                    .radius(20)
                                    .background("#1ed760")
                                    .textColor("#000000"),
                                Variant::Success, ButtonSize::Small);
                          });
                    c.Divider();
                  }
                });
            c.Card(
                Modifier().width(248).fillMaxHeight().padding(12).gap(10), [&] {
                  c.Heading("Now playing", 3);
                  if (openGLCompiled) {
                    OpenGLSpec gl;
                    gl.fragmentShader = ambient;
                    gl.uniforms["uPlaying"] = p->playing.get() ? 1.f : 0.f;
                    gl.continuousRendering = p->playing.get();
                    gl.targetFPS = 30;
                    c.OpenGLPanel(
                        gl, Modifier().fillMaxWidth().height(190).key("cover"));
                  } else
                    c.Container(Modifier()
                                    .background("#176b48")
                                    .height(190)
                                    .fillMaxWidth()
                                    .radius(12)
                                    .padding(18),
                                [&] { c.Heading("WR", 1); });
                  c.Heading(tracks[current].title, 3);
                  c.Text(tracks[current].artist, TextStyle::Muted);
                  c.Text("WaveRoom Originals", TextStyle::Small);
                });
          });
          c.Card(Modifier().fillMaxWidth().padding(12).gap(10), [&] {
            c.Row(Modifier().fillMaxWidth().gap(8), [&] {
              c.Column(Modifier().weight(1), [&] {
                c.Heading(tracks[current].title, 4);
                c.Text(p->playing.get() ? "Playing locally" : "Stopped",
                       TextStyle::Small);
              });
              c.Button(
                  "|◀", [p] { p->advance(-1); },
                  Modifier().background("#121212").textColor("#b3b3b3"),
                  Variant::Dark);
              c.Button(
                  p->playing.get() ? "■" : "▶",
                  [p] {
                    if (p->playing.value())
                      p->stop();
                    else
                      p->play(p->current.value());
                  },
                  Modifier()
                      .size(44, 44)
                      .radius(22)
                      .background("#ffffff")
                      .textColor("#000000"),
                  Variant::Light);
              c.Button(
                  "▶|", [p] { p->advance(1); },
                  Modifier().background("#121212").textColor("#b3b3b3"),
                  Variant::Dark);
              c.Checkbox("Repeat", p->repeat.get(),
                         [p](bool v) { p->repeat.set(v); });
            });
            c.ProgressBar(
                p->seconds.get(), 10, Variant::Success,
                Modifier().fillMaxWidth().background("#535353").textColor(
                    "#1ed760"));
            c.Text(clockText(p->seconds.get()) + " / 0:10", TextStyle::Small);
            if (!p->error.get().empty())
              c.Alert(p->error.get(), Variant::Warning);
          });
        });
      },
      argc, argv);
  player.reset();
  return result;
}
