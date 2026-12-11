#pragma once

#include "config/config_types.h"
#include "core/timer_manager.h"
#include "scripting/plugin_ipc.h"
#include "scripting/plugin_runtime_context.h"
#include "scripting/plugin_script_watcher.h"
#include "scripting/script_runtime.h"
#include "scripting/ui/ui_tree.h"
#include "scripting/ui/ui_tree_reconciler.h"
#include "shell/bar/widget.h"
#include "ui/palette.h"

#include <chrono>
#include <cstdint>
#include <filesystem>
#include <functional>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <unordered_map>

class Flex;
class Glyph;
class Image;
class InputArea;
class Label;
class CompositorPlatform;
class ClipboardService;
class HttpClient;
class PipeWireSpectrum;
class MprisService;
namespace scripting {
  class ScriptApiContext;
}

// A bar widget backed by a plugin's `[[widget]]` entry. Each instance owns its
// own Luau runtime (no shared scope). Settings are pre-seeded from the manifest
// defaults + the instance's configured values.
class PluginWidget : public Widget, public scripting::PluginIpcEndpoint {
public:
  PluginWidget(
      scripting::PluginRuntimeContext context, std::string barName, std::string outputName, bool isVertical,
      bool enableScroll = true
  );
  ~PluginWidget() override;

  void create() override;

  void luaSetText(std::string_view text);
  void luaSetGlyph(std::string_view name);
  void luaSetImage(std::string_view path, bool watch, float width, float height);
  void luaSetTooltip(const scripting::ScriptTooltipPatch& tooltip);
  void luaSetFont(std::string_view family, std::string_view baseline);
  void luaSetColor(std::string_view role, std::string_view mode);
  void luaSetGlyphColor(std::string_view role, std::string_view mode);
  void luaSetVisible(bool visible);
  void luaSetUpdateInterval(float ms);
  void setUpdateDeferralCallback(std::function<bool()> callback);
  // While every screen is off nobody sees the bar: script widgets stop ticking, and update at once on wake.
  static void setScreensAsleep(bool asleep);
  // Outputs (connector names) covered by a fullscreen window, e.g. a game: their script widgets stop ticking too,
  // unless the bar sits on the overlay layer above fullscreen windows.
  static void setCoveredOutputs(std::vector<std::string> outputs);
  void setAboveFullscreen(bool above) noexcept { m_aboveFullscreen = above; }
  bool isVertical() const { return m_isVertical; }
  void setBarHoverTint(bool enabled) noexcept { m_barHoverTint = enabled; }
  // The widget is the whole bar: it takes the full bar area and its script lays out everything in it.
  void setFill(bool fill) noexcept { m_fill = fill; }
  bool expandsInLane() const noexcept override { return m_fill; }
  bool wantsBarHoverTint() const noexcept override { return m_barHoverTint; }

  // PluginIpcEndpoint
  std::string_view ipcEntryId() const override { return m_entryId; }
  std::string_view ipcOutputName() const override { return m_outputName; }
  std::string_view ipcBarName() const override { return m_barName; }
  DispatchResult
  dispatchIpc(std::string_view event, std::string_view payload, const scripting::ScriptSnapshot& snapshot) override;

private:
  static std::vector<PluginWidget*>& liveWidgets();
  static inline bool s_screensAsleep = false;
  static inline std::vector<std::string> s_coveredOutputs;
  static void resumeAwakeWidgets();
  bool paused() const;
  bool m_sleeping = false;
  bool m_aboveFullscreen = false;
  enum class ScriptColorMode {
    Auto,
    Script,
  };

  struct ScriptColorState {
    std::optional<ColorSpec> color;
    ScriptColorMode mode = ScriptColorMode::Auto;

    bool operator==(const ScriptColorState&) const = default;
  };

  void doLayout(Renderer& renderer, float containerWidth, float containerHeight) override;
  void doUpdate(Renderer& renderer) override;

  static ColorSpec resolveScriptColor(const ScriptColorState& state, const ColorSpec& defaultColor) noexcept;
  static ScriptColorMode scriptColorModeFromToken(std::string_view token) noexcept;
  static std::optional<ColorSpec> scriptColorFromToken(std::string_view token) noexcept;
  std::filesystem::path resolvePluginPath(std::string_view path) const;

  void reloadScript();
  void reloadImage();
  void handleScriptResult(const scripting::ScriptResult& result);
  void showScriptError(const std::string& error);
  void clearScriptError();
  void applyScriptPatch(const scripting::ScriptPatch& patch);
  void applyUiTreePatch(const ui::UiTreeNode& patchTree);
  scripting::ScriptSnapshot makeScriptSnapshot() const;
  std::string focusedOutputName() const;
  void syncImage(Renderer& renderer);
  void setupImageWatch();
  void teardownImageWatch();
  void scheduleImageReloadRetry();
  void setupScriptWatch();
  void teardownScriptWatch();
  void startUpdateTimer();
  void armDeferredUpdate(std::uint64_t generation);
  void handleUpdateTimer();
  std::chrono::milliseconds initialUpdateDelay(std::chrono::milliseconds interval) const noexcept;
  void runScriptUpdate();
  void scheduleDeferredUpdate();
  bool shouldDeferUpdate() const;

  // Audio-reactive widgets (e.g. bongocat): subscribe to the PipeWire spectrum and
  // forward each frame to the script's onAudioSpectrum(values, state) callback.
  void setupAudioSpectrum();
  void teardownAudioSpectrum();
  void handleAudioSpectrumChanged();

  bool m_fill = false;
  float m_areaWidth = 0.0F;  // the bar area the bar laid this widget out in (barWidget.size())
  float m_areaHeight = 0.0F;
  std::string m_entryId; // "author/plugin:entry"
  std::filesystem::path m_sourcePath;
  std::filesystem::path m_pluginDir;
  std::string m_barName;
  std::string m_outputName;
  scripting::ScriptApiContext& m_scriptApi;
  std::filesystem::path m_resolvedImagePath;
  std::unordered_map<std::string, WidgetSettingValue> m_settings;
  std::shared_ptr<scripting::ScriptRuntime> m_runtime;
  scripting::ScriptRuntime::SubscriberId m_runtimeSubscription = 0;
  FileWatcher* m_fileWatcher = nullptr;
  CompositorPlatform* m_platform = nullptr;
  ClipboardService* m_clipboard = nullptr;
  HttpClient* m_httpClient = nullptr;
  PipeWireSpectrum* m_audioSpectrum = nullptr;
  MprisService* m_mpris = nullptr;
  std::uint64_t m_audioSpectrumListenerId = 0;
  int m_audioSpectrumBands = 16;
  bool m_audioSpectrumEnabled = false;
  scripting::PluginScriptWatcher m_scriptWatcher;
  Timer m_updateTimer;
  Timer m_deferredUpdateTimer;
  Timer m_imageReloadRetryTimer;
  std::function<bool()> m_updateDeferralCallback;
  InputArea* m_area = nullptr;
  Flex* m_flex = nullptr;
  Glyph* m_glyph = nullptr;
  Image* m_image = nullptr;
  Label* m_label = nullptr;
  // Declarative mode: barWidget.render(tree) reconciles into m_uiHost and hides
  // the imperative glyph/image/label row.
  Flex* m_uiHost = nullptr;
  // Preview layer for ui.dragSource ghosts (see create()).
  Node* m_dragOverlay = nullptr;
  ui::UiTreeReconciler m_reconciler;
  std::optional<ui::UiTreeNode> m_tree;
  // The script's own tree while its error badge is shown, restored by the next good result.
  std::optional<ui::UiTreeNode> m_treeBeforeError;
  bool m_errorShown = false;
  bool m_warnedImperativeWhileDeclarative = false;
  ScriptColorState m_textColor;
  ScriptColorState m_glyphColor;
  std::string m_imagePath;
  float m_imageWidth = 0.0F;
  float m_imageHeight = 0.0F;
  int m_updateIntervalMs = 250;
  std::uint32_t m_timerPhase = 0;
  std::uint64_t m_updateTimerGeneration = 0;
  int m_imageReloadRetries = 0;
  bool m_dirty = false;
  bool m_updateDeferred = false;
  bool m_isVertical = false;
  bool m_enableScroll = true;
  bool m_barHoverTint = true;
  bool m_glyphVisible = false;
  bool m_imageWatch = false;
  bool m_imageDirty = false;
  bool m_imageForceReload = false;
  bool m_hasOnIpc = false;
  bool m_hasOnIpcKnown = false;
  FileWatcher::WatchId m_imageWatchId = 0;
  std::shared_ptr<bool> m_alive = std::make_shared<bool>(true);
};
