#include "better_thermostat.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <string>

namespace esphome::better_thermostat {

using tessera::Font;
namespace ui = tessera::ui;
namespace theme = tessera::theme;
namespace roomy = tessera::roomy;


class BetterThermostatTile : public tessera::Tile {
 public:
  explicit BetterThermostatTile(const tessera::Plugin *plugin) : plugin_(plugin) {}

  void create(const tessera::TileContext &c) override {
w_ = c.width;
h_ = c.height;
entity_ = roomy::text(c.entity);
tile_name_ = roomy::text(c.name);
step_ = c.options["step"] | 0.5f;
if (step_ <= 0.0f) step_ = 0.5f;
title_ = ui::label(c.parent, Font::TITLE, theme::INK);
lv_obj_set_style_text_align(title_, LV_TEXT_ALIGN_CENTER, 0);
arc_ = lv_arc_create(c.parent);
lv_arc_set_rotation(arc_, 135);
lv_arc_set_bg_angles(arc_, 0, 270);
lv_arc_set_range(arc_, 50, 350);
lv_arc_set_value(arc_, 200);
lv_obj_remove_style(arc_, nullptr, LV_PART_KNOB);
lv_obj_remove_flag(arc_, LV_OBJ_FLAG_CLICKABLE);
lv_obj_set_style_arc_width(arc_, ui::px(14), LV_PART_MAIN);
lv_obj_set_style_arc_width(arc_, ui::px(14), LV_PART_INDICATOR);
target_lbl_ = ui::label(c.parent, Font::DIGITS, theme::INK);
lv_obj_set_style_text_align(target_lbl_, LV_TEXT_ALIGN_CENTER, 0);
current_lbl_ = ui::label(c.parent, Font::BODY, theme::MUTED);
lv_obj_set_style_text_align(current_lbl_, LV_TEXT_ALIGN_CENTER, 0);
status_lbl_ = ui::label(c.parent, Font::BODY, theme::INK_SOFT);
lv_obj_set_style_text_align(status_lbl_, LV_TEXT_ALIGN_CENTER, 0);
   btn_minus_ = ui::block(c.parent, theme::RAISED);
lbl_minus_ = ui::label(btn_minus_, Font::HEADLINE, theme::INK);
ui::set_text(lbl_minus_, "-");
lv_obj_center(lbl_minus_);
btn_plus_ = ui::block(c.parent, theme::RAISED);
lbl_plus_ = ui::label(btn_plus_, Font::HEADLINE, theme::INK);
ui::set_text(lbl_plus_, "+");
lv_obj_center(lbl_plus_);
for (int i = 0; i < 5; ++i) {
mode_btns_[i] = ui::block(c.parent, theme::RAISED);
mode_lbls_[i] = ui::label(mode_btns_[i], Font::BODY, theme::INK);
lv_obj_center(mode_lbls_[i]);
lv_obj_add_flag(mode_btns_[i], LV_OBJ_FLAG_HIDDEN);
}
layout();
apply_theme();
}
  
  void on_state(JsonObjectConst data) override {
const char *st = data["state"] | "";
has_state_ = st[0] != '\0';
hvac_mode_ = roomy::text(st);
const char *nm = data["name"] | "";
if (tile_name_.empty() && nm[0] != '\0') tile_name_ = roomy::text(nm);
JsonObjectConst a = data["attributes"];
if (!a.isNull()) {
if (!a["current_temperature"].isNull()) cur_temp_ = a["current_temperature"] | cur_temp_;
if (!a["temperature"].isNull()) tgt_temp_ = a["temperature"] | tgt_temp_;
if (!a["min_temp"].isNull()) min_temp_ = a["min_temp"] | min_temp_;
if (!a["max_temp"].isNull()) max_temp_ = a["max_temp"] | max_temp_;
hvac_action_ = roomy::text(a["hvac_action"] | "");
window_open_ = a["window_open"] | false;
 JsonArrayConst hm = a["hvac_modes"];
if (!hm.isNull()) {
int n = 0;
for (JsonVariantConst v : hm) {
if (n >= 5) break;
const char *m = v | "";
if (m[0] != '\0') modes_[n++] = roomy::text(m);
}
if (n > 0) mode_count_ = n;
}
}
layout();
render();
}

  void on_tick(uint32_t) override { render(); }
  void on_theme() override { apply_theme(); render(); }

  void on_tap() override {
if (entity_.empty()) return;
auto pt = tessera::tap_point();
if (pt.x < 0 || pt.y < 0) return;
if (hit(btn_minus_, pt.x, pt.y)) { send_temp(tgt_temp_ - step_); return; }
if (hit(btn_plus_, pt.x, pt.y)) { send_temp(tgt_temp_ + step_); return; }
for (int i = 0; i < mode_count_; ++i) {
if (hit(mode_btns_[i], pt.x, pt.y)) {
JsonDocument d;
d["hvac_mode"] = modes_[i].c_str();
tessera::action("climate.set_hvac_mode", entity_.c_str(), d.as<JsonObjectConst>());
return;
}
}
}

 private:
  bool hit(lv_obj_t *obj, int x, int y) {
if (!obj || lv_obj_has_flag(obj, LV_OBJ_FLAG_HIDDEN)) return false;
int ox = lv_obj_get_x(obj), oy = lv_obj_get_y(obj);
return x >= ox && x <= ox + lv_obj_get_width(obj) && y >= oy && y <= oy + lv_obj_get_height(obj);
}
void send_temp(float val) {
val = std::max(min_temp_, std::min(max_temp_, std::round(val / step_) * step_));
tgt_temp_ = val;
JsonDocument d;
d["temperature"] = val;
tessera::action("climate.set_temperature", entity_.c_str(), d.as<JsonObjectConst>());
render();
}
  void layout() {
int pad = ui::px(8), title_h = ui::line_height(Font::TITLE);
lv_obj_set_size(title_, w_ - pad * 2, title_h);
lv_obj_set_pos(title_, pad, pad);
int btn_h = ui::mm(8), gap = ui::px(6), bot_y = h_ - pad - btn_h;
int top_y = pad + title_h + gap, dial_h = std::max(ui::px(80), bot_y - top_y - gap);
int dial_sz = std::min(w_ - pad * 2, dial_h), dial_x = (w_ - dial_sz) / 2, dial_y = top_y + (dial_h - dial_sz) / 2;
lv_obj_set_size(arc_, dial_sz, dial_sz);
lv_obj_set_pos(arc_, dial_x, dial_y);
int inner_w = dial_sz - ui::px(36), th = ui::line_height(Font::DIGITS), bh = ui::line_height(Font::BODY);
int cy = dial_y + (dial_sz - th - bh * 2) / 2;
lv_obj_set_size(target_lbl_, inner_w, th);
lv_obj_set_pos(target_lbl_, (w_ - inner_w) / 2, cy);
lv_obj_set_size(current_lbl_, inner_w, bh);
lv_obj_set_pos(current_lbl_, (w_ - inner_w) / 2, cy + th);
lv_obj_set_size(status_lbl_, inner_w, bh);
lv_obj_set_pos(status_lbl_, (w_ - inner_w) / 2, cy + th + bh);
int pm_w = std::max(ui::mm(9), ui::px(44)), pm_y = dial_y + (dial_sz - pm_w) / 2;
lv_obj_set_size(btn_minus_, pm_w, pm_w);
lv_obj_set_pos(btn_minus_, std::max(pad, dial_x - pm_w / 2), pm_y);
lv_obj_set_size(btn_plus_, pm_w, pm_w);
lv_obj_set_pos(btn_plus_, std::min(w_ - pad - pm_w, dial_x + dial_sz - pm_w / 2), pm_y);
int cnt = mode_count_ > 0 ? mode_count_ : 2;
int mw = (w_ - pad * 2 - gap * (cnt - 1)) / cnt;
for (int i = 0; i < 5; ++i) {
if (i < mode_count_) {
lv_obj_clear_flag(mode_btns_[i], LV_OBJ_FLAG_HIDDEN);
lv_obj_set_size(mode_btns_[i], mw, btn_h);
lv_obj_set_pos(mode_btns_[i], pad + i * (mw + gap), bot_y);
} else {
lv_obj_add_flag(mode_btns_[i], LV_OBJ_FLAG_HIDDEN);
}
}
}
  void apply_theme() {
ui::set_color(title_, theme::INK);
ui::set_color(target_lbl_, theme::INK);
ui::set_color(current_lbl_, theme::MUTED);
lv_obj_set_style_arc_color(arc_, ui::color(theme::TRACK), LV_PART_MAIN);
lv_obj_set_style_bg_color(btn_minus_, ui::color(theme::RAISED), 0);
lv_obj_set_style_bg_color(btn_plus_, ui::color(theme::RAISED), 0);
ui::set_color(lbl_minus_, theme::INK);
ui::set_color(lbl_plus_, theme::INK);
}
void render() {
ui::set_text(title_, tile_name_.empty() ? plugin_->text("tile_name") : roomy::plain(tile_name_));
if (entity_.empty() || !has_state_) {
ui::set_text(target_lbl_, "--");
ui::set_text(current_lbl_, plugin_->text("choose_entity"));
ui::set_text(status_lbl_, "");
return;
}
char buf[32];
snprintf(buf, sizeof(buf), "%.1f°", tgt_temp_);
ui::set_font(target_lbl_, ui::covers(buf, Font::DIGITS) ? Font::DIGITS : Font::VALUE);
ui::set_text(target_lbl_, buf);
if (!std::isnan(cur_temp_)) snprintf(buf, sizeof(buf), "%s: %.1f°", plugin_->text("current").c_str(), cur_temp_);
else buf[0] = '\0';
ui::set_text(current_lbl_, buf);
std::string st = window_open_ ? plugin_->text("window_open") : roomy::plain(hvac_action_.empty() ? hvac_mode_ : hvac_action_);
ui::set_text(status_lbl_, st);
lv_arc_set_range(arc_, (int)std::round(min_temp_ * 10), (int)std::round(max_temp_ * 10));
lv_arc_set_value(arc_, (int)std::round(tgt_temp_ * 10));
bool heat = hvac_action_ == "heating" || hvac_mode_ == "heat";
bool cool = hvac_action_ == "cooling" || hvac_mode_ == "cool";
lv_obj_set_style_arc_color(arc_, ui::tone_color(heat ? tessera::Tone::BUSY : cool ? tessera::Tone::ACCENT : tessera::Tone::NORMAL, theme::SUBTLE), LV_PART_INDICATOR);
ui::set_card_color(window_open_ ? tessera::CardColor::BLUE : heat ? tessera::CardColor::ORANGE : tessera::CardColor::NONE);
for (int i = 0; i < mode_count_; ++i) {
bool act = modes_[i] == hvac_mode_;
lv_obj_set_style_bg_color(mode_btns_[i], ui::color(act ? theme::ACCENT : theme::RAISED), 0);
ui::set_color(mode_lbls_[i], act ? theme::ON_ACCENT : theme::INK);
std::string k = std::string("mode_") + modes_[i].c_str();
std::string lbl = plugin_->text(k);
ui::set_text(mode_lbls_[i], lbl.empty() ? roomy::plain(modes_[i]) : lbl);
}
}

  const tessera::Plugin *plugin_;
  int w_ = 0, h_ = 0;
  float step_ = 0.5f, cur_temp_ = NAN, tgt_temp_ = 20.0f, min_temp_ = 5.0f, max_temp_ = 35.0f;
  bool has_state_ = false, window_open_ = false;
  tessera::Text entity_, tile_name_, hvac_mode_, hvac_action_;
  tessera::Text modes_[5];
  int mode_count_ = 0;

  lv_obj_t *title_{}, *arc_{}, *target_lbl_{}, *current_lbl_{}, *status_lbl_{};
  lv_obj_t *btn_minus_{}, *lbl_minus_{}, *btn_plus_{}, *lbl_plus_{};
  lv_obj_t *mode_btns_[5]{}, *mode_lbls_[5]{};
};

void BetterThermostatPlugin::setup() {
  add_tile("bt_card", [this]() { return new BetterThermostatTile(this); });
}

}  // namespace esphome::better_thermostat
