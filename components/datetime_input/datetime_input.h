#pragma once

#include "datetime_value.h"
#include "esphome/core/component.h"
#include "esphome/components/smart_display/plugin_api.h"

namespace esphome::datetime_input {

class DatetimeInput : public Component, public tessera::Plugin {
 public:
  void setup() override;
  float get_setup_priority() const override { return setup_priority::DATA; }
  bool open_editor(const std::string &entity, int tile, bool twelve_hour);

 private:
  // CardContext has no tile options; open_card constructs the card synchronously.
  bool editor_twelve_hour_ = false;
};

class DatetimeTile : public tessera::Tile {
 public:
  explicit DatetimeTile(DatetimeInput *plugin) : plugin_(plugin) {}
  void create(const tessera::TileContext &c) override;
  void on_state(JsonObjectConst data) override;
  void on_theme() override;
  void on_tap() override;

 private:
  DatetimeInput *plugin_;
  tessera::Text entity_, title_, custom_text_;
  DateFormat date_format_ = DateFormat::DMY_DOT;
  int tile_ = -1, width_ = 0, height_ = 0, text_x_ = 0, line_height_ = 0;
  bool available_ = false, twelve_hour_ = false, seconds_ = false, large_ = false;
  bool show_subtitle_ = false, custom_subtitle_ = false, roll_name_ = false, roll_second_ = false, view_only_ = false;
  lv_obj_t *title_label_{}, *value_label_{}, *second_label_{}, *subtitle_label_{}, *icon_label_{};
};

class DatetimeCard : public tessera::Card {
 public:
  DatetimeCard(const tessera::Plugin *plugin, bool twelve_hour) : plugin_(plugin), twelve_hour_(twelve_hour) {}
  void open(const tessera::CardContext &c) override;
  void on_state(JsonObjectConst data) override;
  void on_theme() override;
  void on_tap() override;
  bool on_back() override;

 private:
  enum class Page { DATE, YEAR, TIME };
  static void time_changed(lv_event_t *event);
  void layout();
  void paint();
  void save();

  const tessera::Plugin *plugin_;
  tessera::Text entity_;
  DateTimeValue value_;
  char source_[20] = "";
  int width_ = 0, height_ = 0, view_year_ = 1, view_month_ = 1, year_start_ = 1;
  int header_height_ = 0, weekday_height_ = 0, grid_top_ = 0, grid_height_ = 0, footer_top_ = 0;
  Page page_ = Page::DATE;
  bool ready_ = false, twelve_hour_ = false;
  const char *message_ = "waiting";
  lv_obj_t *header_{}, *message_label_{}, *selected_day_{}, *footer_{}, *footer_label_{};
  lv_obj_t *prev_{}, *next_{}, *prev_label_{}, *next_label_{};
  lv_obj_t *weekdays_[7]{}, *cells_[42]{};
  lv_obj_t *hour_label_{}, *minute_label_{}, *hour_{}, *minute_{}, *hour_arrow_{}, *minute_arrow_{};
  lv_obj_t *period_label_{}, *period_{}, *period_arrow_{};
};

}  // namespace esphome::datetime_input
