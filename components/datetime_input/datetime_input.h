#pragma once

#include "datetime_value.h"
#include "esphome/core/component.h"
#include "esphome/components/smart_display/plugin_api.h"

namespace esphome::datetime_input {

class DatetimeInput : public Component, public tessera::Plugin {
 public:
  void setup() override;
  float get_setup_priority() const override { return setup_priority::DATA; }
};

class DatetimeTile : public tessera::Tile {
 public:
  explicit DatetimeTile(const tessera::Plugin *plugin) : plugin_(plugin) {}
  void create(const tessera::TileContext &c) override;
  void on_state(JsonObjectConst data) override;
  void on_theme() override;
  void on_tap() override;

 private:
  const tessera::Plugin *plugin_;
  tessera::Text entity_, title_;
  int tile_ = -1;
  bool available_ = false;
  lv_obj_t *title_label_{}, *value_label_{};
};

class DatetimeCard : public tessera::Card {
 public:
  explicit DatetimeCard(const tessera::Plugin *plugin) : plugin_(plugin) {}
  void open(const tessera::CardContext &c) override;
  void on_state(JsonObjectConst data) override;
  void on_theme() override;
  void on_tap() override;

 private:
  void paint();
  void save();
  Field field() const;
  int field_count() const;

  const tessera::Plugin *plugin_;
  tessera::Text entity_;
  DateTimeValue value_;
  char source_[20] = "";
  int selected_ = 0, width_ = 0, height_ = 0;
  bool ready_ = false;
  const char *message_ = "waiting";
  lv_obj_t *field_label_{}, *value_label_{}, *message_label_{};
  lv_obj_t *blocks_[5]{}, *labels_[5]{};
};

}  // namespace esphome::datetime_input
