#include "better_thermostat.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <string>

namespace esphome::better_thermostat {

using tessera::Font;
namespace ui = tessera::ui;

class BetterThermostatTile : public tessera::Tile {
 public:
  explicit BetterThermostatTile(const tessera::Plugin *plugin) : plugin_(plugin) {}

void create(const tessera::TileContext &c) override {
w_ = c.width;
h_ = c.height;
entity_ = c.entity;
tile_name_ = c.name;
step_ = c.options["step"] | 0.5f;
if (step_ <= 0.0f) step_ = 0.5f;
title_ = ui::label(c.parent, Font::TITLE, theme::INK);
lv_obj_set_style_text_align(title_, LV_TEXT_ALIGN_CENTER, 0);
arc_ = lv_arc_create(c.parent);
lv_arc_set_rotation(arc_, 135);
lv_arc_set_bg_angles(arc_, 0, 270);
lv_arc_set_range(arc_, 50, 350);
lv_arc_set_value(arc_, 200);
lv_obj_set_style_pad_all(arc_, ui::px(4), LV_PART_KNOB);
lv_obj_add_event_cb(arc_, on_arc_change, LV_EVENT_VALUE_CHANGED, this);
lv_obj_add_event_cb(arc_, on_arc_release, LV_EVENT_RELEASED, this);
lv_obj_set_style_arc_width(arc_, ui::px(14), LV_PART_MAIN);
lv_obj_set_style_arc_width(arc_, ui::px(14), LV_PART_INDICATOR);
lv_obj_add_flag(arc_, LV_OBJ_FLAG_ADV_HITTEST);
lv_obj_move_background(arc_);
 status_lbl_ = ui::label(c.parent, Font::BODY, theme::INK_SOFT);
lv_obj_set_style_text_align(status_lbl_, LV_TEXT_ALIGN_CENTER, 0);
win_icon_ = ui::label(c.parent, Font::ICON, theme::INK);
lv_obj_set_style_text_align(win_icon_, LV_TEXT_ALIGN_CENTER, 0);
ui::set_text(win_icon_, ui::icon(0xF05B1));
lv_obj_add_flag(win_icon_, LV_OBJ_FLAG_HIDDEN);
target_lbl_ = ui::label(c.parent, Font::DIGITS, theme::INK);
lv_obj_set_style_text_align(target_lbl_, LV_TEXT_ALIGN_CENTER, 0);
cur_t_icon_ = ui::label(c.parent, Font::ICON_SMALL, theme::MUTED);
ui::set_text(cur_t_icon_, ui::icon(0xF050F));
cur_t_lbl_ = ui::label(c.parent, Font::BODY, theme::MUTED);
cur_h_icon_ = ui::label(c.parent, Font::ICON_SMALL, theme::MUTED);
ui::set_text(cur_h_icon_, ui::icon(0xF058E));
cur_h_lbl_ = ui::label(c.parent, Font::BODY, theme::MUTED);
 btn_minus_ = ui::block(c.parent, theme::RAISED);
lbl_minus_ = ui::label(btn_minus_, Font::HEADLINE, theme::INK);
ui::set_text(lbl_minus_, "-");
lv_obj_center(lbl_minus_);
btn_plus_ = ui::block(c.parent, theme::RAISED);
lbl_plus_ = ui::label(btn_plus_, Font::HEADLINE, theme::INK);
ui::set_text(lbl_plus_, "+");
lv_obj_center(lbl_plus_);
lv_obj_set_style_radius(btn_minus_, LV_RADIUS_CIRCLE, 0);
lv_obj_set_style_radius(btn_plus_, LV_RADIUS_CIRCLE, 0);;
btn_heat_ = ui::block(c.parent, theme::RAISED);
lbl_heat_ = ui::label(btn_heat_, Font::BODY, theme::INK);
ui::set_text(lbl_heat_, plugin_->text("mode_heat"));
lv_obj_center(lbl_heat_);
btn_preset_ = ui::block(c.parent, theme::RAISED);
lbl_preset_ = ui::label(btn_preset_, Font::ICON_SMALL, theme::INK);
lv_obj_center(lbl_preset_);
btn_off_ = ui::block(c.parent, theme::RAISED);
lbl_off_ = ui::label(btn_off_, Font::BODY, theme::INK);
ui::set_text(lbl_off_, plugin_->text("mode_off"));
lv_obj_center(lbl_off_);
menu_bg_ = ui::block(c.parent, theme::CARD);
lv_obj_set_style_bg_opa(menu_bg_, LV_OPA_80, 0);
lv_obj_add_flag(menu_bg_, LV_OBJ_FLAG_HIDDEN);
for (int i = 0; i < 4; ++i) {
preset_btns_[i] = ui::block(menu_bg_, theme::RAISED);
preset_lbls_[i] = ui::label(preset_btns_[i], Font::ICON, theme::INK);
lv_obj_center(preset_lbls_[i]);
}
lv_obj_remove_flag(menu_bg_, LV_OBJ_FLAG_CLICKABLE);
for (int i = 0; i < 4; ++i) lv_obj_remove_flag(preset_btns_[i], LV_OBJ_FLAG_CLICKABLE);
lv_obj_move_foreground(menu_bg_);
layout();
apply_theme();
} 
    void on_state(JsonObjectConst data) override {
    const char *st = data["state"] | "";
    has_state_ = st[0] != '\0';
    hvac_mode_ = st;
    const char *nm = data["name"] | "";
    if (tile_name_.empty() && nm[0] != '\0') tile_name_ = nm;
    JsonObjectConst a = data["attributes"];
    if (!a.isNull()) {
      if (!a["current_temperature"].isNull()) cur_temp_ = a["current_temperature"] | cur_temp_;
      if (!a["current_humidity"].isNull()) cur_hum_ = a["current_humidity"] | cur_hum_;
      if (!a["temperature"].isNull()) tgt_temp_ = a["temperature"] | tgt_temp_;
      if (!a["min_temp"].isNull()) min_temp_ = a["min_temp"] | min_temp_;
      if (!a["max_temp"].isNull()) max_temp_ = a["max_temp"] | max_temp_;
      hvac_action_ = (a["hvac_action"] | "");
      preset_mode_ = (a["preset_mode"] | "");
      window_open_ = a["window_open"] | false;
    }
    render();
  }

  void on_tick(uint32_t) override { render(); }
  void on_theme() override { apply_theme(); render(); }

      void on_tap() override {
    if (entity_.empty()) return;
    auto pt = tessera::tap_point();
    if (pt.x == -1 || pt.y == -1) return;
    if (menu_open_) {
      static const char *kPresets[4] = {"Eco", "Away", "Home", "Sleep"};
      for (int i = 0; i != 4; ++i) {
        if (hit_in_menu(preset_btns_[i], pt.x, pt.y)) {
          JsonDocument d;
          d["preset_mode"] = kPresets[i];
          tessera::action("climate.set_preset_mode", entity_.c_str(), d.as<JsonObjectConst>());
          break;
        }
      }
      menu_open_ = false;
      render();
      return;
    }
    if (hit(btn_minus_, pt.x, pt.y)) { send_temp(tgt_temp_ - step_); return; }
    if (hit(btn_plus_, pt.x, pt.y)) { send_temp(tgt_temp_ + step_); return; }
    if (hit(btn_heat_, pt.x, pt.y)) { set_mode("heat"); return; }
    if (hit(btn_off_, pt.x, pt.y)) { set_mode("off"); return; }
    if (hit(btn_preset_, pt.x, pt.y)) { menu_open_ = true; render(); return; }
  }
 private:
uint32_t preset_cp(const tessera::Text &p) {
if (p == "Eco") return 0xF032A;
if (p == "Away") return 0xF081C;
if (p == "Sleep") return 0xF04B2;
return 0xF02DC;
}
bool hit(lv_obj_t *obj, int x, int y) {
if (!obj || lv_obj_has_flag(obj, LV_OBJ_FLAG_HIDDEN)) return false;
int ox = lv_obj_get_x(obj), oy = lv_obj_get_y(obj);
return x >= ox && x <= ox + lv_obj_get_width(obj) && y >= oy && y <= oy + lv_obj_get_height(obj);
}
bool hit_in_menu(lv_obj_t *obj, int x, int y) {
if (!obj || !menu_bg_) return false;
int ox = lv_obj_get_x(menu_bg_) + lv_obj_get_x(obj), oy = lv_obj_get_y(menu_bg_) + lv_obj_get_y(obj);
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
void set_mode(const char *m) {
JsonDocument d;
d["hvac_mode"] = m;
tessera::action("climate.set_hvac_mode", entity_.c_str(), d.as<JsonObjectConst>());
}  
static void on_arc_change(lv_event_t *e) {
    auto *self = static_cast<BetterThermostatTile *>(lv_event_get_user_data(e));
    if (!self || self->entity_.empty() || self->menu_open_) return;
    self->dragging_ = true;
    float raw = lv_arc_get_value(self->arc_) / 10.0f;
    self->tgt_temp_ = std::max(self->min_temp_, std::min(self->max_temp_, std::round(raw / self->step_) * self->step_));
    char buf[16];
    snprintf(buf, sizeof(buf), "%.1f°", self->tgt_temp_);
    ui::set_text(self->target_lbl_, buf);
  }

  static void on_arc_release(lv_event_t *e) {
    auto *self = static_cast<BetterThermostatTile *>(lv_event_get_user_data(e));
    if (!self || !self->dragging_) return;
    self->dragging_ = false;
    self->send_temp(self->tgt_temp_);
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
int inner_w = dial_sz - ui::px(40), th = ui::line_height(Font::DIGITS), bh = ui::line_height(Font::BODY);
int cy = dial_y + (dial_sz - bh - th - bh * 2 - ui::px(24)) / 2;
lv_obj_set_size(status_lbl_, inner_w, bh);
lv_obj_set_pos(status_lbl_, (w_ - inner_w) / 2, cy);
lv_obj_set_size(win_icon_, inner_w, th);
lv_obj_set_pos(win_icon_, (w_ - inner_w) / 2, cy - (th - bh) / 2);
lv_obj_set_size(target_lbl_, inner_w, th);
lv_obj_set_pos(target_lbl_, (w_ - inner_w) / 2, cy + bh);
int ic_w = ui::line_height(Font::ICON_SMALL), val_w = ui::px(56), row_w = ic_w + ui::px(4) + val_w, rx = (w_ - row_w) / 2;
lv_obj_set_size(cur_t_icon_, ic_w, bh);
lv_obj_set_pos(cur_t_icon_, rx, cy + bh + th);
lv_obj_set_size(cur_t_lbl_, val_w, bh);
lv_obj_set_pos(cur_t_lbl_, rx + ic_w + ui::px(4), cy + bh + th);
lv_obj_set_size(cur_h_icon_, ic_w, bh);
lv_obj_set_pos(cur_h_icon_, rx, cy + bh * 2 + th);
lv_obj_set_size(cur_h_lbl_, val_w, bh);
lv_obj_set_pos(cur_h_lbl_, rx + ic_w + ui::px(4), cy + bh * 2 + th);
int pm_sz = std::max(ui::mm(7), ui::px(34)), pm_y = dial_y + dial_sz - pm_sz - ui::px(4);
lv_obj_set_size(btn_minus_, pm_sz, pm_sz);
lv_obj_set_pos(btn_minus_, w_ / 2 - pm_sz - ui::px(14), pm_y);
lv_obj_set_size(btn_plus_, pm_sz, pm_sz);
lv_obj_set_pos(btn_plus_, w_ / 2 + ui::px(14), pm_y);
int mw = (w_ - pad * 2 - gap * 2) / 3;
lv_obj_set_size(btn_heat_, mw, btn_h);
lv_obj_set_pos(btn_heat_, pad, bot_y);
lv_obj_set_size(btn_preset_, mw, btn_h);
lv_obj_set_pos(btn_preset_, pad + mw + gap, bot_y);
lv_obj_set_size(btn_off_, mw, btn_h);
lv_obj_set_pos(btn_off_, pad + (mw + gap) * 2, bot_y);
int mw_box = dial_sz - ui::px(24), mh_box = dial_sz / 2;
lv_obj_set_size(menu_bg_, mw_box, mh_box);
lv_obj_set_pos(menu_bg_, (w_ - mw_box) / 2, dial_y + (dial_sz - mh_box) / 2);
int pb_w = (mw_box - gap * 5) / 4, pb_h = mh_box - gap * 2;
for (int i = 0; i < 4; ++i) {
lv_obj_set_size(preset_btns_[i], pb_w, pb_h);
lv_obj_set_pos(preset_btns_[i], gap + i * (pb_w + gap), gap);
}
lv_obj_update_layout(menu_bg_);
}
  void apply_theme() {
ui::set_color(title_, theme::INK);
ui::set_color(status_lbl_, theme::INK_SOFT);
ui::set_color(win_icon_, theme::INK);
ui::set_color(target_lbl_, theme::INK);
ui::set_color(cur_t_icon_, theme::MUTED);
ui::set_color(cur_t_lbl_, theme::MUTED);
ui::set_color(cur_h_icon_, theme::MUTED);
ui::set_color(cur_h_lbl_, theme::MUTED);
lv_obj_set_style_bg_color(arc_, ui::color(theme::INK), LV_PART_KNOB);
lv_obj_set_style_arc_color(arc_, ui::color(theme::TRACK), LV_PART_MAIN);
lv_obj_set_style_bg_color(btn_minus_, ui::color(theme::RAISED), 0);
lv_obj_set_style_bg_color(btn_plus_, ui::color(theme::RAISED), 0);
ui::set_color(lbl_minus_, theme::INK);
ui::set_color(lbl_plus_, theme::INK);
lv_obj_set_style_bg_color(menu_bg_, ui::color(theme::CARD), 0);
}
void render() {
ui::set_text(title_, tile_name_.empty() ? plugin_->text("tile_name") : roomy::plain(tile_name_));
if (entity_.empty() || !has_state_) {
ui::set_text(target_lbl_, "--");
ui::set_text(status_lbl_, plugin_->text("choose_entity"));
return;
}
if (window_open_) {
lv_obj_add_flag(status_lbl_, LV_OBJ_FLAG_HIDDEN);
lv_obj_clear_flag(win_icon_, LV_OBJ_FLAG_HIDDEN);
} else {
lv_obj_add_flag(win_icon_, LV_OBJ_FLAG_HIDDEN);
lv_obj_clear_flag(status_lbl_, LV_OBJ_FLAG_HIDDEN);
ui::set_text(status_lbl_, roomy::plain(hvac_action_.empty() ? hvac_mode_ : hvac_action_));
}
char buf[32];
snprintf(buf, sizeof(buf), "%.1f°", tgt_temp_);
ui::set_font(target_lbl_, ui::covers(buf, Font::DIGITS) ? Font::DIGITS : Font::VALUE);
ui::set_text(target_lbl_, buf);
if (!std::isnan(cur_temp_)) snprintf(buf, sizeof(buf), "%.1f°", cur_temp_);
else snprintf(buf, sizeof(buf), "--");
ui::set_text(cur_t_lbl_, buf);
if (!std::isnan(cur_hum_)) snprintf(buf, sizeof(buf), "%.0f%%", cur_hum_);
else snprintf(buf, sizeof(buf), "--");
ui::set_text(cur_h_lbl_, buf);
if (!dragging_) {
  lv_arc_set_range(arc_, (int)std::round(min_temp_ * 10), (int)std::round(max_temp_ * 10));
  lv_arc_set_value(arc_, (int)std::round(tgt_temp_ * 10));
}
bool heat = hvac_action_ == "heating" || hvac_mode_ == "heat";
    lv_color_t arc_col = ui::tone_color(tessera::Tone::NORMAL, theme::SUBTLE);
    if (preset_mode_ == "Eco") arc_col = ui::tone_color(tessera::Tone::GOOD, theme::SUBTLE);
    else if (preset_mode_ == "Away") arc_col = ui::tone_color(tessera::Tone::BUSY, theme::SUBTLE);
    else if (preset_mode_ == "Home") arc_col = ui::color(theme::INSTRUMENT);
    else if (preset_mode_ == "Sleep") arc_col = ui::tone_color(tessera::Tone::ACCENT, theme::SUBTLE);
    else if (heat) arc_col = ui::tone_color(tessera::Tone::BUSY, theme::SUBTLE);
    lv_obj_set_style_arc_color(arc_, arc_col, LV_PART_INDICATOR);
bool is_heat = hvac_mode_ == "heat", is_off = hvac_mode_ == "off";
lv_obj_set_style_bg_color(btn_heat_, ui::color(is_heat ? theme::ACCENT : theme::RAISED), 0);
ui::set_color(lbl_heat_, is_heat ? theme::ON_ACCENT : theme::INK);
lv_obj_set_style_bg_color(btn_off_, ui::color(is_off ? theme::ACCENT : theme::RAISED), 0);
ui::set_color(lbl_off_, is_off ? theme::ON_ACCENT : theme::INK);
ui::set_text(lbl_preset_, ui::icon(preset_cp(preset_mode_)));
bool has_pr = !preset_mode_.empty() && preset_mode_ != "none";
lv_obj_set_style_bg_color(btn_preset_, ui::color(has_pr ? theme::ACCENT : theme::RAISED), 0);
ui::set_color(lbl_preset_, has_pr ? theme::ON_ACCENT : theme::INK);
if (menu_open_) {
  lv_obj_clear_flag(menu_bg_, LV_OBJ_FLAG_HIDDEN);
  lv_obj_remove_flag(arc_, LV_OBJ_FLAG_CLICKABLE);
} else {
  lv_obj_add_flag(menu_bg_, LV_OBJ_FLAG_HIDDEN);
  lv_obj_add_flag(arc_, LV_OBJ_FLAG_CLICKABLE);
}
static const char *kP[4] = {"Eco", "Away", "Home", "Sleep"};
static const uint32_t kIc[4] = {0xF032A, 0xF081C, 0xF02DC, 0xF04B2};
for (int i = 0; i != 4; ++i) {
bool act = preset_mode_ == kP[i];
lv_obj_set_style_bg_color(preset_btns_[i], ui::color(act ? theme::ACCENT : theme::RAISED), 0);
ui::set_color(preset_lbls_[i], act ? theme::ON_ACCENT : theme::INK);
ui::set_text(preset_lbls_[i], ui::icon(kIc[i]));
}
}
const tessera::Plugin *plugin_;
int w_ = 0, h_ = 0;
float step_ = 0.5f, cur_temp_ = NAN, cur_hum_ = NAN, tgt_temp_ = 20.0f, min_temp_ = 5.0f, max_temp_ = 35.0f;
bool has_state_ = false, window_open_ = false, menu_open_ = false, dynamic_bg_ = true, dragging_ = false;
tessera::Text entity_, tile_name_, hvac_mode_, hvac_action_, preset_mode_;
lv_obj_t *title_{}, *arc_{}, *status_lbl_{}, *win_icon_{}, *target_lbl_{};
lv_obj_t *cur_t_icon_{}, *cur_t_lbl_{}, *cur_h_icon_{}, *cur_h_lbl_{};
lv_obj_t *btn_minus_{}, *lbl_minus_{}, *btn_plus_{}, *lbl_plus_{};
lv_obj_t *btn_heat_{}, *lbl_heat_{}, *btn_preset_{}, *lbl_preset_{}, *btn_off_{}, *lbl_off_{};
lv_obj_t *menu_bg_{}, *preset_btns_[4]{}, *preset_lbls_[4]{};
};
void BetterThermostatPlugin::setup() {
  add_tile("bt_card", [this]() { return new BetterThermostatTile(this); });
}
}  // namespace esphome::better_thermostat
