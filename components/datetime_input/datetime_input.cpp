#include "datetime_input.h"

#include "esphome/core/log.h"

#include <algorithm>
#include <cstdio>
#include <cstring>
#include <string>

namespace esphome::datetime_input {

namespace ui = tessera::ui;
using tessera::Font;
using tessera::Tone;

static const char *const TAG = "datetime_input";

static bool read_value(JsonObjectConst data, DateTimeValue &value) {
  JsonObjectConst attributes = data["attributes"].as<JsonObjectConst>();
  if (!attributes["has_date"].is<bool>() || !attributes["has_time"].is<bool>()) return false;
  return value.parse(data["state"] | "", attributes["has_date"].as<bool>(), attributes["has_time"].as<bool>());
}

void DatetimeTile::create(const tessera::TileContext &c) {
  entity_ = roomy::text(std::string(c.entity ? c.entity : ""));
  title_ = roomy::text(std::string(c.name ? c.name : ""));
  tile_ = c.tile;

  title_label_ = ui::label(c.parent, Font::BODY, theme::MUTED);
  value_label_ = ui::text(c.parent, Font::BODY, theme::INK);
  lv_obj_set_width(title_label_, c.width);
  lv_obj_set_width(value_label_, c.width);
  lv_obj_set_height(value_label_, std::max(1, c.height - ui::line_height(Font::BODY)));
  lv_obj_set_pos(value_label_, 0, ui::line_height(Font::BODY));
}

void DatetimeTile::on_state(JsonObjectConst data) {
  DateTimeValue value;
  const char *state = data["state"] | "";
  const char *name = data["name"] | "";
  const char *message = nullptr;
  if (entity_.empty() || std::strcmp(data["wait"] | "", "wrong_entity") == 0)
    message = "choose_entity";
  else if (!*state)
    message = "waiting";
  else if (std::strcmp(state, "unknown") == 0 || std::strcmp(state, "unavailable") == 0)
    message = "unavailable";
  else if (!read_value(data, value))
    message = "invalid";
  available_ = message == nullptr;
  ui::set_text(title_label_, title_.empty() ? std::string(name) : roomy::plain(title_));
  ui::set_text(value_label_, message ? plugin_->text(message) : state);
}

void DatetimeTile::on_theme() {
  ui::set_color(title_label_, theme::MUTED);
  ui::set_color(value_label_, theme::INK);
}

void DatetimeTile::on_tap() {
  if (!available_) return;
  if (!tessera::open_card(plugin_->plugin_id(), "editor", roomy::plain(entity_), tile_))
    ESP_LOGW(TAG, "Could not open date/time editor");
}

void DatetimeCard::open(const tessera::CardContext &c) {
  entity_ = roomy::text(std::string(c.entity ? c.entity : ""));
  width_ = c.width;
  height_ = c.height;
  const int line = ui::line_height(Font::BODY);
  const int gap = ui::px(4);
  const int row = std::max(1, (height_ - 2 * line - 4 * gap) / 3);
  const int key_width = std::min(width_ / 3, std::max(ui::mm(10), row));
  const int y = line + gap;

  value_label_ = ui::label(c.parent, Font::BODY, theme::INK);
  lv_obj_set_width(value_label_, width_);
  lv_obj_set_style_text_align(value_label_, LV_TEXT_ALIGN_CENTER, 0);

  field_label_ = ui::label(c.parent, Font::BODY, theme::INK);
  lv_obj_set_width(field_label_, std::max(1, width_ - 2 * key_width));
  lv_obj_set_pos(field_label_, key_width, y + (row - line) / 2);
  lv_obj_set_style_text_align(field_label_, LV_TEXT_ALIGN_CENTER, 0);

  message_label_ = ui::label(c.parent, Font::BODY, theme::MUTED);
  lv_obj_set_width(message_label_, width_);
  lv_obj_set_pos(message_label_, 0, height_ - line);
  lv_obj_set_style_text_align(message_label_, LV_TEXT_ALIGN_CENTER, 0);

  const char *words[] = {"<", ">", "-", "+", plugin_->text("save")};
  for (int i = 0; i < 5; ++i) {
    blocks_[i] = ui::block(c.parent, theme::BUTTON);
    labels_[i] = ui::label(blocks_[i], Font::BODY, theme::INK);
    const int w = i == 4 ? width_ : key_width;
    const int x = i == 1 || i == 3 ? width_ - key_width : 0;
    const int top = y + (i < 2 ? 0 : i < 4 ? row + gap : 2 * (row + gap));
    lv_obj_set_pos(blocks_[i], x, top);
    lv_obj_set_size(blocks_[i], w, row);
    lv_obj_set_width(labels_[i], w);
    lv_obj_set_style_text_align(labels_[i], LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_set_pos(labels_[i], 0, (row - line) / 2);
    ui::set_text(labels_[i], words[i]);
  }
  paint();
}

void DatetimeCard::on_state(JsonObjectConst data) {
  DateTimeValue incoming;
  const char *state = data["state"] | "";
  if (!*state) {
    ready_ = false;
    message_ = "waiting";
  } else if (std::strcmp(state, "unavailable") == 0 || std::strcmp(state, "unknown") == 0) {
    ready_ = false;
    message_ = "unavailable";
  } else if (!read_value(data, incoming)) {
    ready_ = false;
    message_ = "invalid";
  } else if (!ready_ || std::strcmp(source_, state) != 0 ||
             value_.has_date != incoming.has_date || value_.has_time != incoming.has_time) {
    const bool changed = *source_ != '\0';
    value_ = incoming;
    std::snprintf(source_, sizeof(source_), "%s", state);
    selected_ = 0;
    ready_ = true;
    message_ = changed ? "changed" : nullptr;
  }
  paint();
}

int DatetimeCard::field_count() const {
  return (value_.has_date ? 3 : 0) + (value_.has_time ? 3 : 0);
}

Field DatetimeCard::field() const {
  const int offset = value_.has_date ? 0 : 3;
  return static_cast<Field>(selected_ + offset);
}

void DatetimeCard::paint() {
  char text[20] = "";
  if (ready_) value_.format(text, sizeof(text));
  ui::set_text(value_label_, text);
  static const char *const fields[] = {"year", "month", "day", "hour", "minute", "second"};
  ui::set_text(field_label_, ready_ ? plugin_->text(fields[static_cast<int>(field())]) : "");
  ui::set_text(message_label_, message_ ? plugin_->text(message_) : "");
  for (int i = 0; i < 5; ++i) {
    ui::set_fill(blocks_[i], Tone::NORMAL, theme::BUTTON);
    ui::set_color(labels_[i], ready_ ? theme::INK : theme::MUTED);
  }
}

void DatetimeCard::on_theme() {
  ui::set_color(value_label_, theme::INK);
  ui::set_color(field_label_, theme::INK);
  ui::set_color(message_label_, theme::MUTED);
  paint();
}

void DatetimeCard::on_tap() {
  if (!ready_) return;
  const tessera::Point p = tessera::tap_point();
  const int line = ui::line_height(Font::BODY);
  const int gap = ui::px(4);
  const int row = std::max(1, (height_ - 2 * line - 4 * gap) / 3);
  const int key_width = std::min(width_ / 3, std::max(ui::mm(10), row));
  const int y = p.y - line - gap;
  if (p.x < 0 || p.x >= width_ || y < 0) return;
  if (y < row) {
    if (p.x < key_width) selected_ = (selected_ + field_count() - 1) % field_count();
    else if (p.x >= width_ - key_width) selected_ = (selected_ + 1) % field_count();
    else return;
  } else if (y >= row + gap && y < 2 * row + gap) {
    if (p.x < key_width) value_.adjust(field(), -1);
    else if (p.x >= width_ - key_width) value_.adjust(field(), 1);
    else return;
  } else if (y >= 2 * (row + gap) && y < 3 * row + 2 * gap) {
    save();
    return;
  } else {
    return;
  }
  message_ = nullptr;
  paint();
}

void DatetimeCard::save() {
  char text[20];
  value_.format(text, sizeof(text));
  JsonDocument fields;
  fields[value_.has_date && value_.has_time ? "datetime" : value_.has_date ? "date" : "time"] = text;
  if (tessera::action("input_datetime.set_datetime", roomy::plain(entity_), fields.as<JsonVariantConst>())) {
    tessera::close_card();
  } else {
    ESP_LOGW(TAG, "Could not send input_datetime.set_datetime for %s", entity_.c_str());
    message_ = "send_failed";
    paint();
  }
}

void DatetimeInput::setup() {
  add_tile("datetime", [this]() { return new DatetimeTile(this); });
  add_card("editor", [this]() { return new DatetimeCard(this); }, true);
}

}  // namespace esphome::datetime_input
