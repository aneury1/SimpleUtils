// Included within the wx backend's private namespace.
#if UIUTILS_HAS_OPENGL
wxGLAttributes displayAttributes() {
  wxGLAttributes attrs;
  attrs.PlatformDefaults().RGBA().DoubleBuffer().Depth(24).EndList();
  return attrs;
}
class ShaderSurface final : public wxGLCanvas {
 public:
  ShaderSurface(wxWindow* parent, const wxGLAttributes& attrs)
      : wxGLCanvas(parent, attrs, wxID_ANY, wxDefaultPosition, wxDefaultSize,
                   wxBORDER_NONE | wxWANTS_CHARS),
        timer_(this) {
    Bind(wxEVT_PAINT, &ShaderSurface::paint, this);
    Bind(wxEVT_SIZE, [this](wxSizeEvent& e) {
      Refresh(false);
      e.Skip();
    });
    Bind(wxEVT_ERASE_BACKGROUND, [](wxEraseEvent&) {});
    Bind(
        wxEVT_TIMER,
        [this](wxTimerEvent&) {
          if (IsShownOnScreen())
            Refresh(false);
        },
        timer_.GetId());
    Bind(wxEVT_MOTION, [this](wxMouseEvent& e) {
      mouse_ = e.GetPosition();
      Refresh(false);
      e.Skip();
    });
    auto mouseButton = [this](wxMouseEvent& e) {
      mouse_ = e.GetPosition();
      if (e.ButtonDown())
        SetFocus();
      auto s = spec_;
      if (s && s->onMouseButton) {
        try {
          s->onMouseButton(
              float(mouse_.x * GetContentScaleFactor()),
              float((GetClientSize().y - mouse_.y) * GetContentScaleFactor()),
              int(e.GetButton()), e.ButtonDown());
        } catch (...) {
          report("Mouse callback failed");
        }
      }
      Refresh(false);
      e.Skip();
    };
    Bind(wxEVT_LEFT_DOWN, mouseButton);
    Bind(wxEVT_LEFT_UP, mouseButton);
    Bind(wxEVT_RIGHT_DOWN, mouseButton);
    Bind(wxEVT_RIGHT_UP, mouseButton);
    Bind(wxEVT_MIDDLE_DOWN, mouseButton);
    Bind(wxEVT_MIDDLE_UP, mouseButton);
    auto key = [this](wxKeyEvent& e) {
      auto s = spec_;
      if (s && s->onKey) {
        try {
          s->onKey(e.GetKeyCode(), e.GetEventType() == wxEVT_KEY_DOWN);
        } catch (...) {
          report("Key callback failed");
        }
      }
      e.Skip();
    };
    Bind(wxEVT_KEY_DOWN, key);
    Bind(wxEVT_KEY_UP, key);
  }
  ~ShaderSurface() override { shutdown(); }
  void apply(std::shared_ptr<OpenGLSpec> spec, bool enabled) {
    spec_ = std::move(spec);
    Enable(enabled);
    if (enabled && spec_ && spec_->continuousRendering && !failed_) {
      int ms = std::max(1, 1000 / spec_->targetFPS);
      if (!timer_.IsRunning() || timer_.GetInterval() != ms)
        timer_.Start(ms);
    } else
      timer_.Stop();
    Refresh(false);
  }
  void shutdown() noexcept {
    timer_.Stop();
    if (context_ && initialized_ && SetCurrent(*context_)) {
      if (destroy_)
        try {
          destroy_();
        } catch (...) {}
      program_.reset();
      if (vao_)
        glDeleteVertexArrays(1, &vao_);
    } else
      program_.abandon();
    vao_ = 0;
    initialized_ = false;
    destroy_ = {};
    context_.reset();
  }

 private:
  using Clock = std::chrono::steady_clock;
  void report(const std::string& msg) noexcept {
    if (msg == lastError_)
      return;
    lastError_ = msg;
    auto s = spec_;
    if (s && s->onError) {
      try {
        s->onError(msg);
      } catch (...) {}
    } else
      wxLogWarning("%s", toWx(msg));
  }
  void fatal(const std::string& msg) {
    failed_ = true;
    timer_.Stop();
    report(msg);
  }
  bool initialize(const OpenGLSpec& s) {
    wxGLContextAttrs attrs;
    attrs.PlatformDefaults().CoreProfile().OGLVersion(s.majorVersion,
                                                      s.minorVersion);
#ifdef __WXOSX__
    attrs.ForwardCompatible();
#endif
    attrs.EndList();
    context_ = std::make_unique<wxGLContext>(this, nullptr, &attrs);
    if (!context_->IsOK() || !SetCurrent(*context_)) {
      fatal("Could not create or activate requested OpenGL core context");
      return false;
    }
    glewExperimental = GL_TRUE;
    const GLenum status = glewInit();
    bool loaderReady = status == GLEW_OK;
#if defined(__linux__) && defined(GLEW_ERROR_NO_GLX_DISPLAY)
    // wxGTK can create an EGL context even on an X11 desktop.
    if (status == GLEW_ERROR_NO_GLX_DISPLAY) {
      loaderReady = glGetString(GL_VERSION) != nullptr && glGenVertexArrays &&
                    glBindVertexArray && glDeleteVertexArrays &&
                    glCreateShader && glShaderSource && glCompileShader &&
                    glGetShaderiv && glGetShaderInfoLog && glDeleteShader &&
                    glCreateProgram && glAttachShader && glLinkProgram &&
                    glGetProgramiv && glGetProgramInfoLog && glDeleteProgram &&
                    glUseProgram && glGetUniformLocation && glUniform1f &&
                    glUniform2f && glUniform3f && glUniform4f && glUniform1i;
    }
#endif
    if (!loaderReady) {
      fatal("GLEW initialization failed: " +
            std::string(
                reinterpret_cast<const char*>(glewGetErrorString(status))));
      return false;
    }
    // Some core drivers leave a spurious GL_INVALID_ENUM after glewInit.
    glGetError();
    GLint major = 0, minor = 0;
    glGetIntegerv(GL_MAJOR_VERSION, &major);
    glGetIntegerv(GL_MINOR_VERSION, &minor);
    if (major < s.majorVersion ||
        (major == s.majorVersion && minor < s.minorVersion)) {
      fatal("Driver returned an OpenGL version below the requested version");
      return false;
    }
    glGenVertexArrays(1, &vao_);
    if (!vao_) {
      fatal("Could not create vertex array");
      return false;
    }
    initialized_ = true;
    started_ = last_ = Clock::now();
    destroy_ = s.onDestroy;
    if (s.onInitialize)
      s.onInitialize();
    return true;
  }
  void paint(wxPaintEvent&) {
    wxPaintDC dc(this);
    auto s = spec_;
    if (!s || failed_ || !IsShownOnScreen())
      return;
    const auto size = GetClientSize();
    const double scale = GetContentScaleFactor();
    int w = int(std::lround(size.x * scale)),
        h = int(std::lround(size.y * scale));
    if (w <= 0 || h <= 0)
      return;
    try {
      if (!initialized_ && !initialize(*s))
        return;
      if (!SetCurrent(*context_)) {
        fatal("Could not make OpenGL context current");
        return;
      }
      if (w != width_ || h != height_) {
        width_ = w;
        height_ = h;
        glViewport(0, 0, w, h);
        if (s->onResize)
          s->onResize(w, h);
      }
      const auto now = Clock::now();
      OpenGLFrame frame{w,
                        h,
                        std::chrono::duration<double>(now - started_).count(),
                        std::chrono::duration<double>(now - last_).count(),
                        float(mouse_.x * scale),
                        float((size.y - mouse_.y) * scale)};
      last_ = now;
      glViewport(0, 0, w, h);
      if (s->onRender)
        s->onRender(frame);
      else {
        const std::string v =
            s->vertexShader.empty() ? defaultVertexShader : s->vertexShader;
        const std::string f = s->fragmentShader.empty() ? defaultFragmentShader
                                                        : s->fragmentShader;
        if (!attempted_ || v != vertex_ || f != fragment_) {
          attempted_ = true;
          vertex_ = v;
          fragment_ = f;
          std::string err;
          if (!program_.compile(v, f, err))
            report(err);
          else if (!lastError_.empty()) {
            lastError_.clear();
            if (s->onError)
              s->onError({});
          }
        }
        glDisable(GL_DEPTH_TEST);
        glClearColor(.035f, .055f, .08f, 1);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
        if (program_.id()) {
          program_.bind();
          glBindVertexArray(vao_);
          program_.setUniform("uTime", float(frame.time));
          program_.setUniform("uDeltaTime", float(frame.deltaTime));
          program_.setUniform("uResolution",
                              std::array<float, 2>{float(w), float(h)});
          program_.setUniform("uMouse",
                              std::array<float, 2>{frame.mouseX, frame.mouseY});
          for (const auto& item : s->uniforms)
            program_.setUniform(item.first, item.second);
          glDrawArrays(GL_TRIANGLES, 0, 3);
          glBindVertexArray(0);
          ShaderProgram::unbind();
        }
      }
      SwapBuffers();
    } catch (const std::exception& e) {
      fatal(e.what());
    } catch (...) {
      fatal("OpenGL callback failed");
    }
  }
  std::shared_ptr<OpenGLSpec> spec_;
  std::unique_ptr<wxGLContext> context_;
  wxTimer timer_;
  ShaderProgram program_;
  GLuint vao_ = 0;
  bool initialized_ = false, failed_ = false, attempted_ = false;
  int width_ = 0, height_ = 0;
  wxPoint mouse_{0, 0};
  Clock::time_point started_, last_;
  std::string vertex_, fragment_, lastError_;
  std::function<void()> destroy_;
};
#endif

class OpenGLControl final : public wxPanel {
 public:
  explicit OpenGLControl(wxWindow* parent) : wxPanel(parent) {
    sizer_ = new wxBoxSizer(wxVERTICAL);
    SetSizer(sizer_);
    SetMinSize(wxSize(100, 100));
  }
  ~OpenGLControl() override {
#if UIUTILS_HAS_OPENGL
    if (surface_)
      surface_->shutdown();
#endif
  }
  void apply(const Node& node, const Theme&, const wxColour& inherited,
             bool enabled) {
    SetBackgroundColour(parseColor(node.modifier.backgroundColor, inherited));
    addWindowConstraint(this, node.modifier);
    const auto minSize = GetMinSize();
    SetMinSize(wxSize(minSize.x < 0 ? 100 : minSize.x,
                      minSize.y < 0 ? 100 : minSize.y));
    const auto spec = node.openGL;
    if (!spec)
      return;
#if UIUTILS_HAS_OPENGL
    const bool changed = !asked_ || versionMajor_ != spec->majorVersion ||
                         versionMinor_ != spec->minorVersion ||
                         revision_ != spec->contextRevision;
    if (changed) {
      asked_ = true;
      versionMajor_ = spec->majorVersion;
      versionMinor_ = spec->minorVersion;
      revision_ = spec->contextRevision;
      if (surface_) {
        surface_->shutdown();
        sizer_->Detach(surface_);
        surface_->Hide();
        surface_->Destroy();
        surface_ = nullptr;
      }
      if (fallback_) {
        sizer_->Detach(fallback_);
        fallback_->Destroy();
        fallback_ = nullptr;
      }
      auto attrs = displayAttributes();
      if (wxGLCanvas::IsDisplaySupported(attrs)) {
        surface_ = new ShaderSurface(this, attrs);
        sizer_->Add(surface_, 1, wxEXPAND);
      } else
        showFallback("OpenGL display attributes are not supported", *spec);
    }
    if (surface_)
      surface_->apply(spec, enabled);
#else
    if (!fallback_)
      showFallback("OpenGL support is disabled in this build", *spec);
#endif
    Enable(enabled);
    Layout();
  }

 private:
  void showFallback(const std::string& message, const OpenGLSpec& spec) {
    fallback_ = new wxStaticText(this, wxID_ANY, toWx(message));
    sizer_->Add(fallback_, 1, wxEXPAND | wxALL, 12);
    if (spec.onError)
      try {
        spec.onError(message);
      } catch (...) {}
  }
  wxBoxSizer* sizer_ = nullptr;
  wxStaticText* fallback_ = nullptr;
#if UIUTILS_HAS_OPENGL
  ShaderSurface* surface_ = nullptr;
  bool asked_ = false;
  int versionMajor_ = 0, versionMinor_ = 0;
  unsigned revision_ = 0;
#endif
};
