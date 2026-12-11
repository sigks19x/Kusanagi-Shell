// Settings > Appearance: palette, accent, font, shape and depth, and motion.

#include "core/deferred_call.h"
#include "core/timer_manager.h"
#include "cursor-shape-v1-client-protocol.h"
#include "render/animation/animation_manager.h"
#include "render/core/color.h"
#include "render/core/renderer.h"
#include "shell/kusanagi/kusanagi_ipc.h"
#include "shell/kusanagi/settings/sp_kit.h"
#include "shell/kusanagi/settings/sp_pages.h"
#include "shell/kusanagi/terminal_colors.h"
#include "system/process.h"
#include "ui/builders.h"
#include "ui/controls/box.h"
#include "ui/controls/image.h"
#include "ui/controls/label.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <ctime>
#include <filesystem>
#include <fstream>
#include <memory>
#include <sstream>

namespace kusanagi::sp {

  namespace {

    constexpr auto kPointer = WP_CURSOR_SHAPE_DEVICE_V1_SHAPE_POINTER;

    // Colours each palette card is drawn in.
    struct Pal {
      const char* id;
      const char* name;
      const char* bg;
      const char* text;
      const char* accent;
      const char* accent2;
      const char* ok;
      const char* danger;
    };
    constexpr std::array<Pal, 10> kPalettes{{
        {"wallpaper", "Wallpaper", nullptr, nullptr, nullptr, nullptr, nullptr, nullptr},
        {"catppuccin-mocha", "Mocha", "#1e1e2e", "#cdd6f4", "#cba6f7", "#f5c2e7", "#a6e3a1", "#f38ba8"},
        {"catppuccin-latte", "Latte", "#eff1f5", "#4c4f69", "#8839ef", "#ea76cb", "#40a02b", "#d20f39"},
        {"gruvbox", "Gruvbox", "#1d2021", "#ebdbb2", "#fabd2f", "#fe8019", "#b8bb26", "#fb4934"},
        {"nord", "Nord", "#2e3440", "#eceff4", "#88c0d0", "#81a1c1", "#a3be8c", "#bf616a"},
        {"rose-pine", "Rosé Pine", "#191724", "#e0def4", "#ebbcba", "#c4a7e7", "#9ccfd8", "#eb6f92"},
        {"tokyo-night", "Tokyo Night", "#1a1b26", "#c0caf5", "#7aa2f7", "#bb9af7", "#9ece6a", "#f7768e"},
        {"everforest", "Everforest", "#272e33", "#d3c6aa", "#a7c080", "#83c092", "#a7c080", "#e67e80"},
        {"kanagawa", "Kanagawa", "#1f1f28", "#dcd7ba", "#7e9cd8", "#957fb8", "#98bb6c", "#e82424"},
        {"mono", "Mono", "#0e0e0e", "#e6e6e6", "#e6e6e6", "#b0b0b0", "#8fd18f", "#ff5f5f"},
    }};

    ColorSpec hex(const char* h, const ColorSpec& fallback) {
      Color c;
      if (h != nullptr && tryParseHexColor(h, c)) return fixedColorSpec(c);
      return fallback;
    }

    std::string lower(std::string s) {
      for (auto& c : s) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
      return s;
    }

    std::string fixed1(double v) {
      char buf[32];
      std::snprintf(buf, sizeof(buf), "%.1f", v);
      return buf;
    }

    // Small card drawn in the palette's own colours.
    class PaletteCard : public Item {
    public:
      explicit PaletteCard(const Pal& pal) : m_pal(pal) {
        m_bg = static_cast<Box*>(addChild(ui::box({})));
        const std::array<std::pair<const char*, ColorSpec>, 4> dots{{
            {pal.accent, accent()}, {pal.accent2, accent2()}, {pal.ok, ok()}, {pal.danger, danger()}}};
        for (const auto& [h, role] : dots) {
          Box* d = static_cast<Box*>(addChild(ui::box({})));
          d->setFill(hex(h, role));
          d->setRadius(6.0F);
          d->setSize(12.0F, 12.0F);
          m_dots.push_back(d);
        }
        m_name = static_cast<Label*>(addChild(makeText(pal.name, 11.0F, false, hex(pal.text, textA()))));
        m_name->setMaxLines(1);
        setCursorShape(kPointer);
        setOnEnter([this](const PointerData&) { tweenScale(*this, 1.04F, 160, 1.70158F); });
        setOnLeave([this]() { tweenScale(*this, 1.0F, 160, 1.70158F); });
        setOnClick([this](const PointerData&) { set("look.palette", m_pal.id); });
        sync();
      }

      void sync() override {
        const bool on = get<std::string>("look.palette", "wallpaper") == m_pal.id;
        m_bg->setFill(hex(m_pal.bg, bgPanel()));
        m_bg->setBorder(on ? accent() : textA(0.12F), on ? 2.0F : 1.0F);
        if (on != m_on) {
          m_on = on;
          m_name->setFontWeight(on ? FontWeight::Bold : FontWeight::Normal);
          requestLayout();
        }
      }

      float place(Renderer& renderer, float /*width*/) override {
        setSize(112.0F, 58.0F);
        m_bg->setSize(112.0F, 58.0F);
        m_bg->setRadius(10.0F);
        for (std::size_t i = 0; i < m_dots.size(); ++i) m_dots[i]->setPosition(10.0F + static_cast<float>(i) * 16.0F, 10.0F);
        m_name->measure(renderer);
        m_name->setPosition(10.0F, 58.0F - 8.0F - m_name->height());
        return 58.0F;
      }

    private:
      const Pal& m_pal;
      Box* m_bg = nullptr;
      std::vector<Box*> m_dots;
      Label* m_name = nullptr;
      bool m_on = false;
    };

    struct Motion {
      const char* id;
      const char* name;
      const char* note;
      double speed;
      double bounce;
    };
    constexpr std::array<Motion, 7> kMotions{{
        {"instant", "Instant", "no animation at all", 0.0, 0.0},
        {"snappy", "Snappy", "quick, barely a spring", 0.6, 0.3},
        {"smooth", "Smooth", "the default", 1.0, 1.0},
        {"bouncy", "Bouncy", "springs that overshoot", 1.0, 1.8},
        {"playful", "Playful", "slower and very springy", 1.25, 2.0},
        {"gentle", "Gentle", "calm, soft landings", 1.4, 0.4},
        {"cinematic", "Cinematic", "long glides, no bounce", 1.8, 0.0},
    }};

    std::string currentMotion() {
      const double s = get<double>("look.animSpeed", 1.0);
      const double b = get<double>("look.bounce", 1.0);
      for (const auto& m : kMotions) {
        if (std::fabs(m.speed - s) < 0.01 && std::fabs(m.bounce - b) < 0.01) return m.id;
      }
      return "custom";
    }

    // Motion preset card. While hovered, a dot hops across with the preset's own timing.
    class MotionCard : public Item {
    public:
      explicit MotionCard(const Motion& m) : m_m(m) {
        m_bg = static_cast<Box*>(addChild(ui::box({})));
        m_track = static_cast<Box*>(addChild(ui::box({})));
        m_track->setFill(textA(0.05F));
        m_dot = static_cast<Box*>(m_track->addChild(ui::box({})));
        m_dot->setFill(accent());
        m_dot->setRadius(9.0F);
        m_dot->setSize(18.0F, 18.0F);
        m_dot->setPosition(4.0F, 4.0F);
        m_name = static_cast<Label*>(addChild(makeText(m.name, 12.0F, true)));
        m_note = static_cast<Label*>(addChild(makeText(m.note, 9.0F, false, dim())));
        m_note->setMaxLines(0);
        setCursorShape(kPointer);
        setOnEnter([this](const PointerData&) {
          restyle();
          const int interval = std::max(500, static_cast<int>(420.0 * m_m.speed + 380.0));
          hop();
          m_timer.startRepeating(std::chrono::milliseconds(interval), [this]() { hop(); });
        });
        setOnLeave([this]() {
          restyle();
          m_timer.stop();
        });
        setOnClick([this](const PointerData&) {
          write({{"look.animSpeed", m_m.speed}, {"look.bounce", m_m.bounce}});
        });
        sync();
      }

      void hop() {
        m_atEnd = !m_atEnd;
        const float to = m_atEnd ? m_track->width() - 18.0F - 4.0F : 4.0F;
        AnimationManager* anims = animationManager();
        if (m_m.speed <= 0.0 || anims == nullptr) {
          m_dot->setPosition(to, 4.0F);
          return;
        }
        anims->cancelForOwner(m_dot);
        const float from = m_dot->x();
        const auto overshoot = static_cast<float>(1.6 * m_m.bounce);
        // The preset's own duration, not scaled by the current speed setting.
        anims->animateTimer(
            0.0F, 1.0F, static_cast<float>(420.0 * m_m.speed), Easing::Linear,
            [this, from, to, overshoot](float t) { m_dot->setPosition(from + (to - from) * outBack(t, overshoot), 4.0F); },
            {}, m_dot
        );
        requestLayout(); // Started from a timer, so wake the window's frame loop.
      }

      void restyle() {
        m_bg->setFill(textA(hovered() ? 0.08F : 0.04F));
        m_bg->setBorder(m_on ? accent() : textA(0.07F), m_on ? 2.0F : 1.0F);
        m_name->setColor(m_on ? accent() : textA(1.0F));
      }

      void sync() override {
        m_on = currentMotion() == m_m.id;
        restyle();
      }

      float place(Renderer& renderer, float /*width*/) override {
        setSize(128.0F, 104.0F);
        m_bg->setSize(128.0F, 104.0F);
        m_bg->setRadius(12.0F);
        m_track->setPosition(12.0F, 14.0F);
        m_track->setSize(128.0F - 24.0F, 26.0F);
        m_track->setRadius(13.0F);
        if (!m_atEnd) m_dot->setPosition(4.0F, 4.0F);
        m_name->measure(renderer);
        m_name->setPosition(12.0F, 52.0F);
        m_note->setMaxWidth(128.0F - 24.0F);
        m_note->measure(renderer);
        m_note->setPosition(12.0F, 52.0F + m_name->height());
        return 104.0F;
      }

    private:
      const Motion& m_m;
      Box* m_bg = nullptr;
      Box* m_track = nullptr;
      Box* m_dot = nullptr;
      Label* m_name = nullptr;
      Label* m_note = nullptr;
      Timer m_timer;
      bool m_atEnd = false;
      bool m_on = false;
    };

    std::string wallpaperFile() {
      std::ifstream f(expandHome("~/.config/kusanagi/wallpaper"));
      std::stringstream ss;
      ss << f.rdbuf();
      std::string s = ss.str();
      s.erase(0, s.find_first_not_of(" \t\r\n"));
      s.erase(s.find_last_not_of(" \t\r\n") + 1);
      return s;
    }

    // The wallpaper with a small desktop drawn over it in the live palette: a bar, a control panel and a
    // notification. Every fill is a palette role, so it repaints the moment the colours change.
    class ThemePreview : public Item {
    public:
      ThemePreview() {
        m_frame = add<Box>();
        m_image = static_cast<Image*>(addChild(ui::image({.fit = ImageFit::Cover})));
        m_bar = add<Box>();
        for (int i = 0; i < 4; ++i) m_ws.push_back(add<Box>(*m_bar));
        m_clock = static_cast<Label*>(m_bar->addChild(makeText("", 9.0F, true)));
        m_panel = add<Box>();
        for (int i = 0; i < 4; ++i) m_tiles.push_back(add<Box>(*m_panel));
        m_track = add<Box>(*m_panel);
        m_fill = add<Box>(*m_track);
        m_note = add<Box>();
        m_noteAccent = add<Box>(*m_note);
        m_noteLine1 = add<Box>(*m_note);
        m_noteLine2 = add<Box>(*m_note);
        sync();
      }

      void sync() override {
        const std::string path = wallpaperFile();
        if (path != m_path) {
          m_path = path;
          m_loaded = false;
          requestLayout();
        }
        char buf[8];
        const std::time_t now = std::time(nullptr);
        std::strftime(buf, sizeof(buf), "%H:%M", std::localtime(&now));
        if (m_clock->setText(buf)) requestLayout();
      }

      float place(Renderer& renderer, float width) override {
        width = widthFor(width);
        const float w = width;
        const float h = std::round(std::min(w * 9.0F / 16.0F, 280.0F));
        const float r = cardRadius();
        m_frame->setSize(w, h);
        m_frame->setRadius(r + 1.0F);
        m_frame->setFill(textA(0.05F));
        m_frame->setBorder(outline(), 1.0F);
        m_image->setPosition(1.0F, 1.0F);
        m_image->setSize(w - 2.0F, h - 2.0F);
        m_image->setRadius(r);
        if (!m_loaded) {
          m_loaded = true;
          if (m_path.empty()) m_image->clear(renderer);
          else (void)m_image->setSourceFile(renderer, m_path, {.targetSize = static_cast<int>(w * 2.0F)});
        }
        const float s = w / 420.0F; // Everything below is laid out for a 420 px preview.
        const float barH = std::round(16.0F * s);
        m_bar->setPosition(1.0F, 1.0F);
        m_bar->setSize(w - 2.0F, barH);
        m_bar->setRadii(Radii(r, r, 0.0F, 0.0F));
        m_bar->setFill(bgPanel(0.88F));
        float x = std::round(8.0F * s);
        for (std::size_t i = 0; i < m_ws.size(); ++i) {
          const bool cur = i == 0;
          const float ww = std::round((cur ? 16.0F : 6.0F) * s);
          const float wh = std::round(6.0F * s);
          m_ws[i]->setPosition(x, std::round((barH - wh) / 2.0F));
          m_ws[i]->setSize(ww, wh);
          m_ws[i]->setRadius(wh / 2.0F);
          m_ws[i]->setFill(cur ? accent() : textA(0.35F));
          x += ww + std::round(4.0F * s);
        }
        m_clock->setFontSize(std::max(7.0F, 9.0F * s));
        m_clock->measure(renderer);
        m_clock->setPosition(std::round((w - m_clock->width()) / 2.0F), std::round((barH - m_clock->height()) / 2.0F));

        // Control panel dropping out of the clock.
        const float pw = std::round(150.0F * s);
        const float ph = std::round(92.0F * s);
        const float pad = std::round(8.0F * s);
        m_panel->setPosition(w - pw - std::round(10.0F * s), barH + std::round(8.0F * s));
        m_panel->setSize(pw, ph);
        m_panel->setRadius(r);
        m_panel->setFill(bgPanel(0.94F));
        m_panel->setBorder(outline(), 1.0F);
        const float tw = std::floor((pw - 2.0F * pad - pad) / 2.0F);
        const float th = std::round(24.0F * s);
        for (std::size_t i = 0; i < m_tiles.size(); ++i) {
          const float tx = pad + static_cast<float>(i % 2) * (tw + pad);
          const float ty = pad + static_cast<float>(i / 2) * (th + std::round(6.0F * s));
          m_tiles[i]->setPosition(tx, ty);
          m_tiles[i]->setSize(tw, th);
          m_tiles[i]->setRadius(std::max(2.0F, r - 2.0F));
          m_tiles[i]->setFill(i == 0 ? accent() : i == 3 ? colorSpecFromRole(ColorRole::SecondaryContainer)
                                                         : colorSpecFromRole(ColorRole::SurfaceContainerHigh));
        }
        const float trackY = pad + 2.0F * th + std::round(6.0F * s) + std::round(10.0F * s);
        m_track->setPosition(pad, trackY);
        m_track->setSize(pw - 2.0F * pad, std::round(6.0F * s));
        m_track->setRadius(3.0F * s);
        m_track->setFill(textA(0.12F));
        m_fill->setSize(std::round((pw - 2.0F * pad) * 0.62F), std::round(6.0F * s));
        m_fill->setRadius(3.0F * s);
        m_fill->setFill(accent());

        // A notification in the lower left.
        const float nw = std::round(140.0F * s);
        const float nh = std::round(36.0F * s);
        m_note->setPosition(std::round(10.0F * s), h - nh - std::round(10.0F * s));
        m_note->setSize(nw, nh);
        m_note->setRadius(r);
        m_note->setFill(bgPanel(0.94F));
        m_note->setBorder(outline(), 1.0F);
        m_noteAccent->setPosition(0.0F, 0.0F);
        m_noteAccent->setSize(std::max(2.0F, 3.0F * s), nh);
        m_noteAccent->setRadii(Radii(r, 0.0F, 0.0F, r));
        m_noteAccent->setFill(accent());
        m_noteLine1->setPosition(pad + 2.0F, std::round(9.0F * s));
        m_noteLine1->setSize(std::round(60.0F * s), std::round(5.0F * s));
        m_noteLine1->setRadius(2.0F);
        m_noteLine1->setFill(textA(0.85F));
        m_noteLine2->setPosition(pad + 2.0F, std::round(21.0F * s));
        m_noteLine2->setSize(std::round(100.0F * s), std::round(4.0F * s));
        m_noteLine2->setRadius(2.0F);
        m_noteLine2->setFill(dim());
        setSize(w, h);
        return h;
      }

    private:
      template <typename T> T* add() { return static_cast<T*>(addChild(ui::box({}))); }
      template <typename T> T* add(Node& parent) { return static_cast<T*>(parent.addChild(ui::box({}))); }

      Box* m_frame = nullptr;
      Image* m_image = nullptr;
      Box* m_bar = nullptr;
      std::vector<Box*> m_ws;
      Label* m_clock = nullptr;
      Box* m_panel = nullptr;
      std::vector<Box*> m_tiles;
      Box* m_track = nullptr;
      Box* m_fill = nullptr;
      Box* m_note = nullptr;
      Box* m_noteAccent = nullptr;
      Box* m_noteLine1 = nullptr;
      Box* m_noteLine2 = nullptr;
      std::string m_path = "\x01";
      bool m_loaded = false;
    };

    struct RoleSpec {
      ColorRole role;
      const char* name;
    };
    constexpr std::array<RoleSpec, 8> kShownRoles{{
        {ColorRole::Primary, "Accent"},
        {ColorRole::Secondary, "Secondary"},
        {ColorRole::Tertiary, "Tertiary"},
        {ColorRole::Error, "Error"},
        {ColorRole::Surface, "Background"},
        {ColorRole::SurfaceContainerHigh, "Raised"},
        {ColorRole::OutlineVariant, "Outline"},
        {ColorRole::OnSurface, "Text"},
    }};

    // The palette in use: the main roles as swatches with their names and hex values.
    class RoleStrip : public Item {
    public:
      RoleStrip() {
        for (const auto& r : kShownRoles) {
          Cell c;
          c.swatch = static_cast<Box*>(addChild(ui::box({})));
          c.swatch->setFill(colorSpecFromRole(r.role));
          c.name = static_cast<Label*>(addChild(makeText(r.name, 10.0F, true)));
          c.hex = static_cast<Label*>(addChild(makeText("", 9.0F, false, dim())));
          m_cells.push_back(c);
        }
        sync();
      }

      void sync() override {
        bool changed = false;
        for (std::size_t i = 0; i < m_cells.size(); ++i) {
          std::string h = formatRgbHex(colorForRole(kShownRoles[i].role));
          for (char& ch : h) ch = static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
          changed = m_cells[i].hex->setText(h) || changed;
        }
        if (changed) requestLayout();
      }

      float place(Renderer& renderer, float width) override {
        width = widthFor(width);
        const auto n = static_cast<float>(m_cells.size());
        const float gap = 8.0F;
        const float cw = std::floor((width - gap * (n - 1.0F)) / n);
        const float sh = 40.0F;
        float h = 0.0F;
        for (std::size_t i = 0; i < m_cells.size(); ++i) {
          auto& c = m_cells[i];
          const float x = static_cast<float>(i) * (cw + gap);
          c.swatch->setPosition(x, 0.0F);
          c.swatch->setSize(cw, sh);
          c.swatch->setRadius(cardRadius());
          c.swatch->setBorder(outline(), 1.0F);
          c.name->setMaxWidth(cw);
          c.name->measure(renderer);
          c.hex->measure(renderer);
          c.name->setPosition(x, sh + 6.0F);
          c.hex->setPosition(x, sh + 6.0F + c.name->height());
          h = std::max(h, sh + 6.0F + c.name->height() + c.hex->height());
        }
        setSize(width, h);
        return h;
      }

    private:
      struct Cell {
        Box* swatch = nullptr;
        Label* name = nullptr;
        Label* hex = nullptr;
      };
      std::vector<Cell> m_cells;
    };

    // The resolved palette as one string, to notice when it settles after a change.
    std::string paletteKey() {
      std::string k;
      for (const auto& r : kShownRoles) k += formatRgbHex(colorForRole(r.role));
      return k;
    }

  } // namespace

  void buildAppearance(Column& page) {
    // The wallpaper's colours are picked a moment after a change, so watch for the palette settling.
    page.add<Poll>(400, [last = std::make_shared<std::string>()]() {
      const std::string k = paletteKey();
      if (k != *last) {
        *last = k;
        refresh();
      }
    });

    auto* top = page.add<Grid>(2, 14.0F, 330.0F);
    {
      auto* g = top->add<Group>("Theme", "Colours for the whole desktop. Wallpaper picks them from your wallpaper, again on every change.", 0xf03d8);
      auto* flow = g->add<Flow>(8.0F);
      for (const auto& p : kPalettes) flow->add<PaletteCard>(p);
      g->add<Text>("Accent colour", TextOpts{.px = 11.0F, .bold = true, .color = dim(), .topPadding = 4.0F});
      auto* accents = g->add<Flow>(7.0F);
      static const std::array<const char*, 8> swatches{"#e8505b", "#f5a36b", "#e9c46a", "#7fcf8f",
                                                       "#5cc8d8", "#6c8cf5", "#b18cf2", "#a0a0a0"};
      for (const char* c : swatches) {
        const std::string col = c;
        accents->add<Swatch>([col]() { return hex(col.c_str(), accent()); },
                             [col]() { return lower(get<std::string>("look.accent", "")) == col; },
                             [col]() { set("look.accent", col); });
      }
      {
        auto control = std::make_unique<HRow>(8.0F);
        control->add<Chip>("From theme", 0xf03d8)
            ->onWhen([]() { return get<std::string>("look.accent", "").empty(); })
            ->onClick([]() { set("look.accent", ""); });
        control->addItem(std::make_unique<Field>(bind("look.accent"),
                                          FieldOpts{
                                              .width = 130.0F,
                                              .placeholder = "#rrggbb",
                                              .convert = [](const std::string& t) -> std::optional<json> {
                                                std::string v = t;
                                                v.erase(0, v.find_first_not_of(" \t"));
                                                v.erase(v.find_last_not_of(" \t") + 1);
                                                if (v.empty()) return json("");
                                                if (v.size() != 7 || v[0] != '#') return std::nullopt;
                                                for (std::size_t i = 1; i < 7; ++i) {
                                                  if (!std::isxdigit(static_cast<unsigned char>(v[i]))) return std::nullopt;
                                                }
                                                return json(lower(v));
                                              },
                                          }));
        g->add<Row>("Custom accent", "a #hex, or the theme's own", std::move(control));
      }
    }
    {
      auto* g = top->add<Group>("Preview", "", 0xf0e09);
      g->bindHint([]() {
        const std::string p = wallpaperFile();
        const auto slash = p.rfind('/');
        return p.empty() ? std::string("No wallpaper set") : (slash == std::string::npos ? p : p.substr(slash + 1));
      });
      g->add<ThemePreview>();
      g->add<Slider>(bind("look.radius"), SliderOpts{
                                              .icon = 0xf0830,
                                              .label = "Corner radius",
                                              .toUnit = [](const json& v) { return (v.get<float>() - 4.0F) / 24.0F; },
                                              .fromUnit = [](float u) { return json(std::lround(4.0F + u * 24.0F)); },
                                              .text = [](const json& v) { return std::to_string(std::lround(v.get<double>())) + "px"; },
                                              .step = 1.0F / 24.0F,
                                          });
      g->add<Slider>(bind("panel.opacity"), SliderOpts{
                                                .icon = 0xf050e,
                                                .label = "Surface opacity",
                                                .toUnit = [](const json& v) { return (v.get<float>() - 0.5F) / 0.5F; },
                                                .fromUnit = [](float u) { return json(std::round((0.5 + u * 0.5) * 100.0) / 100.0); },
                                                .text = [](const json& v) { return std::to_string(std::lround(v.get<double>() * 100.0)) + "%"; },
                                            });
      auto* row = g->add<HRow>(8.0F);
      row->add<Chip>("Change wallpaper", 0xf0e09)->onClick([]() { (void)ipc("panel-toggle wallpaper"); });
      row->add<Chip>("Wallpaper settings", 0xf0493)->onClick([]() {
        DeferredCall::callLater([]() { (void)ipc("kusanagi-settings page wallpaper"); });
      });
    }

    {
      auto* g = page.add<Group>("Palette in use", "", 0xf0e5d);
      g->bindHint([]() {
        const std::string p = get<std::string>("look.palette", "wallpaper");
        std::string from = p == "wallpaper" ? std::string("Picked from your wallpaper") : "The " + p + " theme";
        if (!get<std::string>("look.accent", "").empty()) from += ", with your accent pinned over it";
        return from + ". Tachikoma, your terminals and window borders use these same colours.";
      });
      g->add<RoleStrip>();
      g->add<Chip>("Pick again from the wallpaper", 0xf0450)
          ->onClick([]() { spawn({cliCommand(), "wallpaper", "restore"}); })
          ->showIf([]() { return get<std::string>("look.palette", "wallpaper") == "wallpaper"; });
    }

    {
      auto* g = page.add<Group>("Terminal colours",
                                "Your terminals take on the shell's colours and follow every change, open windows "
                                "included. Works with foot, kitty, Alacritty, Ghostty and WezTerm.",
                                0xf018d);
      const std::string found = terminalsFound();
      g->add<Row>("Match the shell",
                  found.empty() ? std::string("no supported terminal found")
                                : "found: " + found + (found.find("WezTerm") != std::string::npos
                                                           ? " (WezTerm: set color_scheme = \"Kusanagi\")"
                                                           : ""),
                  std::make_unique<Switch>(bind("terminal.colors")));
    }

    {
      auto* g = page.add<Group>("Other apps",
                                "Pick the apps that should wear your palette too. They're rethemed on every change, from the "
                                "wallpaper or a theme; untick one and Kusanagi puts it back the way it was.",
                                0xf0e5d);
      struct App {
        const char* id;
        const char* label;
        std::vector<const char*> found; // a command on $PATH, or a ~-relative folder
        const char* note;
      };
      static const std::vector<App> apps{
          {"gtk3,gtk4", "GTK apps (3, 4, libadwaita)", {"~/.config/gtk-3.0", "~/.config/gtk-4.0", "nautilus", "thunar"}, "reopen apps to see it"},
          {"qt", "Qt apps", {"qt5ct", "qt6ct"}, "pick \"kusanagi\" in qt5ct / qt6ct once"},
          {"kcolorscheme", "KDE apps", {"plasmashell", "dolphin", "kate"}, ""},
          {"firefox", "Firefox", {"firefox", "~/.mozilla/firefox"}, "applies when Firefox restarts"},
          {"librewolf", "LibreWolf", {"librewolf", "~/.librewolf"}, "applies when LibreWolf restarts"},
          {"vscode", "VS Code / VSCodium", {"code", "codium", "code-oss", "cursor", "~/.vscode", "~/.vscode-oss"},
           "pick Color Theme → Kusanagi once"},
          {"neovim", "Neovim", {"nvim"}, ":colorscheme kusanagi once"},
          {"helix", "Helix", {"hx", "helix"}, "theme = \"kusanagi\" in config.toml"},
          {"emacs", "Emacs", {"emacs"}, ""},
          {"btop", "btop", {"btop"}, ""},
          {"cava", "cava", {"cava"}, ""},
          {"starship", "Starship prompt", {"starship"}, ""},
          {"s9wm", "s9wm window borders", {"s9wm"}, ""},
      };
      const auto installed = [](const App& a) {
        for (const char* f : a.found) {
          if (f[0] == '~') {
            std::error_code ec;
            if (std::filesystem::exists(expandHome(f), ec)) return true;
          } else if (process::commandExists(f)) {
            return true;
          }
        }
        return false;
      };
      // An entry's id may name several templates ("gtk3,gtk4"): they go on and off together.
      const auto idsOf = [](const char* id) {
        std::vector<std::string> out;
        std::string cur;
        for (const char* c = id;; ++c) {
          if (*c == ',' || *c == '\0') {
            if (!cur.empty()) out.push_back(cur);
            cur.clear();
            if (*c == '\0') break;
          } else {
            cur += *c;
          }
        }
        return out;
      };
      const auto picked = [idsOf](const char* id) {
        const json a = value("apps");
        if (!a.is_array()) return false;
        return std::ranges::all_of(idsOf(id), [&](const std::string& one) {
          return std::ranges::any_of(a, [&](const json& v) { return v.is_string() && v.get<std::string>() == one; });
        });
      };
      const auto toggle = [picked, idsOf](const char* id) {
        json a = value("apps");
        if (!a.is_array()) a = json::array();
        const auto ids = idsOf(id);
        const bool on = picked(id);
        json kept = json::array();
        for (const auto& v : a) {
          if (!(v.is_string() && std::ranges::contains(ids, v.get<std::string>()))) kept.push_back(v);
        }
        if (!on) {
          for (const auto& one : ids) kept.push_back(one);
        }
        set("apps", kept);
      };
      auto* grid = g->add<Grid>(2, 10.0F, 260.0F);
      for (const App& a : apps) {
        const bool has = installed(a);
        std::string hint = has ? std::string(a.note) : std::string("not installed");
        auto sw = std::make_unique<Switch>(Binding{.get = [picked, id = a.id]() -> json { return picked(id); },
                                                   .set = [toggle, picked, id = a.id](const json& v) {
                                                     if (truthy(v) != picked(id)) toggle(id);
                                                   }});
        grid->add<Row>(a.label, hint, std::move(sw));
      }
    }

    {
      auto* g = page.add<Group>("Font", "For all of Kusanagi's text. Icons always come from the Nerd Font, so any font works.", 0xf0284);
      g->add<Text>("Nerd Fonts", TextOpts{.px = 11.0F, .bold = true, .color = dim()});
      auto* flow = g->add<Flow>(6.0F);
      static const std::array<const char*, 14> nerd{"JetBrainsMono", "Iosevka",    "CaskaydiaMono", "FiraCode", "ZedMono",
                                                    "Lilex",         "VictorMono", "SpaceMono",     "Mononoki", "BlexMono",
                                                    "UbuntuMono",    "0xProto",    "Ubuntu",        "UbuntuSans"};
      for (const char* n : nerd) {
        const std::string family = std::string(n) + " Nerd Font";
        flow->add<Chip>(n, 0, family)
            ->onWhen([family]() { return get<std::string>("look.font", "") == family; })
            ->onClick([family]() { set("look.font", family); })
            ->showIf([family]() {
              const auto* fonts = installedFonts();
              return fonts != nullptr && std::ranges::find(*fonts, family) != fonts->end();
            });
      }
      g->add<Text>("Every font", TextOpts{.px = 11.0F, .bold = true, .color = dim(), .topPadding = 6.0F});
      g->add<FontPicker>(bind("look.font"));
    }

    {
      auto* g = page.add<Group>("Size & readability", "Make the bar and popups bigger, every bit of text bigger, or the colours starker.",
                                0xf0349);
      auto pct = [](const json& v) { return std::to_string(std::lround(v.get<double>() * 100.0)) + "%"; };
      g->add<Slider>(bind("accessibility.uiScale"), SliderOpts{
                                                        .icon = 0xf0349,
                                                        .label = "Bar, popups & notifications",
                                                        .toUnit = [](const json& v) { return (v.get<float>() - 0.75F) / 1.25F; },
                                                        .fromUnit = [](float u) { return json(std::round((0.75 + u * 1.25) * 20.0) / 20.0); },
                                                        .text = pct,
                                                        .step = 0.05F / 1.25F,
                                                    });
      g->add<Slider>(bind("accessibility.fontScale"), SliderOpts{
                                                          .icon = 0xf0284,
                                                          .label = "All text",
                                                          .toUnit = [](const json& v) { return (v.get<float>() - 0.75F) / 1.25F; },
                                                          .fromUnit = [](float u) { return json(std::round((0.75 + u * 1.25) * 20.0) / 20.0); },
                                                          .text = pct,
                                                          .step = 0.05F / 1.25F,
                                                      });
      g->add<Row>("High contrast", "darker backgrounds, brighter text and outlines you can't miss",
                  std::make_unique<Switch>(bind("accessibility.highContrast")));
      g->add<Text>("Tab moves between controls, Enter or Space presses them, ← and → change sliders and choices, "
                   "Ctrl+F searches and Ctrl+Tab changes page.",
                   TextOpts{.px = 10.0F, .color = dim(), .wrap = true});
    }

    {
      auto* g = page.add<Group>("Outlines & depth");
      g->add<Row>("Outlines", "a hairline around panels, cards and popups", std::make_unique<Switch>(bind("look.borders")));
      g->add<Row>("Outlines in the accent colour", std::make_unique<Switch>(bind("look.borderAccent")));
      g->add<Slider>(bind("look.backdrop"), SliderOpts{
                                                .icon = 0xf050e,
                                                .label = "Backdrop",
                                                .toUnit = [](const json& v) { return v.get<float>() / 0.5F; },
                                                .fromUnit = [](float u) { return json(std::round(u * 0.5 * 100.0) / 100.0); },
                                                .text = [](const json& v) { return std::to_string(std::lround(v.get<double>() * 100.0)) + "%"; },
                                            });
      g->add<Text>("Backdrop = how much the screen dims behind the panel, launcher and pickers.",
                   TextOpts{.px = 10.0F, .color = dim(), .wrap = true});
      g->add<Row>("Shadows", "under the panel, launcher, popups and OSD", std::make_unique<Switch>(bind("look.shadows")));
    }

    {
      auto* g = page.add<Group>("Motion", "How everything moves. Hover a card to see it; fine-tune with the sliders below.", 0xf0e09);
      auto* flow = g->add<Flow>(8.0F);
      for (const auto& m : kMotions) flow->add<MotionCard>(m);
      g->add<Slider>(bind("look.animSpeed"), SliderOpts{
                                                 .icon = 0xf04c5,
                                                 .label = "Speed",
                                                 .toUnit = [](const json& v) { return v.get<float>() / 2.0F; },
                                                 .fromUnit = [](float u) { return json(std::round(u * 2.0 * 20.0) / 20.0); },
                                                 .text = [](const json& v) -> std::string {
                                                   const double s = v.get<double>();
                                                   if (s == 0.0) return "off";
                                                   return s <= 1.0 ? "×" + fixed1(1.0 / s) + " faster" : "×" + fixed1(s) + " slower";
                                                 },
                                                 .step = 0.05F,
                                             });
      g->add<Slider>(bind("look.bounce"), SliderOpts{
                                              .icon = 0xf0e09,
                                              .label = "Bounciness",
                                              .toUnit = [](const json& v) { return v.get<float>() / 2.0F; },
                                              .fromUnit = [](float u) { return json(std::round(u * 2.0 * 10.0) / 10.0); },
                                              .text = [](const json& v) -> std::string {
                                                const double b = v.get<double>();
                                                return b == 0.0 ? "none" : fixed1(b) + "×";
                                              },
                                              .step = 0.05F,
                                          });
      g->add<Row>("Instant open", "keep the launcher, panel, pickers and clipboard ready so they open on the very first frame",
                  std::make_unique<Switch>(bind("look.preload")));
    }

    page.add<Chip>("Reset appearance", 0xf0709)->onClick([]() {
      reset("look");
      set("panel.opacity", 0.95);
    });
  }

} // namespace kusanagi::sp
