#include "m3_energy.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>

namespace esphome::m3_energy {

using tessera::Font;
namespace ui = tessera::ui;

static constexpr uint32_t ICON_SOLAR = 0xF0D9B;    // solar-panel
static constexpr uint32_t ICON_BATTERY = 0xF010C;  // car-battery, as Home Assistant draws a Solarbank
static constexpr uint32_t ICON_HOUSE = 0xF02DC;    // home
static const char *const DASH = "\xE2\x80\x93";    // the en dash of a value that is not there

// A number of a sensor's state, NAN for "unavailable", "unknown" or anything else that is no number.
static float number_of(const char *state) {
  if (!state || !*state) return NAN;
  char *end = nullptr;
  const float v = strtof(state, &end);
  return end != state && *end == 0 ? v : NAN;
}

static int lh(Font f) { return ui::line_height(f); }

static void show(lv_obj_t *o, bool on) {
  if (!o || on == !lv_obj_has_flag(o, LV_OBJ_FLAG_HIDDEN)) return;
  if (on) lv_obj_remove_flag(o, LV_OBJ_FLAG_HIDDEN);
  else lv_obj_add_flag(o, LV_OBJ_FLAG_HIDDEN);
}

static void fill(lv_obj_t *o, lv_color_t c) {
  if (o && !lv_color_eq(lv_obj_get_style_bg_color(o, LV_PART_MAIN), c)) lv_obj_set_style_bg_color(o, c, 0);
}

static void ink(lv_obj_t *l, lv_color_t c) {
  if (l && !lv_color_eq(lv_obj_get_style_text_color(l, LV_PART_MAIN), c)) lv_obj_set_style_text_color(l, c, 0);
}

// "1.6" with the screen language's decimal sign; never "-0.0".
static std::string tenths(const tessera::Plugin *plugin, float v) {
  if (std::fabs(v) < 0.05f) v = 0.0f;
  char buf[16];
  snprintf(buf, sizeof(buf), "%.1f", v);
  std::string s = buf;
  const std::string sep = plugin->text("decimal");
  const size_t dot = s.find('.');
  if (dot != std::string::npos && !sep.empty()) s.replace(dot, 1, sep);
  return s;
}

// A power sensor's value in W: a reading in kW is multiplied by a thousand.
static float base_value(JsonObjectConst entity) {
  float v = number_of(entity["state"] | "");
  const char *unit = entity["attributes"]["unit_of_measurement"] | "";
  if (std::isfinite(v) && unit[0] == 'k') v *= 1000.0f;
  else if (std::isfinite(v) && unit[0] == 'M') v *= 1000000.0f;
  return v;
}

// ---------------------------------------------------------------------------------------------------------------------
// The tile: three wells in one row, each with its icon and its number. Solar power, the battery's state of charge,
// the house's use.
// ---------------------------------------------------------------------------------------------------------------------

class FlowTile : public tessera::Tile {
 public:
  explicit FlowTile(M3Energy *plugin) : plugin_(plugin) {}

  void create(const tessera::TileContext &c) override {
    width_ = c.width;
    height_ = c.height;
    has_[SOLAR] = *(c.options["solar"] | "") != 0;
    has_[BATTERY] = *(c.options["soc"] | "") != 0;
    has_[HOUSE] = *(c.options["house"] | "") != 0;

    static const uint32_t glyphs[3] = {ICON_SOLAR, ICON_BATTERY, ICON_HOUSE};
    for (int i = 0; i < 3; ++i) {
      Well &w = wells_[i];
      w.disc = ui::block(c.parent, theme::TRACK);
      lv_obj_set_style_radius(w.disc, LV_RADIUS_CIRCLE, 0);
      w.icon = ui::label(w.disc, Font::ICON_SMALL, theme::INK);
      lv_obj_set_style_text_align(w.icon, LV_TEXT_ALIGN_CENTER, 0);
      ui::set_text(w.icon, ui::icon(glyphs[i]));
      w.value = ui::label(c.parent, Font::BODY_LARGE, theme::INK);
    }
    lay_out();
    paint();
  }

  void on_state(JsonObjectConst data) override {
    JsonObjectConst e = data["entities"];
    value_[SOLAR] = base_value(e["solar"]);
    value_[BATTERY] = number_of(e["soc"]["state"] | "");
    value_[HOUSE] = base_value(e["house"]);
    paint();
  }

  void on_tick(uint32_t) override {}

  void on_theme() override { paint(); }

 private:
  enum { SOLAR = 0, BATTERY = 1, HOUSE = 2 };

  struct Well {
    lv_obj_t *disc{}, *icon{}, *value{};
  };

  // Where the parts stand. Each of the three columns holds a well and its number: beside the well when the column is
  // wide enough, under it when not. The largest size that fits first, so a large tile reads from across the room.
  void lay_out() {
    const int gutter = ui::px(8), gap = ui::px(14), under = ui::px(6);
    const int col_w = (width_ - 2 * gutter) / 3;

    struct Size { Font value; int well; };
    const Size sizes[4] = {
        {Font::VALUE, ui::px(140)},
        {Font::HEADLINE, ui::px(96)},
        {Font::BODY_LARGE, ui::px(68)},
        {Font::BODY, ui::px(ui::large() ? 52 : 38)},
    };
    auto text_w = [](const Size &z) { return ui::text_width("88.8 kW", z.value); };

    int pick = -1;
    beside_ = true;
    for (int i = 0; i < 4 && pick < 0; ++i) {
      const Size &z = sizes[i];
      const int th = lh(z.value);
      if (col_w >= z.well + gap + text_w(z) && std::max(z.well, th) <= height_) pick = i, beside_ = true;
      else if (col_w >= std::max(z.well, text_w(z)) && z.well + under + th <= height_) pick = i, beside_ = false;
    }
    // Nothing fits whole: the smallest words, under a well as large as the room leaves.
    const Size &z = sizes[pick < 0 ? 3 : pick];
    int d = z.well;
    const int th = lh(z.value);
    if (pick < 0) {
      beside_ = false;
      d = std::max(lh(Font::ICON_SMALL) + ui::px(2), std::min({z.well, col_w, height_ - th - under}));
    }
    const int tw = beside_ ? std::min(text_w(z), col_w - d - gap) : col_w;
    const int hero_h = beside_ ? std::max(d, th) : d + under + th;
    const int top = std::max(0, (height_ - hero_h) / 2);
    const Font icon_font = lh(Font::ICON) + ui::px(14) <= d ? Font::ICON : Font::ICON_SMALL;

    for (int i = 0; i < 3; ++i) {
      Well &w = wells_[i];
      const int x0 = i * (col_w + gutter);
      int tx, ty;
      if (beside_) {
        const int dx = x0 + std::max(0, (col_w - (d + gap + tw)) / 2);
        tx = dx + d + gap;
        ty = top + (hero_h - th) / 2;
        lv_obj_set_pos(w.disc, dx, top + (hero_h - d) / 2);
      } else {
        tx = x0;
        ty = top + d + under;
        lv_obj_set_pos(w.disc, x0 + (col_w - d) / 2, top);
      }
      lv_obj_set_size(w.disc, d, d);
      ui::set_font(w.icon, icon_font);
      lv_obj_set_size(w.icon, d, lh(icon_font));
      lv_obj_set_pos(w.icon, 0, (d - lh(icon_font)) / 2);

      ui::set_font(w.value, z.value);
      lv_obj_set_style_text_align(w.value, beside_ ? LV_TEXT_ALIGN_LEFT : LV_TEXT_ALIGN_CENTER, 0);
      lv_obj_set_pos(w.value, tx, ty);
      lv_obj_set_size(w.value, tw, th);
    }
  }

  // Every text and colour again, from the readings. ui::set_text writes only what changed.
  void paint() {
    static const theme::Role roles[3] = {theme::MARK_AMBER, theme::MARK_GREEN, theme::MARK_BLUE};
    for (int i = 0; i < 3; ++i) {
      Well &w = wells_[i];
      const bool known = has_[i] && std::isfinite(value_[i]);
      // The well as the M3 cards draw one: its colour washed over the card, the icon in that colour deepened with
      // the look's ink, so both looks read. A well without a reading stays grey.
      const theme::Role role = has_[i] ? roles[i] : theme::MUTED;
      fill(w.disc, lv_color_mix(ui::color(role), ui::color(theme::CARD), 64));
      ink(w.icon, lv_color_mix(ui::color(role), ui::color(theme::INK), 150));
      std::string text;
      if (i == BATTERY) text = (known ? std::to_string(static_cast<int>(std::lround(value_[i]))) : std::string(DASH)) + " %";
      else text = (known ? tenths(plugin_, value_[i] / 1000.0f) : std::string(DASH)) + " kW";
      ui::set_text(w.value, text);
      ui::set_color(w.value, known ? theme::INK : theme::MUTED);
    }
  }

  M3Energy *plugin_;
  Well wells_[3];
  float value_[3] = {NAN, NAN, NAN};
  bool has_[3] = {false, false, false}, beside_ = true;
  int width_ = 0, height_ = 0;
};

// ---------------------------------------------------------------------------------------------------------------------
// The plugin
// ---------------------------------------------------------------------------------------------------------------------

void M3Energy::setup() {
  add_tile("flow", [this]() { return new FlowTile(this); });
}

}  // namespace esphome::m3_energy
