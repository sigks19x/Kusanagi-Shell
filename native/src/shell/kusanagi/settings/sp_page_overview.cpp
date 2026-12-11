// Settings > Overview: the desktop at a glance. The current look (which preset it matches, the wallpaper
// and its colours), the compositor and what Kusanagi can do with it, the monitors as they are arranged,
// and shortcuts. Everything shown is read from the running system; nothing is a placeholder.

#include "compositors/compositor_platform.h"
#include "config/kusanagi_import.h"
#include "core/deferred_call.h"
#include "cursor-shape-v1-client-protocol.h"
#include "render/core/renderer.h"
#include "shell/control_center/control_center_services.h"
#include "shell/kusanagi/kusanagi_ipc.h"
#include "shell/kusanagi/kusanagi_style.h"
#include "shell/kusanagi/presets.h"
#include "shell/kusanagi/settings/sp_display_map.h"
#include "shell/kusanagi/settings/sp_kit.h"
#include "shell/kusanagi/settings/sp_pages.h"
#include "shell/kusanagi/wm_layout.h"
#include "ui/builders.h"

#include <cstdlib>
#include <filesystem>
#include "ui/controls/box.h"
#include "ui/controls/image.h"
#include "ui/controls/label.h"
#include "wayland/wayland_connection.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <fstream>
#include <functional>
#include <memory>
#include <sstream>

namespace kusanagi::sp {

  namespace {

    constexpr auto kPointerShape = WP_CURSOR_SHAPE_DEVICE_V1_SHAPE_POINTER;

    std::string readTrimmed(const std::string& path) {
      std::ifstream f(path);
      std::stringstream ss;
      ss << f.rdbuf();
      std::string s = ss.str();
      s.erase(0, s.find_first_not_of(" \t\r\n"));
      s.erase(s.find_last_not_of(" \t\r\n") + 1);
      return s;
    }

    std::string wallpaperPath() { return readTrimmed(expandHome("~/.config/kusanagi/wallpaper")); }

    std::string baseName(const std::string& path) {
      const auto slash = path.rfind('/');
      std::string n = slash == std::string::npos ? path : path.substr(slash + 1);
      if (const auto dot = n.rfind('.'); dot != std::string::npos && dot > 0) n.erase(dot);
      return n;
    }

    // The preset the current settings still match, as a json object, or null.
    nlohmann::json matchingPreset() {
      const auto& defs = presets::styleDefaults();
      for (const auto& p : presets::all()) {
        if (!p.is_object()) continue;
        bool all = true;
        int checked = 0;
        for (auto it = presets::lookKeys().begin(); it != presets::lookKeys().end() && all; ++it) {
          const std::string section = it.key();
          const bool has = p.contains(section) && p[section].is_object();
          for (const auto& kj : it.value()) {
            const std::string k = kj.get<std::string>();
            if (k == "modules") continue;
            nlohmann::json want;
            if (has && p[section].contains(k)) want = p[section][k];
            else if (defs.contains(section) && defs[section].contains(k)) want = defs[section][k];
            else continue;
            ++checked;
            if (value(section + "." + k) != want) {
              all = false;
              break;
            }
          }
        }
        if (all && checked > 0) return p;
      }
      return nullptr;
    }

    // Opens another Settings page after the click that asked for it has finished.
    void goTo(std::string id) {
      DeferredCall::callLater([id = std::move(id)]() { (void)ipc("kusanagi-settings page " + id); });
    }

    std::string paletteName() {
      const std::string p = get<std::string>("look.palette", "wallpaper");
      if (p == "wallpaper") return "from the wallpaper";
      std::string n = p;
      if (!n.empty()) n[0] = static_cast<char>(std::toupper(static_cast<unsigned char>(n[0])));
      return n + " palette";
    }

    // A clickable row of text with a trailing arrow: "Change look →".
    class LinkButton : public Item {
    public:
      LinkButton(std::string label, std::function<void()> fn, bool primary = false) : m_primary(primary), m_fn(std::move(fn)) {
        m_bg = static_cast<Box*>(addChild(ui::box({})));
        m_label = static_cast<Label*>(addChild(makeText(std::move(label), 11.0F, false)));
        m_arrow = static_cast<Label*>(addChild(makeIcon(0xf0054, 13.0F)));
        setCursorShape(kPointerShape);
        setOnEnter([this](const PointerData&) { restyle(); });
        setOnLeave([this]() { restyle(); });
        setOnClick([this](const PointerData&) {
          if (m_fn) m_fn();
        });
        restyle();
      }
      float place(Renderer& renderer, float /*width*/) override {
        m_label->measure(renderer);
        m_arrow->measure(renderer);
        const float h = 30.0F;
        const float w = 14.0F + m_label->width() + 8.0F + m_arrow->width() + 12.0F;
        m_bg->setSize(w, h);
        m_bg->setRadius(cardRadius());
        m_label->setPosition(14.0F, std::round((h - m_label->height()) / 2.0F));
        m_arrow->setPosition(14.0F + m_label->width() + 8.0F, std::round((h - m_arrow->height()) / 2.0F));
        setSize(w, h);
        return h;
      }

    private:
      void restyle() {
        const bool hov = hovered();
        const ColorSpec line = m_primary ? accent(hov ? 1.0F : 0.85F) : outline();
        m_bg->setFill(m_primary ? accent(hov ? 0.16F : 0.06F) : textA(hov ? 0.07F : 0.03F));
        m_bg->setBorder(hov && !m_primary ? textA(0.25F) : line, 1.0F);
        const ColorSpec fg = m_primary ? accent() : textA(hov ? 1.0F : 0.85F);
        m_label->setColor(fg);
        m_arrow->setColor(fg);
      }
      bool m_primary;
      std::function<void()> m_fn;
      Box* m_bg = nullptr;
      Label* m_label = nullptr;
      Label* m_arrow = nullptr;
    };

    // Wallpaper thumbnail with the look's name, what it's made of and a palette strip.
    class LookSummary : public Item {
    public:
      LookSummary() {
        m_frame = static_cast<Box*>(addChild(ui::box({})));
        m_image = static_cast<Image*>(addChild(ui::image({.fit = ImageFit::Cover})));
        m_name = static_cast<Label*>(addChild(makeText("", 16.0F, true)));
        m_name->setMaxLines(1);
        m_name->setEllipsize(TextEllipsize::End);
        m_detail = static_cast<Label*>(addChild(makeText("", 11.0F, false, dim())));
        m_detail->setMaxLines(3);
        for (ColorRole r : {ColorRole::Primary, ColorRole::Secondary, ColorRole::Tertiary, ColorRole::Error,
                            ColorRole::SurfaceContainerHighest, ColorRole::OnSurface}) {
          auto* b = static_cast<Box*>(addChild(ui::box({})));
          b->setFill(colorSpecFromRole(r));
          b->setBorder(outline(), 1.0F);
          m_swatches.push_back(b);
        }
        m_change = static_cast<LinkButton*>(addChild(std::make_unique<LinkButton>("Change look", []() { goTo("presets"); }, true)));
        sync();
      }

      void sync() override {
        const std::string path = wallpaperPath();
        if (path != m_path) {
          m_path = path;
          m_loaded = false;
        }
        const nlohmann::json p = matchingPreset();
        const std::string name = p.is_null() ? std::string("Custom look") : p.value("name", std::string("Preset"));
        std::string detail;
        if (!p.is_null() && p.contains("note") && p["note"].is_string() && !p["note"].get<std::string>().empty()) {
          detail = p["note"].get<std::string>() + "\n";
        } else if (p.is_null()) {
          detail = "Your own mix — no preset matches it exactly.\n";
        }
        detail += "Colours " + paletteName() + " · " + get<std::string>("look.font", "JetBrainsMono Nerd Font");
        if (!m_path.empty()) detail += "\nWallpaper: " + baseName(m_path);
        bool changed = m_name->setText(name);
        changed = m_detail->setText(detail) || changed;
        if (changed) requestLayout();
      }

      float place(Renderer& renderer, float width) override {
        width = widthFor(width);
        const float thumbW = std::clamp(std::round(width * 0.42F), 120.0F, 220.0F);
        const float thumbH = std::round(thumbW * 9.0F / 16.0F);
        m_frame->setSize(thumbW + 2.0F, thumbH + 2.0F);
        m_frame->setRadius(cardRadius() + 1.0F);
        m_frame->setFill(textA(0.05F));
        m_frame->setBorder(outline(), 1.0F);
        m_image->setPosition(1.0F, 1.0F);
        m_image->setSize(thumbW, thumbH);
        m_image->setRadius(cardRadius());
        if (!m_loaded) {
          m_loaded = true;
          if (m_path.empty()) m_image->clear(renderer);
          else (void)m_image->setSourceFile(renderer, m_path, {.targetSize = static_cast<int>(thumbW * 2.0F)});
        }
        const float x = thumbW + 2.0F + 18.0F;
        const float textW = std::max(1.0F, width - x);
        m_name->setMaxWidth(textW);
        m_name->measure(renderer);
        m_detail->setMaxWidth(textW);
        m_detail->measure(renderer);
        m_name->setPosition(x, 2.0F);
        m_detail->setPosition(x, 2.0F + m_name->height() + 4.0F);
        float y = m_detail->y() + m_detail->height() + 10.0F;
        const float sw = 18.0F;
        for (std::size_t i = 0; i < m_swatches.size(); ++i) {
          m_swatches[i]->setSize(sw, sw);
          m_swatches[i]->setRadius(std::max(2.0F, cardRadius() - 2.0F));
          m_swatches[i]->setPosition(x + static_cast<float>(i) * (sw + 5.0F), y);
        }
        y += sw + 12.0F;
        const float bh = m_change->place(renderer, textW);
        m_change->setPosition(x, y);
        const float h = std::max(thumbH + 2.0F, y + bh);
        setSize(width, h);
        return h;
      }

    private:
      Box* m_frame = nullptr;
      Image* m_image = nullptr;
      Label* m_name = nullptr;
      Label* m_detail = nullptr;
      std::vector<Box*> m_swatches;
      LinkButton* m_change = nullptr;
      std::string m_path = "\x01";
      bool m_loaded = false;
    };

    struct Live {
      std::vector<wm::Monitor> monitors; // From the compositor; empty until it answers (or when it can't).
      bool monitorsAsked = false;
      std::string version;               // The compositor's --version, once known.
    };

    std::vector<wm::Monitor> monitorsOf(const Live& s) {
      if (!s.monitors.empty()) return s.monitors;
      std::vector<wm::Monitor> out;
      if (CompositorPlatform* p = services().platform) {
        for (const auto& o : p->outputs()) {
          out.push_back(wm::Monitor{o.connectorName, o.logicalWidth, o.logicalHeight, 0.0, o.configuredScale(), o.logicalX, o.logicalY});
        }
      }
      return out;
    }



    // A square-ish shortcut: icon, title and a dim second line.
    class QuickLink : public Item {
    public:
      QuickLink(char32_t icon, std::string title, std::string sub, std::function<void()> fn) : m_fn(std::move(fn)) {
        m_bg = static_cast<Box*>(addChild(ui::box({})));
        m_icon = static_cast<Label*>(addChild(makeIcon(icon, 18.0F, dim())));
        m_title = static_cast<Label*>(addChild(makeText(std::move(title), 12.0F, true)));
        m_title->setMaxLines(1);
        m_title->setEllipsize(TextEllipsize::End);
        m_sub = static_cast<Label*>(addChild(makeText(std::move(sub), 10.0F, false, dim())));
        m_sub->setMaxLines(1);
        m_sub->setEllipsize(TextEllipsize::End);
        setCursorShape(kPointerShape);
        setOnEnter([this](const PointerData&) { restyle(); });
        setOnLeave([this]() { restyle(); });
        setOnClick([this](const PointerData&) {
          if (m_fn) m_fn();
        });
        restyle();
      }
      float place(Renderer& renderer, float width) override {
        width = widthFor(width);
        const float h = 58.0F;
        m_bg->setSize(width, h);
        m_bg->setRadius(cardRadius());
        m_icon->measure(renderer);
        const float tx = 14.0F + 22.0F + 10.0F;
        m_title->setMaxWidth(std::max(1.0F, width - tx - 10.0F));
        m_sub->setMaxWidth(std::max(1.0F, width - tx - 10.0F));
        m_title->measure(renderer);
        m_sub->measure(renderer);
        m_icon->setPosition(14.0F + std::round((22.0F - m_icon->width()) / 2.0F), std::round((h - m_icon->height()) / 2.0F));
        const float colH = m_title->height() + 1.0F + m_sub->height();
        const float cy = std::round((h - colH) / 2.0F);
        m_title->setPosition(tx, cy);
        m_sub->setPosition(tx, cy + m_title->height() + 1.0F);
        setSize(width, h);
        return h;
      }

    private:
      void restyle() {
        const bool hov = hovered();
        m_bg->setFill(textA(hov ? 0.07F : 0.035F));
        m_bg->setBorder(hov ? accent(0.7F) : outline(), 1.0F);
        m_icon->setColor(hov ? accent() : dim());
      }
      std::function<void()> m_fn;
      Box* m_bg = nullptr;
      Label* m_icon = nullptr;
      Label* m_title = nullptr;
      Label* m_sub = nullptr;
    };

    // "Label            value" on one line.
    class Fact : public Item {
    public:
      Fact(std::string key, std::function<std::string()> value, std::function<ColorSpec()> color = {})
          : m_value(std::move(value)), m_color(std::move(color)) {
        m_k = static_cast<Label*>(addChild(makeText(std::move(key), 11.0F, false, dim())));
        m_v = static_cast<Label*>(addChild(makeText("", 11.0F, false)));
        m_v->setMaxLines(1);
        m_v->setEllipsize(TextEllipsize::Middle);
        m_v->setTextAlign(TextAlign::End);
        sync();
      }
      void sync() override {
        if (m_v->setText(m_value())) requestLayout();
        if (m_color) m_v->setColor(m_color());
      }
      float place(Renderer& renderer, float width) override {
        width = widthFor(width);
        m_k->measure(renderer);
        m_v->setMaxWidth(std::max(1.0F, width - m_k->width() - 16.0F));
        m_v->measure(renderer);
        const float h = std::max(m_k->height(), m_v->height());
        m_k->setPosition(0.0F, 0.0F);
        m_v->setPosition(width - m_v->width(), 0.0F);
        setSize(width, h);
        return h;
      }

    private:
      std::function<std::string()> m_value;
      std::function<ColorSpec()> m_color;
      Label* m_k = nullptr;
      Label* m_v = nullptr;
    };

  } // namespace

  std::string currentLookName() {
    static std::size_t lastKey = 0;
    static std::string lastName;
    const std::size_t key = std::hash<std::string>{}(kusanagi::settings().dump());
    if (key != lastKey || lastName.empty()) {
      lastKey = key;
      const nlohmann::json p = matchingPreset();
      lastName = p.is_null() ? std::string("Custom look") : p.value("name", std::string("Preset"));
    }
    return lastName;
  }

  void buildOverview(Column& page) {
    // Problems first: a settings.json that doesn't parse, and safe mode.
    {
      auto* g = page.add<Group>("settings.json has a mistake", "", 0xf0026);
      g->bindHint([]() {
        return "Kusanagi is running on your last settings that worked until it's fixed. " + config::settingsProblem();
      });
      g->showIf([]() { return !config::settingsProblem().empty(); });
      auto* row = g->add<Flow>(8.0F);
      row->add<Chip>("Open settings.json", 0xf03eb)->onClick([]() { spawn({"xdg-open", expandHome("~/.config/kusanagi/settings.json")}); });
      row->add<Chip>("Put back the last good one", 0xf0450)->onClick([]() {
        const std::string p = expandHome("~/.config/kusanagi/settings.json");
        std::error_code ec;
        std::filesystem::copy_file(p, p + ".broken", std::filesystem::copy_options::overwrite_existing, ec);
        std::filesystem::copy_file(p + ".last-good", p, std::filesystem::copy_options::overwrite_existing, ec);
        refresh();
      });
    }
    if (const char* safe = std::getenv("KUSANAGI_SAFE_MODE"); safe != nullptr && *safe != '\0' && *safe != '0') {
      auto* g = page.add<Group>("Safe mode",
                                "Kusanagi crashed three times in a minute, so scripts and plugins are off and the bar is the "
                                "plain one. Undo whatever changed last (a script, a plugin, settings.json), then restart.",
                                0xf0026);
      auto* row = g->add<Flow>(8.0F);
      row->add<Chip>("Restart normally", 0xf0450)->onClick([]() { spawn({"sh", "-c", "sleep 0.3; " + cliCommand() + " restart"}); });
      row->add<Chip>("Show the log", 0xf0219)->onClick([]() { spawn({"xdg-open", expandHome("~/.cache/kusanagi/kusanagi-shell.log")}); });
    }

    auto live = std::make_shared<Live>();
    std::weak_ptr<Live> weak = live;
    if (const auto cmd = wm::monitorsCommand(); !cmd.empty()) {
      run(cmd, [weak](const std::string& out, int) {
        if (auto s = weak.lock()) {
          s->monitors = wm::parseMonitors(out);
          refresh();
        }
      });
    }
    run({"sh", "-c", compositorVersionCommand()}, [weak](const std::string& out, int) {
      if (auto s = weak.lock()) {
        s->version = out.substr(0, out.find('\n'));
        refresh();
      }
    });
    // Monitors come and go on their own.
    page.add<Poll>(2000, [weak]() {
      if (auto s = weak.lock(); s && !wm::monitorsCommand().empty()) {
        run(wm::monitorsCommand(), [weak](const std::string& out, int) {
          if (auto s2 = weak.lock()) {
            auto m = wm::parseMonitors(out);
            if (m.size() != s2->monitors.size()) {
              s2->monitors = std::move(m);
              refresh();
            }
          }
        });
      }
    });

    auto* top = page.add<Grid>(2, 14.0F, 300.0F);
    {
      auto* g = top->add<Group>("Current look", "", 0xf03d8);
      g->add<LookSummary>();
    }
    {
      auto* g = top->add<Group>("Compositor", "", 0xf05b4);
      g->add<Text>("", TextOpts{.px = 16.0F, .bold = true})->bindText([]() { return wm::name(); });
      g->add<Fact>("Status", []() { return wm::kind() == wm::Kind::Other ? std::string("● Not recognised") : std::string("● Connected"); },
                   []() { return wm::kind() == wm::Kind::Other ? dim() : ok(); });
      g->add<Fact>("Version", [live]() { return live->version.empty() ? std::string("…") : live->version; });
      g->add<Fact>("Gaps & borders", []() { return wm::canSetLayout() ? std::string("from Settings") : std::string("in its own config"); });
      g->add<Fact>("Window border colours", []() {
        return wm::kind() == wm::Kind::Mango ? std::string("follow the palette") : std::string("set in its own config");
      });
      auto* row = g->add<HRow>(8.0F);
      row->add<LinkButton>("Display settings", []() { goTo("display"); });
      row->add<LinkButton>("Open config", []() { spawn({"xdg-open", wm::configFile()}); })->showIf([]() {
        return !wm::configFile().empty();
      });
    }

    {
      auto* g = page.add<Group>("Connected displays", "", 0xf0379);
      g->bindHint([live]() {
        const auto ms = monitorsOf(*live);
        if (ms.empty()) return std::string("No monitors reported yet.");
        std::string s = std::to_string(ms.size()) + (ms.size() == 1 ? " display" : " displays");
        std::string modes;
        for (const auto& m : ms) {
          if (!modes.empty()) modes += "  +  ";
          modes += std::to_string(m.w) + "×" + std::to_string(m.h);
          if (const auto hz = hzText(m.hz); !hz.empty()) modes += " " + hz;
        }
        return s + " · " + modes;
      });
      g->add<DisplayMap>([live]() { return monitorsOf(*live); });
      g->add<LinkButton>("Configure displays", []() { goTo("display"); });
    }

    {
      auto* g = page.add<Group>("Quick links", "", 0xf0241);
      auto* grid = g->add<Grid>(4, 10.0F, 150.0F);
      grid->add<QuickLink>(0xf0493, "Edit settings", "settings.json", []() {
        spawn({"xdg-open", expandHome("~/.config/kusanagi/settings.json")});
      });
      grid->add<QuickLink>(0xf0552, "Import a look", "Presets", []() { goTo("presets"); });
      grid->add<QuickLink>(0xf00ba, "User guide", "Online docs", []() {
        spawn({"xdg-open", "https://github.com/ks19x/Kusanagi-Shell/tree/main/docs"});
      });
      grid->add<QuickLink>(0xf02fd, "About Kusanagi", "Version & system", []() { goTo("about"); });
    }
  }

} // namespace kusanagi::sp
