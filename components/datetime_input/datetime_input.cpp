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
  width_ = c.width;
  title_height_ = ui::line_height(Font::BODY);
  value_height_ = std::max(1, c.height - title_height_);

  title_label_ = ui::label(c.parent, Font::BODY, theme::MUTED);
  value_label_ = ui::text(c.parent, Font::BODY, theme::INK);
  second_label_ = ui::text(c.parent, Font::BODY, theme::INK);
  lv_obj_set_width(title_label_, c.width);
  lv_obj_set_width(value_label_, c.width);
  lv_obj_set_width(second_label_, c.width);
  lv_obj_set_height(value_label_, value_height_);
  lv_obj_set_height(second_label_, value_height_);
  lv_obj_set_pos(value_label_, 0, title_height_);
  lv_obj_add_flag(second_label_, LV_OBJ_FLAG_HIDDEN);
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

  std::string text = message ? plugin_->text(message) : state;
  Font chosen = Font::BODY;
  bool split = false;
  int best_height = 0;
  const size_t space = available_ && value.has_date && value.has_time ? text.find(' ') : std::string::npos;
  if (available_) {
    for (Font font : {Font::VALUE, Font::HEADLINE, Font::TITLE, Font::BODY_LARGE, Font::BODY}) {
      const int line = ui::line_height(font);
      if (line <= 0 || !ui::covers(text, font)) continue;
      const bool single_fits = line <= value_height_ && ui::text_width(text, font) <= width_;
      const bool split_fits = space != std::string::npos && 2 * line <= value_height_ &&
                              ui::text_width(text.substr(0, space), font) <= width_ &&
                              ui::text_width(text.substr(space + 1), font) <= width_;
      if ((single_fits || split_fits) && (line > best_height || (line == best_height && single_fits && split))) {
        chosen = font;
        best_height = line;
        split = !single_fits;
      }
    }
  }
  ui::set_font(value_label_, chosen);
  lv_obj_set_height(value_label_, split ? best_height : value_height_);
  ui::set_text(value_label_, split ? text.substr(0, space) : text);
  if (split) {
    ui::set_font(second_label_, chosen);
    lv_obj_set_height(second_label_, value_height_ - best_height);
    lv_obj_set_pos(second_label_, 0, title_height_ + best_height);
    ui::set_text(second_label_, text.substr(space + 1));
    lv_obj_remove_flag(second_label_, LV_OBJ_FLAG_HIDDEN);
  } else {
    lv_obj_add_flag(second_label_, LV_OBJ_FLAG_HIDDEN);
  }
}

void DatetimeTile::on_theme() {
  ui::set_color(title_label_, theme::MUTED);
  ui::set_color(value_label_, theme::INK);
  ui::set_color(second_label_, theme::INK);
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
  header_ = ui::label(c.parent, Font::BODY, theme::INK);
  message_label_ = ui::label(c.parent, Font::BODY, theme::MUTED);
  selected_day_ = ui::block(c.parent, theme::ACCENT);
  prev_ = ui::block(c.parent, theme::BUTTON);
  next_ = ui::block(c.parent, theme::BUTTON);
  prev_label_ = ui::label(prev_, Font::BODY, theme::INK);
  next_label_ = ui::label(next_, Font::BODY, theme::INK);
  footer_ = ui::block(c.parent, theme::BUTTON);
  footer_label_ = ui::label(footer_, Font::BODY, theme::INK);
  for (auto *label : {header_, message_label_, prev_label_, next_label_, footer_label_})
    lv_obj_set_style_text_align(label, LV_TEXT_ALIGN_CENTER, 0);
  ui::set_text(prev_label_, "<");
  ui::set_text(next_label_, ">");
  for (auto &weekday : weekdays_) {
    weekday = ui::label(c.parent, Font::BODY, theme::MUTED);
    lv_obj_set_style_text_align(weekday, LV_TEXT_ALIGN_CENTER, 0);
  }
  for (auto &cell : cells_) {
    cell = ui::label(c.parent, Font::BODY, theme::INK);
    lv_obj_set_style_text_align(cell, LV_TEXT_ALIGN_CENTER, 0);
  }
  hour_label_ = ui::label(c.parent, Font::BODY, theme::MUTED);
  minute_label_ = ui::label(c.parent, Font::BODY, theme::MUTED);
  lv_obj_set_style_text_align(hour_label_, LV_TEXT_ALIGN_CENTER, 0);
  lv_obj_set_style_text_align(minute_label_, LV_TEXT_ALIGN_CENTER, 0);
  ui::set_text(hour_label_, plugin_->text("hour"));
  ui::set_text(minute_label_, plugin_->text("minute"));

  static const char hours[] =
      "00\n01\n02\n03\n04\n05\n06\n07\n08\n09\n10\n11\n12\n13\n14\n15\n16\n17\n18\n19\n20\n21\n22\n23";
  static const char minutes[] =
      "00\n01\n02\n03\n04\n05\n06\n07\n08\n09\n10\n11\n12\n13\n14\n15\n16\n17\n18\n19"
      "\n20\n21\n22\n23\n24\n25\n26\n27\n28\n29\n30\n31\n32\n33\n34\n35\n36\n37\n38\n39"
      "\n40\n41\n42\n43\n44\n45\n46\n47\n48\n49\n50\n51\n52\n53\n54\n55\n56\n57\n58\n59";
  hour_ = lv_dropdown_create(c.parent);
  minute_ = lv_dropdown_create(c.parent);
  lv_dropdown_set_options_static(hour_, hours);
  lv_dropdown_set_options_static(minute_, minutes);
  lv_dropdown_set_symbol(hour_, nullptr);
  lv_dropdown_set_symbol(minute_, nullptr);
  hour_arrow_ = ui::label(hour_, Font::BODY, theme::INK);
  minute_arrow_ = ui::label(minute_, Font::BODY, theme::INK);
  ui::set_text(hour_arrow_, "v");
  ui::set_text(minute_arrow_, "v");
  lv_obj_align(hour_arrow_, LV_ALIGN_RIGHT_MID, -ui::px(4), 0);
  lv_obj_align(minute_arrow_, LV_ALIGN_RIGHT_MID, -ui::px(4), 0);
  lv_obj_add_event_cb(hour_, time_changed, LV_EVENT_VALUE_CHANGED, this);
  lv_obj_add_event_cb(minute_, time_changed, LV_EVENT_VALUE_CHANGED, this);
  layout();
  on_theme();
  paint();
}

static void show(lv_obj_t *object, bool visible) {
  if (visible) lv_obj_remove_flag(object, LV_OBJ_FLAG_HIDDEN);
  else lv_obj_add_flag(object, LV_OBJ_FLAG_HIDDEN);
}

void DatetimeCard::layout() {
  const int line = ui::line_height(Font::BODY);
  const int gap = ui::px(3);
  header_height_ = std::max(line + 2 * gap, std::min(ui::mm(8), height_ / 6));
  weekday_height_ = line;
  const int footer_height = header_height_;
  footer_top_ = std::max(header_height_ + weekday_height_, height_ - footer_height);
  grid_top_ = header_height_ + weekday_height_;
  grid_height_ = std::max(1, footer_top_ - grid_top_);
  const int key = std::min(width_ / 4, header_height_);
  lv_obj_set_size(prev_, key, header_height_);
  lv_obj_set_pos(next_, width_ - key, 0);
  lv_obj_set_size(next_, key, header_height_);
  for (auto *label : {prev_label_, next_label_}) {
    lv_obj_set_width(label, key);
    lv_obj_set_pos(label, 0, (header_height_ - line) / 2);
  }
  lv_obj_set_width(header_, width_ - 2 * key);
  lv_obj_set_pos(header_, key, (header_height_ - line) / 2);
  lv_obj_set_pos(footer_, 0, footer_top_);
  lv_obj_set_size(footer_, width_, height_ - footer_top_);
  lv_obj_set_width(footer_label_, width_);
  lv_obj_set_pos(footer_label_, 0, std::max(0, (height_ - footer_top_ - line) / 2));
  lv_obj_set_width(message_label_, width_);
  lv_obj_set_pos(message_label_, 0, std::max(0, (height_ - line) / 2));
  for (int i = 0; i < 7; ++i) {
    const int x = width_ * i / 7, w = width_ * (i + 1) / 7 - x;
    lv_obj_set_pos(weekdays_[i], x, header_height_);
    lv_obj_set_width(weekdays_[i], w);
  }
  const int dropdown_width = std::max(1, (width_ - 3 * gap) / 2);
  const int dropdown_height = std::max(header_height_, line + 2 * gap);
  const int time_y = std::max(line + gap, (footer_top_ - dropdown_height + line) / 2);
  lv_obj_set_pos(hour_label_, gap, time_y - line);
  lv_obj_set_pos(minute_label_, 2 * gap + dropdown_width, time_y - line);
  lv_obj_set_width(hour_label_, dropdown_width);
  lv_obj_set_width(minute_label_, dropdown_width);
  lv_obj_set_pos(hour_, gap, time_y);
  lv_obj_set_pos(minute_, 2 * gap + dropdown_width, time_y);
  lv_obj_set_size(hour_, dropdown_width, dropdown_height);
  lv_obj_set_size(minute_, dropdown_width, dropdown_height);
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
    view_year_ = value_.year;
    view_month_ = value_.month;
    year_start_ = 1 + ((view_year_ - 1) / 12) * 12;
    page_ = value_.has_date ? Page::DATE : Page::TIME;
    ready_ = true;
    message_ = changed ? "changed" : nullptr;
  }
  paint();
}

void DatetimeCard::time_changed(lv_event_t *event) {
  auto *card = static_cast<DatetimeCard *>(lv_event_get_user_data(event));
  auto *dropdown = static_cast<lv_obj_t *>(lv_event_get_target(event));
  if (!card->ready_) return;
  if (dropdown == card->hour_) card->value_.hour = lv_dropdown_get_selected(dropdown);
  if (dropdown == card->minute_) card->value_.minute = lv_dropdown_get_selected(dropdown);
  card->message_ = nullptr;
  ui::set_text(card->footer_label_, card->plugin_->text("save"));
}

void DatetimeCard::paint() {
  const bool calendar = ready_ && page_ == Page::DATE;
  const bool years = ready_ && page_ == Page::YEAR;
  const bool time = ready_ && page_ == Page::TIME;
  show(header_, calendar || years);
  show(prev_, calendar || years);
  show(next_, calendar || years);
  show(footer_, ready_ && !years);
  show(hour_label_, time);
  show(minute_label_, time);
  if (!time) {
    lv_dropdown_close(hour_);
    lv_dropdown_close(minute_);
  }
  show(hour_, time);
  show(minute_, time);
  if (time) {
    lv_dropdown_set_selected(hour_, value_.hour);
    lv_dropdown_set_selected(minute_, value_.minute);
  }
  const char *footer_text = calendar && value_.has_time ? "next" : "save";
  if (message_ && std::strcmp(message_, "send_failed") == 0) footer_text = "send_failed";
  ui::set_text(footer_label_, plugin_->text(footer_text));
  ui::set_text(message_label_, message_ ? plugin_->text(message_) : "");
  // Status takes the calendar's place rather than obscuring a selectable day.
  show(message_label_, !ready_);
  if (message_ && ready_) ESP_LOGD(TAG, "%s", plugin_->text(message_));

  for (int i = 0; i < 7; ++i) {
    char key[12];
    std::snprintf(key, sizeof(key), "weekday_%d", i + 1);
    ui::set_text(weekdays_[i], plugin_->text(key));
    show(weekdays_[i], calendar);
  }
  const int first = DateTimeValue::first_weekday(view_year_, view_month_);
  const int days = DateTimeValue::days_in_month(view_year_, view_month_);
  int selected = -1;
  for (int i = 0; i < 42; ++i) {
    const int day = i - first + 1;
    const int year = year_start_ + i;
    const bool visible = calendar ? day >= 1 && day <= days : years && i < 12 && year <= 9999;
    show(cells_[i], visible);
    if (!visible) continue;
    const int cols = calendar ? 7 : 4;
    const int rows = calendar ? 6 : 3;
    const int row = i / cols, col = i % cols;
    const int top = calendar ? grid_top_ : header_height_;
    const int grid_height = calendar ? grid_height_ : footer_top_ - header_height_;
    const int x = width_ * col / cols, w = width_ * (col + 1) / cols - x;
    const int y = top + grid_height * row / rows, h = grid_height * (row + 1) / rows - grid_height * row / rows;
    lv_obj_set_width(cells_[i], w);
    lv_obj_set_pos(cells_[i], x, y + std::max(0, (h - ui::line_height(Font::BODY)) / 2));
    ui::set_text(cells_[i], std::to_string(calendar ? day : year));
    const bool chosen = calendar ? day == value_.day && view_month_ == value_.month && view_year_ == value_.year
                                 : year == value_.year;
    ui::set_color(cells_[i], chosen ? theme::ON_ACCENT : theme::INK);
    if (chosen) {
      selected = i;
      lv_obj_set_pos(selected_day_, x, y);
      lv_obj_set_size(selected_day_, w, h);
    }
  }
  show(selected_day_, selected >= 0);
  if (calendar) {
    char key[12];
    std::snprintf(key, sizeof(key), "month_%d", view_month_);
    ui::set_text(header_, std::string(plugin_->text(key)) + " " + std::to_string(view_year_));
  } else if (years) {
    ui::set_text(header_, std::to_string(year_start_) + " - " + std::to_string(std::min(9999, year_start_ + 11)));
  }
}

void DatetimeCard::on_theme() {
  ui::set_color(header_, theme::INK);
  ui::set_color(message_label_, theme::MUTED);
  ui::set_color(prev_label_, theme::INK);
  ui::set_color(next_label_, theme::INK);
  ui::set_color(footer_label_, theme::INK);
  ui::set_fill(prev_, Tone::NORMAL, theme::BUTTON);
  ui::set_fill(next_, Tone::NORMAL, theme::BUTTON);
  ui::set_fill(footer_, Tone::NORMAL, theme::BUTTON);
  ui::set_fill(selected_day_, Tone::ACCENT, theme::ACCENT);
  ui::set_color(hour_label_, theme::MUTED);
  ui::set_color(minute_label_, theme::MUTED);
  ui::set_color(hour_arrow_, theme::INK);
  ui::set_color(minute_arrow_, theme::INK);
  for (auto *weekday : weekdays_) ui::set_color(weekday, theme::MUTED);
  for (auto *dropdown : {hour_, minute_}) {
    lv_obj_set_style_text_font(dropdown, ui::font(Font::BODY), 0);
    lv_obj_set_style_text_color(dropdown, ui::color(theme::INK), 0);
    lv_obj_set_style_bg_color(dropdown, ui::color(theme::BUTTON), 0);
    lv_obj_t *list = lv_dropdown_get_list(dropdown);
    lv_obj_set_style_text_font(list, ui::font(Font::BODY), 0);
    lv_obj_set_style_text_color(list, ui::color(theme::INK), 0);
    lv_obj_set_style_bg_color(list, ui::color(theme::BUTTON), 0);
    lv_obj_set_style_bg_color(list, ui::color(theme::ACCENT), LV_PART_SELECTED);
    lv_obj_set_style_text_color(list, ui::color(theme::ON_ACCENT), LV_PART_SELECTED);
  }
  paint();
}

void DatetimeCard::on_tap() {
  if (!ready_) return;
  const tessera::Point p = tessera::tap_point();
  if (p.x < 0 || p.x >= width_ || p.y < 0 || p.y >= height_) return;
  if (page_ != Page::YEAR && p.y >= footer_top_) {
    if (page_ == Page::DATE && value_.has_time) {
      page_ = Page::TIME;
      paint();
    } else {
      save();
    }
    return;
  }
  if (page_ == Page::TIME) return;
  if (p.y < header_height_) {
    const int key = std::min(width_ / 4, header_height_);
    const int delta = p.x < key ? -1 : p.x >= width_ - key ? 1 : 0;
    if (page_ == Page::DATE) {
      if (!delta) {
        year_start_ = 1 + ((view_year_ - 1) / 12) * 12;
        page_ = Page::YEAR;
      } else if (DateTimeValue::shift_month(view_year_, view_month_, delta)) {
        value_.year = view_year_;
        value_.month = view_month_;
        value_.day = std::min(value_.day, DateTimeValue::days_in_month(view_year_, view_month_));
      }
    } else if (delta && year_start_ + delta * 12 >= 1 && year_start_ + delta * 12 <= 9999) {
      year_start_ += delta * 12;
    }
  } else if (page_ == Page::DATE && p.y >= grid_top_ && p.y < footer_top_) {
    const int col = ((p.x + 1) * 7 - 1) / width_;
    const int row = ((p.y - grid_top_ + 1) * 6 - 1) / grid_height_;
    const int day = row * 7 + col - DateTimeValue::first_weekday(view_year_, view_month_) + 1;
    if (day >= 1 && day <= DateTimeValue::days_in_month(view_year_, view_month_)) value_.day = day;
  } else if (page_ == Page::YEAR && p.y >= header_height_ && p.y < footer_top_) {
    const int col = ((p.x + 1) * 4 - 1) / width_;
    const int row = ((p.y - header_height_ + 1) * 3 - 1) / (footer_top_ - header_height_);
    const int year = year_start_ + row * 4 + col;
    if (year <= 9999) {
      view_year_ = value_.year = year;
      value_.day = std::min(value_.day, DateTimeValue::days_in_month(year, value_.month));
      page_ = Page::DATE;
    }
  }
  message_ = nullptr;
  paint();
}

bool DatetimeCard::on_back() {
  if (page_ == Page::YEAR || (page_ == Page::TIME && value_.has_date)) {
    page_ = Page::DATE;
    paint();
    return true;
  }
  return false;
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
