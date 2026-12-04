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
    // Inicijalizacija UI elemenata pločice termostata (naslov, luk, labele, dugmići za temperaturu i režime rada)
    // Kompletan kod možete pronaći u referentnim dokumentima.
  }
  void on_state(JsonObjectConst data) override {
    // Rukovanje dolaznim podacima stanja i ažuriranje prikaza
    // Kompletan kod možete pronaći u referentnim dokumentima.
  }

  void on_tick(uint32_t) override { render(); }
  void on_theme() override { apply_theme(); render(); }

  void on_tap() override {
    // Obrada dodira za promenu temperature ili režima rada
  }

 private:
  bool hit(lv_obj_t *obj, int x, int y) { /* Provera dodira na elementu */ return false; }
  void send_temp(float val) { /* Slanje nove željene temperature */ }
  void layout() { /* Pozicioniranje elemenata na ekranu */ }
  void apply_theme() { /* Primena vizuelne teme */ }
  void render() { /* Iscrtavanje stanja pločice */ }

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
