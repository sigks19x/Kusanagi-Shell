// Scripts: your own bar widgets, menus and whole bars, written in Luau (~/.config/kusanagi/modules).
// Make one from a template, copy an example, put a widget on the bar or a script in place of the bar,
// and see at a glance which one is failing and why.

#include "core/files/resource_paths.h"
#include "shell/kusanagi/settings/sp_kit.h"
#include "shell/kusanagi/settings/sp_page_bar.h"
#include "shell/kusanagi/settings/sp_pages.h"

#include <algorithm>
#include <filesystem>
#include <fstream>
#include <map>
#include <memory>
#include <sstream>

namespace kusanagi::sp {
  namespace {

    namespace fs = std::filesystem;

    fs::path modulesDir() {
      const char* xdg = std::getenv("XDG_CONFIG_HOME");
      const fs::path base = xdg != nullptr && *xdg != '\0' ? fs::path(xdg) : fs::path(expandHome("~/.config"));
      return base / "kusanagi" / "modules";
    }

    std::string readText(const fs::path& p) {
      std::ifstream f(p);
      std::stringstream ss;
      ss << f.rdbuf();
      return ss.str();
    }

    bool writeText(const fs::path& p, const std::string& text) {
      std::error_code ec;
      fs::create_directories(p.parent_path(), ec);
      std::ofstream f(p);
      f << text;
      return static_cast<bool>(f);
    }

    // The first plain comment line: what the script is.
    std::string aboutOf(const fs::path& p) {
      std::ifstream f(p);
      std::string line;
      while (std::getline(f, line)) {
        if (line.starts_with("--!") || line.empty()) continue;
        if (line.starts_with("--")) {
          line.erase(0, 2);
          while (!line.empty() && line.front() == ' ') line.erase(0, 1);
          return line;
        }
        break;
      }
      return {};
    }

    // `--! bar` marks a script meant to be a whole bar; it loads as a widget.
    bool isWholeBar(const fs::path& p) {
      std::ifstream f(p);
      std::string line;
      while (std::getline(f, line)) {
        if (!line.starts_with("--")) return false;
        if (line.starts_with("--!")) {
          std::string w = line.substr(3);
          w.erase(0, w.find_first_not_of(' '));
          w.erase(w.find_last_not_of(" \r") + 1);
          if (w == "bar") return true;
        }
      }
      return false;
    }

    // luau-lsp reads these for autocomplete in VS Code, Neovim, Zed and Helix.
    void setUpEditor() {
      const fs::path dir = modulesDir();
      std::error_code ec;
      fs::create_directories(dir / ".kusanagi", ec);
      fs::copy_file(paths::assetPath("scripts/kusanagi.d.luau"), dir / ".kusanagi" / "kusanagi.d.luau",
                    fs::copy_options::overwrite_existing, ec);
      if (!fs::exists(dir / ".luaurc")) writeText(dir / ".luaurc", "{\n  \"languageMode\": \"nonstrict\",\n  \"lint\": { \"*\": true }\n}\n");
      if (!fs::exists(dir / ".vscode" / "settings.json")) {
        writeText(dir / ".vscode" / "settings.json",
                  "{\n  \"luau-lsp.types.definitionFiles\": [\".kusanagi/kusanagi.d.luau\"],\n"
                  "  \"luau-lsp.types.roblox\": false,\n  \"luau-lsp.platform.type\": \"standard\",\n"
                  "  \"luau-lsp.sourcemap.enabled\": false,\n  \"files.associations\": { \"*.luau\": \"luau\" }\n}\n");
      }
    }

    // ---------------------------------------------------------------- the bar

    json currentBars() {
      const json b = value("bars");
      return b.is_array() && !b.empty() ? b : legacyBars();
    }

    bool isScriptEntry(const json& e, const std::string& name) {
      return e.is_object() && e.value("type", "") == "script" && e.value("name", "") == name;
    }

    bool onBar(const std::string& name) {
      const json b = value("bars");
      if (!b.is_array()) return false;
      for (const auto& bar : b) {
        for (const char* s : {"start", "center", "end"}) {
          if (!bar.contains(s) || !bar[s].is_array()) continue;
          for (const auto& e : bar[s]) {
            if (isScriptEntry(e, name)) return true;
          }
        }
      }
      return false;
    }

    // Adds the widget to the end of the first bar, or takes it off every bar. The classic bar becomes a layout.
    void setOnBar(const std::string& name, bool on) {
      json bars = currentBars();
      for (auto& bar : bars) {
        for (const char* s : {"start", "center", "end"}) {
          if (!bar.contains(s) || !bar[s].is_array()) continue;
          json kept = json::array();
          for (const auto& e : bar[s]) {
            if (!isScriptEntry(e, name)) kept.push_back(e);
          }
          bar[s] = std::move(kept);
        }
      }
      if (on && !bars.empty() && !bars[0].contains("script")) {
        if (!bars[0].contains("end") || !bars[0]["end"].is_array()) bars[0]["end"] = json::array();
        bars[0]["end"].insert(bars[0]["end"].begin(), json{{"type", "script"}, {"name", name}});
      }
      set("bars", bars);
    }

    bool isTheBar(const std::string& name) {
      const json b = value("bars");
      if (!b.is_array()) return false;
      return std::ranges::any_of(b, [&](const json& bar) { return bar.is_object() && bar.value("script", "") == name; });
    }

    // Puts the script in place of the first bar (same edge and height); the bar it replaced comes back after.
    void setTheBar(const std::string& name, bool on) {
      if (on) {
        const json before = currentBars();
        json first = before.empty() ? json::object() : before[0];
        json bar = {{"position", first.value("position", "top")}, {"size", first.value("size", 34)}, {"script", name}};
        if (first.contains("screen")) bar["screen"] = first["screen"];
        json bars = before;
        if (bars.empty()) bars.push_back(bar);
        else bars[0] = bar;
        write({{"bars", bars}, {"scriptBarBefore", before}});
      } else {
        const json before = value("scriptBarBefore");
        write({{"bars", before.is_array() ? before : json::array()}, {"scriptBarBefore", nullptr}});
      }
    }

    // ---------------------------------------------------------------- page state

    struct Script {
      std::string name, kind, path, error, about;
      bool wholeBar = false;
    };
    struct State {
      std::vector<Script> scripts;
      std::string status; // after Create / Add example
      std::string newName;
      std::string newKind = "widget";
      std::map<std::string, bool> confirmDelete;
    };

    void reload(State& st) {
      std::vector<Script> out;
      try {
        const json j = json::parse(ipc("scripts-status"));
        for (const auto& e : j) {
          Script s{.name = e.value("name", ""), .kind = e.value("kind", ""), .path = e.value("path", ""), .error = e.value("error", "")};
          s.about = aboutOf(s.path);
          s.wholeBar = isWholeBar(s.path);
          out.push_back(std::move(s));
        }
      } catch (...) {
      }
      std::ranges::sort(out, {}, &Script::name);
      st.scripts = std::move(out);
    }

    const Script* find(const State& st, const std::string& name) {
      for (const auto& s : st.scripts) {
        if (s.name == name) return &s;
      }
      return nullptr;
    }

    std::string kindLabel(const Script& s) {
      if (s.kind.empty()) return "not loaded";
      if (s.wholeBar) return "whole bar";
      if (s.kind == "widget") return "bar widget";
      return s.kind;
    }

    void openFile(const std::string& path) { spawn({"xdg-open", path}); }

    std::unique_ptr<Item> scriptCard(const std::shared_ptr<State>& st, const std::string& name) {
      auto col = std::make_unique<Column>(6.0F);
      auto* head = col->add<HRow>(10.0F);
      head->add<Text>(name, TextOpts{.px = 13.0F, .bold = true});
      head->add<Text>("", TextOpts{.px = 11.0F, .color = dim()})->bindText([st, name]() {
        const Script* s = find(*st, name);
        return s != nullptr ? kindLabel(*s) : std::string();
      });
      col->add<Text>("", TextOpts{.px = 11.0F, .color = dim(), .wrap = true})
          ->bindText([st, name]() {
            const Script* s = find(*st, name);
            if (s == nullptr) return std::string();
            return s->error.empty() ? s->about : "⚠  " + s->error;
          })
          ->bindColor([st, name]() {
            const Script* s = find(*st, name);
            return s != nullptr && !s->error.empty() ? danger() : dim();
          });

      auto* actions = col->add<Flow>(6.0F);
      actions->add<Chip>("Edit", 0xf03eb)->onClick([st, name]() {
        if (const Script* s = find(*st, name)) openFile(s->path);
      });
      actions->add<Chip>("", 0xf04e9)
          ->labelFrom([name]() { return onBar(name) ? std::string("Take off the bar") : std::string("Add to bar"); })
          ->onWhen([name]() { return onBar(name); })
          ->onClick([name]() { setOnBar(name, !onBar(name)); })
          ->showIf([st, name]() {
            const Script* s = find(*st, name);
            return s != nullptr && s->kind == "widget" && !s->wholeBar;
          });
      actions->add<Chip>("", 0xf04e9)
          ->labelFrom([name]() { return isTheBar(name) ? std::string("Put my old bar back") : std::string("Use as my bar"); })
          ->onWhen([name]() { return isTheBar(name); })
          ->onClick([name]() { setTheBar(name, !isTheBar(name)); })
          ->showIf([st, name]() {
            const Script* s = find(*st, name);
            return s != nullptr && s->wholeBar;
          });
      actions->add<Chip>("Open", 0xf03cc)
          ->onClick([name]() { (void)ipc("panel-toggle user/" + name + ":main"); })
          ->showIf([st, name]() {
            const Script* s = find(*st, name);
            return s != nullptr && s->kind == "menu";
          });
      actions->add<Chip>("", 0xf01b4)
          ->labelFrom([st, name]() { return st->confirmDelete[name] ? std::string("Click again to delete") : std::string("Delete"); })
          ->onClick([st, name]() {
            if (!st->confirmDelete[name]) {
              st->confirmDelete[name] = true;
              refresh();
              return;
            }
            st->confirmDelete.erase(name);
            const Script* s = find(*st, name);
            if (s == nullptr) return;
            const std::string path = s->path;
            if (onBar(name)) setOnBar(name, false);
            if (isTheBar(name)) setTheBar(name, false);
            // To the trash when there is one, so a slip can be undone.
            run({"gio", "trash", path}, [st, path](const std::string&, int code) {
              if (code != 0) {
                std::error_code ec;
                fs::rename(path, path + ".deleted", ec);
              }
              reload(*st);
              refresh();
            });
          });
      return col;
    }

    std::vector<fs::path> examples() {
      std::vector<fs::path> out;
      std::error_code ec;
      for (const auto& e : fs::directory_iterator(paths::assetPath("scripts/examples"), ec)) {
        if (e.path().extension() == ".luau") out.push_back(e.path());
      }
      std::ranges::sort(out);
      return out;
    }

  } // namespace

  void buildScripts(Column& page) {
    auto st = std::make_shared<State>();
    page.add<Poll>(1500, [st]() {
      reload(*st);
      refresh();
    });

    // ---- make one
    {
      auto* g = page.add<Group>("Write your own",
                                "Bar widgets, menus or a whole bar in Luau: one file each, reloaded every time you save. "
                                "Anything the shell can draw, a script can draw.",
                                0xf0169);
      auto* row = g->add<Flow>(10.0F);
      row->add<Field>(std::nullopt, FieldOpts{.width = 220.0F,
                                              .placeholder = "name, e.g. weather",
                                              .applyOnEdit = true,
                                              .onEdited = [st](const std::string& t) { st->newName = t; }});
      row->add<Segmented>(Binding{.get = [st]() -> json { return st->newKind; },
                                  .set = [st](const json& v) { st->newKind = v.get<std::string>(); }},
                          std::vector<Option>{{"Widget", "widget", 0xf04e9}, {"Menu", "menu", 0xf035c}, {"Whole bar", "bar", 0xf056e}},
                          300.0F);
      row->add<Chip>("Create", 0xf0415)->onClick([st]() {
        std::string name = st->newName;
        name.erase(0, name.find_first_not_of(' '));
        name.erase(name.find_last_not_of(' ') + 1);
        const bool valid = !name.empty() && name.front() != '-'
                           && std::ranges::all_of(name, [](char c) { return (c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '-' || c == '_'; });
        if (!valid) {
          st->status = "A name is lowercase letters, digits, - and _ (weather, my-bar).";
          refresh();
          return;
        }
        const fs::path file = modulesDir() / (name + ".luau");
        if (fs::exists(file)) {
          st->status = name + " already exists.";
          refresh();
          return;
        }
        std::string text = readText(paths::assetPath("scripts/templates/" + st->newKind + ".luau"));
        for (std::size_t at = text.find("NAME"); at != std::string::npos; at = text.find("NAME", at + name.size())) {
          text.replace(at, 4, name);
        }
        if (text.empty() || !writeText(file, text)) {
          st->status = "Couldn't write " + file.string() + ".";
          refresh();
          return;
        }
        setUpEditor();
        if (st->newKind == "widget") setOnBar(name, true);
        st->status = st->newKind == "widget" ? "Made " + name + " and put it on your bar. Edit it and save: it reloads."
                     : st->newKind == "menu" ? "Made " + name + ". Open it with the Open button, or bind: kusanagi msg panel-toggle user/" + name + ":main"
                                             : "Made " + name + ". Press \"Use as my bar\" below to swap it in.";
        openFile(file.string());
        reload(*st);
        refresh();
      });
      g->add<Text>("", TextOpts{.px = 11.0F, .color = accent(), .wrap = true})->bindText([st]() { return st->status; });
    }

    // ---- yours
    {
      auto* g = page.add<Group>("Your scripts", "In ~/.config/kusanagi/modules. A failing one shows why, here and where it's drawn.", 0xf0431);
      g->add<Text>("None yet: make one above, or start from an example below.", TextOpts{.px = 12.0F, .color = dim()})
          ->showIf([st]() { return st->scripts.empty(); });
      g->add<Repeater>(
          [st]() {
            std::vector<std::string> keys;
            for (const auto& s : st->scripts) keys.push_back(s.name);
            return keys;
          },
          [st](const std::string& name) { return scriptCard(st, name); }, 16.0F
      );
    }

    // ---- examples
    {
      auto* g = page.add<Group>("Examples", "Working scripts to use as they are or to learn from. Adding one copies it into your scripts.", 0xf00be);
      for (const fs::path& p : examples()) {
        const std::string name = p.stem().string();
        auto owned = std::make_unique<Chip>("", 0xf0415);
        Chip* chip = owned.get();
        g->add<Row>(name, aboutOf(p), std::move(owned));
        chip->labelFrom([name]() { return fs::exists(modulesDir() / (name + ".luau")) ? std::string("Added") : std::string("Add"); })
            ->onClick([st, name, p]() {
              const fs::path dst = modulesDir() / (name + ".luau");
              if (fs::exists(dst)) {
                openFile(dst.string());
                return;
              }
              std::error_code ec;
              fs::create_directories(dst.parent_path(), ec);
              fs::copy_file(p, dst, ec);
              setUpEditor();
              st->status = ec ? "Couldn't copy " + name + "." : "Added " + name + ".";
              reload(*st);
              refresh();
            });
      }
    }

    // ---- tools
    {
      auto* g = page.add<Group>("Editor & guide", "Autocomplete, type checking and hover docs for every call, in any editor with luau-lsp.", 0xf0169);
      auto* row = g->add<Flow>(8.0F);
      row->add<Chip>("Set up autocomplete", 0xf012c)->onClick([st]() {
        setUpEditor();
        st->status = "Autocomplete is set up: open " + modulesDir().string()
                     + " in VS Code with the \"Luau Language Server\" extension (or Neovim/Zed/Helix with luau-lsp).";
        refresh();
      });
      row->add<Chip>("Open scripts folder", 0xf0770)->onClick([]() {
        std::error_code ec;
        fs::create_directories(modulesDir(), ec);
        openFile(modulesDir().string());
      });
      row->add<Chip>("Read the guide", 0xf00be)->onClick([]() { openFile(paths::assetPath("scripts/GUIDE.md").string()); });
      row->add<Chip>("API reference", 0xf0169)->onClick([]() { openFile(paths::assetPath("scripts/API.md").string()); });
    }
  }

} // namespace kusanagi::sp
