#include "config/config_types.h"
#include "scripting/plugin_source_paths.h"
#include "tests/test_check.h"

#include <cstdlib>
#include <filesystem>
#include <string>

int main() {
  ::setenv("KUSANAGI_STATE_HOME", "/tmp/kusanagi-path-test-state", 1);
  ::setenv("KUSANAGI_DATA_HOME", "/tmp/kusanagi-path-test-data", 1);

  const PluginSourceConfig gitSource{
      .kind = PluginSourceKind::Git,
      .name = "official",
      .location = "https://example.invalid/plugins.git",
  };
  const PluginSourceConfig pathSource{
      .kind = PluginSourceKind::Path,
      .name = "dev",
      .location = "~/dev/kusanagi-plugins",
  };

  const std::filesystem::path stateRoot = "/tmp/kusanagi-path-test-state/kusanagi";
  TEST_CHECK(
      scripting::plugin_paths::localSourceRoot()
      == std::filesystem::path("/tmp/kusanagi-path-test-data/kusanagi/plugins")
  );
  TEST_CHECK(scripting::plugin_paths::sourceStorageRoot(gitSource) == stateRoot / "plugins/sources/official");
  TEST_CHECK(scripting::plugin_paths::gitRepoRoot(gitSource) == stateRoot / "plugins/sources/official/repo");
  TEST_CHECK(scripting::plugin_paths::gitMaterializedRoot(gitSource) == stateRoot / "plugins/materialized/official");
  TEST_CHECK(scripting::plugin_paths::registryRoot(gitSource) == stateRoot / "plugins/materialized/official");
  // No plugin sources ship by default, so no source name is protected.
  TEST_CHECK(defaultPluginSources().empty());
  TEST_CHECK(!isDefaultPluginSourceName("official"));
  TEST_CHECK(!isDefaultPluginSourceName("dev"));
  // Path source registry root expands the user path
  TEST_CHECK(scripting::plugin_paths::registryRoot(pathSource).string().ends_with("/dev/kusanagi-plugins"));
  TEST_CHECK(scripting::plugin_paths::pathIsInside("/tmp/kusanagi/a/b", "/tmp/kusanagi"));
  // Parent path must not count as inside itself
  TEST_CHECK(!scripting::plugin_paths::pathIsInside("/tmp/kusanagi", "/tmp/kusanagi"));
  // Sibling prefix must not count as inside parent
  TEST_CHECK(!scripting::plugin_paths::pathIsInside("/tmp/kusanagi-other/a", "/tmp/kusanagi"));

  return 0;
}
