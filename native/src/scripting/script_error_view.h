#pragma once

// What a broken script shows instead of its own UI: the error, where it happened, and what to do. A panel gets
// a card; a bar widget gets a warning glyph and its name in the error colour, the message as its tooltip.
// The next good render, or the hot reload after the file is saved, replaces it.

#include "scripting/ui/ui_tree.h"

#include <map>
#include <string>
#include <string_view>

namespace scripting {

  // The last runtime error of every script on screen, by source file; Settings → Scripts shows them.
  // Main thread only.
  inline std::map<std::string, std::string>& scriptErrorBoard() {
    static std::map<std::string, std::string> board;
    return board;
  }
  inline void noteScriptError(const std::string& sourcePath, std::string_view error) {
    if (error.empty()) {
      scriptErrorBoard().erase(sourcePath);
    } else {
      scriptErrorBoard()[sourcePath] = std::string(error);
    }
  }

  // The VM names chunks by full path: `[string "/home/me/.config/kusanagi/modules/clock.luau"]:13: msg`.
  // Shortened to `clock.luau:13: msg`.
  inline std::string shortScriptError(std::string_view error) {
    std::string out(error);
    for (;;) {
      const auto open = out.find("[string \"");
      if (open == std::string::npos) break;
      const auto close = out.find("\"]", open + 9);
      if (close == std::string::npos) break;
      std::string path = out.substr(open + 9, close - open - 9);
      if (const auto slash = path.rfind('/'); slash != std::string::npos) path = path.substr(slash + 1);
      out.replace(open, close + 2 - open, path);
    }
    while (!out.empty() && (out.back() == '\n' || out.back() == ' ')) out.pop_back();
    return out;
  }

  namespace detail {
    inline ui::UiTreeNode errorNode(std::string type, std::initializer_list<std::pair<const char*, ui::UiTreeValue>> props,
                                    std::vector<ui::UiTreeNode> children = {}) {
      ui::UiTreeNode n;
      n.type = std::move(type);
      for (const auto& [k, v] : props) n.props.emplace(k, v);
      n.children = std::move(children);
      return n;
    }
  } // namespace detail

  // The card a panel shows: title, the message, and how to fix it.
  inline ui::UiTreeNode scriptErrorCard(std::string_view error) {
    using detail::errorNode;
    return errorNode(
        "column", {{"gap", 8.0}, {"padding", 16.0}},
        {
            errorNode("row", {{"gap", 8.0}, {"align", std::string("center")}},
                      {
                          errorNode("glyph", {{"name", std::string("alert-triangle")}, {"color", std::string("error")}, {"size", 18.0}}),
                          errorNode("label", {{"text", std::string("Script error")}, {"fontWeight", std::string("bold")}, {"color", std::string("error")}, {"fontSize", 14.0}}),
                      }),
            errorNode("label", {{"text", shortScriptError(error)}, {"maxLines", 8.0}, {"fontFamily", std::string("monospace")}}),
            errorNode("label", {{"text", std::string("Fix the file and save it: the script reloads by itself. `kusanagi log` has the full message.")},
                                {"color", std::string("on_surface_variant")}, {"maxLines", 3.0}, {"fontSize", 11.0}}),
        }
    );
  }

  // The compact form for a bar widget: a warning glyph and a short label.
  inline ui::UiTreeNode scriptErrorBadge(std::string_view label) {
    using detail::errorNode;
    return errorNode(
        "row", {{"gap", 4.0}, {"align", std::string("center")}},
        {
            errorNode("glyph", {{"name", std::string("alert-triangle")}, {"color", std::string("error")}}),
            errorNode("label", {{"text", std::string(label)}, {"color", std::string("error")}}),
        }
    );
  }

} // namespace scripting
