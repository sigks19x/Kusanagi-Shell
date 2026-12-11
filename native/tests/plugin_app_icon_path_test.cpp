#include "scripting/luau_host.h"
#include "scripting/script_api_context.h"
#include "system/desktop_entry.h"
#include "tests/test_check.h"

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <format>
#include <fstream>
#include <string>
#include <string_view>
#include <unistd.h>

namespace fs = std::filesystem;

namespace {

  void writeDesktopEntry(
      const fs::path& dir, std::string_view id, std::string_view name, std::string_view icon, std::string_view wmClass
  ) {
    std::ofstream(dir / (std::string(id) + ".desktop"))
        << "[Desktop Entry]\n"
        << "Type=Application\n"
        << "Name="
        << name
        << "\n"
        << "Exec="
        << id
        << "\n"
        << "Icon="
        << icon
        << "\n"
        << "StartupWMClass="
        << wmClass
        << "\n";
  }

} // namespace

int main() {
  char tempDir[] = "/tmp/kusanagi-app-icon-path-test-XXXXXX";
  if (mkdtemp(tempDir) == nullptr) {
    std::perror("mkdtemp");
    return 1;
  }
  const fs::path root(tempDir);
  const fs::path data = root / "data";
  const fs::path applications = data / "applications";
  const fs::path pixmaps = data / "pixmaps";
  fs::create_directories(applications);
  fs::create_directories(pixmaps);

  // Shaped like com.microsoft.VSCode / com.microsoft.VSCodeInsiders (issue #5250), with made-up names
  // because the scan always appends /usr/share and host entries or themed icons must not interfere.
  writeDesktopEntry(
      applications, "org.example.KusanagiSample", "Kusanagi Sample", "kusanagisample", "org.example.KusanagiSample"
  );
  writeDesktopEntry(
      applications, "org.example.KusanagiSampleInsiders", "Kusanagi Sample - Insiders", "kusanagisample-insiders",
      "org.example.KusanagiSampleInsiders"
  );
  writeDesktopEntry(applications, "org.example.kusanagiwrapped", "Wrapped Sample", "org.example.kusanagiwrapped", "");
  for (const char* icon : {"kusanagisample.png", "kusanagisample-insiders.png", "org.example.kusanagiwrapped.png"}) {
    std::ofstream(pixmaps / icon) << "png";
  }

  setenv("HOME", tempDir, 1);
  setenv("XDG_DATA_HOME", (root / "empty").c_str(), 1);
  setenv("XDG_DATA_DIRS", data.c_str(), 1);
  // Populates the snapshot the binding reads.
  TEST_CHECK(
      std::ranges::count_if(
          desktopEntries(), [](const DesktopEntry& entry) { return entry.id.starts_with("org.example."); }
      )
      == 3
  );

  scripting::ScriptApiContext api;
  LuauHost host(api, "test/plugin:service");
  const std::string px = pixmaps.string() + "/";
  TEST_CHECK(host.exec(
      "=app-icon-path",
      std::format(
          R"(
    local px = "{}"
    -- Raw icon name: must not be token-matched to org.example.KusanagiSample.
    assert(kusanagi.appIconPath("kusanagisample-insiders") == px .. "kusanagisample-insiders.png")
    -- Absolute paths are returned as-is when they exist, nil otherwise.
    assert(kusanagi.appIconPath(px .. "kusanagisample-insiders.png") == px .. "kusanagisample-insiders.png")
    assert(kusanagi.appIconPath(px .. "missing-kusanagisample.png") == nil)
    -- Exact desktop-entry ids and raw names keep working.
    assert(kusanagi.appIconPath("org.example.KusanagiSampleInsiders") == px .. "kusanagisample-insiders.png")
    assert(kusanagi.appIconPath("kusanagisample") == px .. "kusanagisample.png")
    -- Window app ids still reach the taskbar heuristics (#4571).
    assert(kusanagi.appIconPath(".kusanagiwrapped-gui-wrapped") == px .. "org.example.kusanagiwrapped.png")
    -- No bare "kusanagi" token: an installed dev.kusanagi.Kusanagi entry would token-match it.
    assert(kusanagi.appIconPath("kusanagimissing-app") == nil)
  )",
          px
      )
  ));

  std::error_code ec;
  fs::remove_all(root, ec);
  return 0;
}
