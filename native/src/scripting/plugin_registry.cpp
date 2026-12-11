#include "scripting/plugin_registry.h"

#include "core/log.h"
#include "scripting/plugin_api.h"
#include "scripting/plugin_manifest.h"
#include "util/file_utils.h"

#include <algorithm>
#include <cctype>
#include <cstdlib>
#include <fstream>
#include <string_view>
#include <system_error>

namespace scripting {

  namespace {
    constexpr Logger kLog("plugins");
  } // namespace

  std::string ResolvedPluginEntry::fullId() const {
    if (manifest == nullptr || entry == nullptr) {
      return {};
    }
    return manifest->id + ":" + entry->id;
  }

  PluginRegistry& PluginRegistry::instance() {
    static PluginRegistry registry;
    return registry;
  }

  void PluginRegistry::ensureScanned() {
    if (!m_scanned) {
      scan();
    }
  }

  void PluginRegistry::setSources(std::vector<std::filesystem::path> sourceRoots) {
    m_sourceRoots = std::move(sourceRoots);
    m_scanned = false;
  }

  void PluginRegistry::setEnabledFilter(std::optional<std::unordered_set<std::string>> enabled) {
    m_enabledFilter = std::move(enabled);
    m_scanned = false;
  }

  void PluginRegistry::scan() {
    m_plugins.clear();
    m_moduleErrors.clear();
    m_scanned = true;
    // Safe mode (the shell kept crashing): no plugins or scripts at all until the next normal start.
    if (const char* safe = std::getenv("KUSANAGI_SAFE_MODE"); safe != nullptr && *safe != '\0' && *safe != '0') {
      kLog.warn("safe mode: plugins and scripts are off");
      return;
    }
    std::vector<std::filesystem::path> roots = m_sourceRoots;
    if (roots.empty()) {
      // Implicit local source: the user data dir (honoring KUSANAGI_DATA_HOME). When
      // the plugin manager is wired it injects the resolved git/path source roots.
      if (const std::string data = FileUtils::dataDir(); !data.empty()) {
        roots.emplace_back(std::filesystem::path(data) / "plugins");
      }
    }
    for (const auto& root : roots) {
      scanDir(root);
    }
    if (const std::string config = FileUtils::configDir(); !config.empty()) {
      scanUserModules(std::filesystem::path(config) / "modules");
    }
    m_scanned = true;
  }

  namespace {

    // A `--!` header value as TOML: numbers, booleans, "quoted" strings and [arrays] pass through; a bare
    // word becomes a string, so `--! placement = attached` works without quotes.
    std::string tomlValue(std::string v) {
      if (v.empty()) return "\"\"";
      if (v == "true" || v == "false" || v.front() == '"' || v.front() == '[' || v.front() == '\'') return v;
      char* end = nullptr;
      (void)std::strtod(v.c_str(), &end);
      if (end != nullptr && *end == '\0') return v;
      std::string out = "\"";
      for (char ch : v) {
        if (ch == '"' || ch == '\\') out += '\\';
        out += ch;
      }
      return out + "\"";
    }

    std::string trimmed(std::string_view s) {
      std::size_t a = 0, b = s.size();
      while (a < b && std::isspace(static_cast<unsigned char>(s[a])) != 0) ++a;
      while (b > a && std::isspace(static_cast<unsigned char>(s[b - 1])) != 0) --b;
      return std::string(s.substr(a, b - a));
    }

    // Kinds a module can declare, and the manifest table each becomes.
    const char* tableForKind(const std::string& kind) {
      if (kind == "widget" || kind == "bar") return "widget";
      if (kind == "panel" || kind == "menu") return "panel";
      if (kind == "service") return "service";
      if (kind == "launcher") return "launcher_provider";
      if (kind == "desktop") return "desktop_widget";
      if (kind == "shortcut") return "shortcut";
      if (kind == "layer") return "layer";
      return nullptr;
    }

  } // namespace

  // ~/.config/kusanagi/modules/<name>.luau: something the user wrote as one file, no plugin.toml. Without a
  // header it is a bar module, "user/<name>:main" (the bar's `{"type": "script", "name": "<name>"}`). Leading
  // `--!` lines say otherwise and set what a plugin.toml entry would:
  //
  //   --! panel                  kind: widget (default), panel, service, launcher, desktop, shortcut or layer
  //   --! width = 360            any key of that kind's [[entry]] table
  //   --! height = content
  //
  // A panel opens with `kusanagi msg panel toggle user/<name>:main` (or kusanagi.togglePanel from a script).
  // Widgets, panels and desktop widgets also get an "options" setting with the bar's JSON options.
  // A plugin with the same id wins.
  void PluginRegistry::scanUserModules(const std::filesystem::path& dir) {
    std::error_code ec;
    if (!std::filesystem::is_directory(dir, ec)) {
      return;
    }
    for (const auto& file : std::filesystem::directory_iterator(dir, ec)) {
      if (ec) {
        break;
      }
      if (!file.is_regular_file() || file.path().extension() != ".luau") {
        continue;
      }
      const std::string name = file.path().stem().string();
      const std::string fileName = file.path().filename().string();
      const auto fail = [&](const std::string& why) {
        kLog.warn("module {}: {}", file.path().string(), why);
        m_moduleErrors.push_back(ModuleError{.name = name, .path = file.path().string(), .message = why});
      };
      if (name.empty() || !std::ranges::all_of(name, [](unsigned char c) {
            return std::isalnum(c) != 0 || c == '-' || c == '_';
          })) {
        fail("use only letters, digits, - and _ in the file name");
        continue;
      }
      const std::string id = "user/" + name;
      if (findPlugin(id) != nullptr) {
        continue;
      }

      // The header: leading `--!` lines (blank lines and plain comments may sit between them).
      std::string kind = "widget";
      std::string keys;
      std::string headerError;
      {
        std::ifstream in(file.path());
        std::string line;
        while (std::getline(in, line)) {
          const std::string t = trimmed(line);
          if (t.empty() || (t.starts_with("--") && !t.starts_with("--!"))) continue;
          if (!t.starts_with("--!")) break;
          const std::string body = trimmed(std::string_view(t).substr(3));
          if (body.empty()) continue;
          const auto eq = body.find('=');
          if (eq == std::string::npos) {
            if (tableForKind(body) == nullptr) {
              headerError = "unknown kind '" + body + "' (use widget, panel, service, launcher, desktop, shortcut or layer)";
              break;
            }
            kind = body;
            continue;
          }
          const std::string key = trimmed(std::string_view(body).substr(0, eq));
          const std::string value = trimmed(std::string_view(body).substr(eq + 1));
          if (key.empty() || key == "id" || key == "entry" || !std::ranges::all_of(key, [](unsigned char c) {
                return std::isalnum(c) != 0 || c == '_';
              })) {
            headerError = "bad header line '" + body + "'";
            break;
          }
          keys += key + " = " + tomlValue(value) + "\n";
        }
      }
      if (!headerError.empty()) {
        fail(headerError);
        continue;
      }

      const std::string table = tableForKind(kind);
      const std::string text = "id = \"" + id + "\"\nname = \"" + name + "\"\nversion = \"1.0.0\"\nplugin_api = "
          + std::to_string(kCurrentPluginApiVersion) + "\nauthor = \"user\"\n\n[[" + table + "]]\nid = \"main\"\nentry = \""
          + fileName + "\"\n" + keys;
      std::string error;
      auto manifest = parsePluginManifestText(dir / (name + ".luau"), text, &error);
      if (!manifest.has_value() || manifest->entries.empty()) {
        fail(error.empty() ? std::string("its header doesn't make a valid entry") : error);
        continue;
      }
      PluginEntry& entry = manifest->entries.front();
      if (entry.kind == PluginEntryKind::Widget || entry.kind == PluginEntryKind::Panel || entry.kind == PluginEntryKind::DesktopWidget) {
        ManifestField options;
        options.key = "options";
        options.labelKey = "Options";
        options.type = ManifestFieldType::String;
        options.stringDefault = "{}";
        entry.settings.push_back(std::move(options));
      }
      kLog.info("loaded {} module '{}' from {}", table, name, file.path().string());
      m_plugins.push_back(LoadedPlugin{.manifest = std::move(*manifest), .dir = dir});
    }
  }

  void PluginRegistry::scanDir(const std::filesystem::path& dir) {
    std::error_code ec;
    if (!std::filesystem::is_directory(dir, ec)) {
      return;
    }

    for (const auto& sub : std::filesystem::directory_iterator(dir, ec)) {
      if (ec) {
        break;
      }
      if (!sub.is_directory()) {
        continue;
      }
      const std::filesystem::path manifestPath = sub.path() / "plugin.toml";
      if (!std::filesystem::exists(manifestPath, ec)) {
        continue;
      }

      std::string error;
      auto manifest = parsePluginManifest(manifestPath, &error);
      if (!manifest.has_value()) {
        kLog.warn("ignoring plugin at {}: {}", sub.path().string(), error);
        continue;
      }
      if (m_enabledFilter.has_value() && !m_enabledFilter->contains(manifest->id)) {
        continue; // discovered but not enabled
      }
      if (!supportsPluginApiVersion(manifest->pluginApiVersion)) {
        kLog.warn(
            "ignoring plugin '{}' at {}: targets plugin API {}; supported range is {}-{}", manifest->id,
            sub.path().string(), manifest->pluginApiVersion, kOldestSupportedPluginApiVersion, kCurrentPluginApiVersion
        );
        continue;
      }
      // Roots are scanned lowest-to-highest precedence, so a later copy of the same
      // canonical id overrides an earlier one (e.g. a sideloaded source shadowing a
      // built-in). One plugin runs per id — no duplicate providers/services/IPC.
      const auto existing =
          std::ranges::find_if(m_plugins, [&](const LoadedPlugin& p) { return p.manifest.id == manifest->id; });
      if (existing != m_plugins.end()) {
        kLog.info(
            "plugin '{}' at {} overrides earlier copy at {}", manifest->id, sub.path().string(), existing->dir.string()
        );
        existing->manifest = std::move(*manifest);
        existing->dir = sub.path();
        continue;
      }
      kLog.info("loaded plugin '{}' ({} entries) from {}", manifest->id, manifest->entries.size(), sub.path().string());
      m_plugins.push_back(LoadedPlugin{.manifest = std::move(*manifest), .dir = sub.path()});
    }
  }

  const PluginRegistry::LoadedPlugin* PluginRegistry::findPlugin(std::string_view pluginId) const {
    const auto it =
        std::ranges::find_if(m_plugins, [pluginId](const LoadedPlugin& p) { return p.manifest.id == pluginId; });
    return it != m_plugins.end() ? &*it : nullptr;
  }

  std::optional<ResolvedPluginEntry> PluginRegistry::resolve(std::string_view fullEntryId) const {
    const auto colon = fullEntryId.find(':');
    if (colon == std::string_view::npos) {
      return std::nullopt;
    }
    const std::string_view pluginId = fullEntryId.substr(0, colon);
    const std::string_view entryId = fullEntryId.substr(colon + 1);

    const LoadedPlugin* plugin = findPlugin(pluginId);
    if (plugin == nullptr) {
      return std::nullopt;
    }
    const PluginEntry* entry = plugin->manifest.findEntry(entryId);
    if (entry == nullptr) {
      return std::nullopt;
    }
    return ResolvedPluginEntry{
        .manifest = &plugin->manifest,
        .entry = entry,
        .sourcePath = plugin->dir / entry->entry,
        .pluginDir = plugin->dir,
    };
  }

  bool PluginRegistry::hasEntry(std::string_view fullEntryId) const { return resolve(fullEntryId).has_value(); }

  std::vector<ResolvedPluginEntry> PluginRegistry::entriesOfKind(PluginEntryKind kind) const {
    std::vector<ResolvedPluginEntry> out;
    for (const LoadedPlugin& plugin : m_plugins) {
      for (const PluginEntry& entry : plugin.manifest.entries) {
        if (entry.kind == kind) {
          out.push_back(
              ResolvedPluginEntry{
                  .manifest = &plugin.manifest,
                  .entry = &entry,
                  .sourcePath = plugin.dir / entry.entry,
                  .pluginDir = plugin.dir,
              }
          );
        }
      }
    }
    return out;
  }

  const PluginManifest* PluginRegistry::findManifest(std::string_view pluginId) const {
    const LoadedPlugin* plugin = findPlugin(pluginId);
    return plugin != nullptr ? &plugin->manifest : nullptr;
  }

  std::optional<std::filesystem::path> PluginRegistry::findPluginDir(std::string_view pluginId) const {
    const LoadedPlugin* plugin = findPlugin(pluginId);
    if (plugin == nullptr) {
      return std::nullopt;
    }
    return plugin->dir;
  }

} // namespace scripting
