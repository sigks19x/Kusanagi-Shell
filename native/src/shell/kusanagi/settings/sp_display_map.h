#pragma once

// The monitors drawn where they are, numbered in the compositor's order, the first one outlined in the
// accent. Used by Overview and Display.

#include "render/core/renderer.h"
#include "shell/kusanagi/settings/sp_kit.h"
#include "shell/kusanagi/wm_layout.h"
#include "ui/builders.h"
#include "ui/controls/box.h"
#include "ui/controls/label.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <functional>
#include <string>
#include <vector>

namespace kusanagi::sp {

  // "144 Hz", or "" when the rate isn't known.
  inline std::string hzText(double hz) {
    if (hz <= 0.0) return {};
    char buf[24];
    std::snprintf(buf, sizeof(buf), "%.0f Hz", hz);
    return buf;
  }

  // The monitors drawn where they are, numbered like the compositor lists them.
  class DisplayMap : public Item {
  public:
    explicit DisplayMap(std::function<std::vector<wm::Monitor>()> monitors) : m_monitors(std::move(monitors)) {}

    void sync() override {
      std::string key;
      for (const auto& m : m_monitors()) {
        key += m.name + "|" + std::to_string(m.w) + "x" + std::to_string(m.h) + "@" + std::to_string(m.hz) + "+"
               + std::to_string(m.x) + "," + std::to_string(m.y) + ";";
      }
      if (key == m_key) return;
      m_key = key;
      for (auto& t : m_tiles) removeChild(t.box);
      m_tiles.clear();
      for (const auto& m : m_monitors()) {
        Tile t;
        t.m = m;
        t.box = static_cast<Box*>(addChild(ui::box({})));
        t.num = static_cast<Label*>(t.box->addChild(makeText(std::to_string(m_tiles.size() + 1), 18.0F, true)));
        std::string info = std::to_string(m.w) + " × " + std::to_string(m.h);
        if (const auto hz = hzText(m.hz); !hz.empty()) info += "\n" + hz;
        t.info = static_cast<Label*>(t.box->addChild(makeText(info, 10.0F, false, dim())));
        t.info->setTextAlign(TextAlign::Center);
        m_tiles.push_back(t);
      }
      requestLayout();
    }

    float place(Renderer& renderer, float width) override {
      width = widthFor(width);
      const float h = 116.0F;
      if (m_tiles.empty()) {
        setSize(width, 0.0F);
        return 0.0F;
      }
      int minX = 1 << 30, minY = 1 << 30, maxX = -(1 << 30), maxY = -(1 << 30);
      for (const auto& t : m_tiles) {
        minX = std::min(minX, t.m.x);
        minY = std::min(minY, t.m.y);
        maxX = std::max(maxX, t.m.x + std::max(1, t.m.w));
        maxY = std::max(maxY, t.m.y + std::max(1, t.m.h));
      }
      const float spanW = static_cast<float>(std::max(1, maxX - minX));
      const float spanH = static_cast<float>(std::max(1, maxY - minY));
      const float scale = std::min((width - 4.0F) / spanW, (h - 4.0F) / spanH);
      const float offX = std::round((width - spanW * scale) / 2.0F);
      const float offY = std::round((h - spanH * scale) / 2.0F);
      for (std::size_t i = 0; i < m_tiles.size(); ++i) {
        auto& t = m_tiles[i];
        const float gap = 4.0F;
        const float x = offX + static_cast<float>(t.m.x - minX) * scale + gap / 2.0F;
        const float y = offY + static_cast<float>(t.m.y - minY) * scale + gap / 2.0F;
        const float w = std::max(8.0F, static_cast<float>(t.m.w) * scale - gap);
        const float hh = std::max(8.0F, static_cast<float>(t.m.h) * scale - gap);
        const bool first = i == 0;
        t.box->setPosition(std::round(x), std::round(y));
        t.box->setSize(std::round(w), std::round(hh));
        t.box->setRadius(cardRadius());
        t.box->setFill(first ? accent(0.08F) : textA(0.03F));
        t.box->setBorder(first ? accent() : textA(0.22F), first ? 2.0F : 1.0F);
        t.num->setColor(first ? accent() : textA(0.9F));
        t.num->measure(renderer);
        t.info->measure(renderer);
        const bool roomy = hh > t.num->height() + t.info->height() + 12.0F && w > t.info->width() + 8.0F;
        t.info->setVisible(roomy);
        const float colH = t.num->height() + (roomy ? 2.0F + t.info->height() : 0.0F);
        const float cy = std::round((hh - colH) / 2.0F);
        t.num->setPosition(std::round((w - t.num->width()) / 2.0F), cy);
        t.info->setPosition(std::round((w - t.info->width()) / 2.0F), cy + t.num->height() + 2.0F);
      }
      setSize(width, h);
      return h;
    }

  private:
    struct Tile {
      wm::Monitor m;
      Box* box = nullptr;
      Label* num = nullptr;
      Label* info = nullptr;
    };
    std::function<std::vector<wm::Monitor>()> m_monitors;
    std::vector<Tile> m_tiles;
    std::string m_key = "\x01";
  };

} // namespace kusanagi::sp
