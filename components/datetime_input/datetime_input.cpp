#include "datetime_input.h"

#include "esphome/core/log.h"
#include "esphome/components/smart_display/tile_icon_names.h"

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

static tessera::CardColor card_color(const std::string &name) {
  if (name == "red") return tessera::CardColor::RED;
  if (name == "orange") return tessera::CardColor::ORANGE;
  if (name == "yellow") return tessera::CardColor::YELLOW;
  if (name == "green") return tessera::CardColor::GREEN;
  if (name == "mint") return tessera::CardColor::MINT;
  if (name == "blue") return tessera::CardColor::BLUE;
  if (name == "purple") return tessera::CardColor::PURPLE;
  if (name == "pink") return tessera::CardColor::PINK;
  if (name == "gray") return tessera::CardColor::GRAY;
  if (name != "none") ESP_LOGW(TAG, "Unknown pastel color '%s'", name.c_str());
  return tessera::CardColor::NONE;
}

void DatetimeTile::create(const tessera::TileContext &c) {
  entity_ = roomy::text(std::string(c.entity ? c.entity : ""));
  title_ = roomy::text(std::string(c.name ? c.name : ""));
  custom_text_ = roomy::text(std::string(c.options["custom_text"] | ""));
  tile_ = c.tile;
  height_ = c.height;
  line_height_ = ui::line_height(Font::BODY);
  const std::string date_format = c.options["date_format"] | "dmy_dot";
  if (date_format == "ymd_dash") date_format_ = DateFormat::YMD_DASH;
  else if (date_format == "mdy_slash") date_format_ = DateFormat::MDY_SLASH;
  else if (date_format == "dmy_slash") date_format_ = DateFormat::DMY_SLASH;
  twelve_hour_ = std::strcmp(c.options["time_format"] | "24", "12") == 0;
  seconds_ = c.options["seconds"] | false;
  large_ = std::strcmp(c.options["display"] | "name_value", "large") == 0;
  const std::string subtitle = c.options["second_line"] | "automatic";
  custom_subtitle_ = subtitle == "custom";
  show_subtitle_ = custom_subtitle_ && !custom_text_.empty() && height_ >= line_height_ * 3;
  roll_name_ = c.options["roll_name"] | false;
  roll_second_ = c.options["roll_second"] | false;
  view_only_ = std::strcmp(c.options["tap"] | "automatic", "view_only") == 0;

  std::string icon_name = c.options["icon_choice"] | "legacy";
  if (icon_name == "legacy") icon_name = c.options["icon"] | "";
  else if (icon_name == "none") icon_name.clear();
  if (icon_name.compare(0, 4, "mdi:") == 0) icon_name.erase(0, 4);
  const uint32_t icon = icon_name.empty() ? 0 : tile_icon::named(icon_name);
  if (!icon_name.empty() && !icon) ESP_LOGW(TAG, "Icon '%s' is not in Tessera's screen font", icon_name.c_str());
  const std::string glyph = ui::icon(icon);
  if (icon && ui::covers(glyph, Font::ICON_SMALL) && ui::line_height(Font::ICON_SMALL) <= height_)
    text_x_ = ui::text_width(glyph, Font::ICON_SMALL) + ui::px(4);
  else if (icon)
    ESP_LOGW(TAG, "Icon '%s' cannot be displayed on this tile", icon_name.c_str());
  width_ = std::max(1, c.width - text_x_);
  std::string color = c.options["pastel_color"] | "legacy";
  if (color == "legacy") color = (c.options["pastel"] | false) ? "blue" : "none";
  ui::set_card_color(card_color(color));

  title_label_ = ui::label(c.parent, Font::BODY, theme::MUTED);
  value_label_ = ui::text(c.parent, Font::BODY, theme::INK);
  second_label_ = ui::text(c.parent, Font::BODY, theme::INK);
  subtitle_label_ = ui::label(c.parent, Font::BODY, theme::MUTED);
  icon_label_ = ui::label(c.parent, Font::ICON_SMALL, theme::INK);
  for (auto *label : {title_label_, value_label_, second_label_, subtitle_label_})
    lv_obj_set_width(label, width_);
  lv_obj_set_pos(title_label_, text_x_, 0);
  lv_obj_set_pos(value_label_, text_x_, line_height_);
  lv_obj_set_width(icon_label_, text_x_);
  ui::set_text(icon_label_, text_x_ ? glyph : "");
  ui::marquee(title_label_, roll_name_);
  ui::marquee(subtitle_label_, roll_second_);
  if (!show_subtitle_) lv_obj_add_flag(subtitle_label_, LV_OBJ_FLAG_HIDDEN);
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
  const std::string title = title_.empty() ? std::string(name) : roomy::plain(title_);
  ui::set_text(title_label_, title);
  ui::set_text(subtitle_label_, roomy::plain(custom_text_));

  char date[16] = "", time[20] = "";
  if (available_ && value.has_date) value.format_date(date, sizeof(date), date_format_);
  if (available_ && value.has_time) value.format_time(time, sizeof(time), twelve_hour_, seconds_);
  std::string text = message ? plugin_->text(message)
                             : std::string(date) + (value.has_date && value.has_time ? " " : "") + time;
  const int value_top = line_height_;
  const int value_height = std::max(1, height_ - value_top - (show_subtitle_ ? line_height_ : 0));
  Font chosen = Font::BODY;
  bool split = false;
  int best_height = 0;
  const size_t space = available_ && value.has_date && value.has_time ? std::strlen(date) : std::string::npos;
  if (available_) {
    for (Font font : {Font::VALUE, Font::HEADLINE, Font::TITLE, Font::BODY_LARGE, Font::BODY}) {
      if (!large_ && font != Font::BODY) continue;
      const int line = ui::line_height(font);
      if (line <= 0 || !ui::covers(text, font)) continue;
      const bool single_fits = line <= value_height && ui::text_width(text, font) <= width_;
      const bool split_fits = space != std::string::npos && 2 * line <= value_height &&
                              ui::text_width(text.substr(0, space), font) <= width_ &&
                              ui::text_width(text.substr(space + 1), font) <= width_;
      if ((single_fits || split_fits) && (line > best_height || (line == best_height && single_fits && split))) {
        chosen = font;
        best_height = line;
        split = !single_fits;
      }
    }
  }
  ui::marquee(value_label_, roll_second_ && !show_subtitle_ && !split);
  ui::set_font(value_label_, chosen);
  lv_obj_set_height(value_label_, best_height ? best_height : std::min(line_height_, value_height));
  ui::set_text(value_label_, split ? text.substr(0, space) : text);
  if (split) {
    ui::set_font(second_label_, chosen);
    lv_obj_set_height(second_label_, best_height);
    lv_obj_set_pos(second_label_, text_x_, value_top + best_height);
    ui::set_text(second_label_, text.substr(space + 1));
    lv_obj_remove_flag(second_label_, LV_OBJ_FLAG_HIDDEN);
  } else {
    lv_obj_add_flag(second_label_, LV_OBJ_FLAG_HIDDEN);
  }
  const int used_height = best_height ? best_height * (split ? 2 : 1) : std::min(line_height_, value_height);
  lv_obj_set_pos(subtitle_label_, text_x_, value_top + std::min(value_height, used_height));
}

void DatetimeTile::on_theme() {
  ui::set_color(title_label_, theme::MUTED);
  ui::set_color(value_label_, theme::INK);
  ui::set_color(second_label_, theme::INK);
  ui::set_color(subtitle_label_, theme::MUTED);
  ui::set_color(icon_label_, theme::INK);
}

void DatetimeTile::on_tap() {
  if (!available_ || view_only_) return;
  if (!plugin_->open_editor(roomy::plain(entity_), tile_, twelve_hour_))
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
  period_label_ = ui::label(c.parent, Font::BODY, theme::MUTED);
  lv_obj_set_style_text_align(hour_label_, LV_TEXT_ALIGN_CENTER, 0);
  lv_obj_set_style_text_align(minute_label_, LV_TEXT_ALIGN_CENTER, 0);
  lv_obj_set_style_text_align(period_label_, LV_TEXT_ALIGN_CENTER, 0);
  ui::set_text(hour_label_, plugin_->text("hour"));
  ui::set_text(minute_label_, plugin_->text("minute"));
  ui::set_text(period_label_, "AM / PM");

  static const char hours[] =
      "00\n01\n02\n03\n04\n05\n06\n07\n08\n09\n10\n11\n12\n13\n14\n15\n16\n17\n18\n19\n20\n21\n22\n23";
  static const char hours12[] = "12\n01\n02\n03\n04\n05\n06\n07\n08\n09\n10\n11";
  static const char minutes[] =
      "00\n01\n02\n03\n04\n05\n06\n07\n08\n09\n10\n11\n12\n13\n14\n15\n16\n17\n18\n19"
      "\n20\n21\n22\n23\n24\n25\n26\n27\n28\n29\n30\n31\n32\n33\n34\n35\n36\n37\n38\n39"
      "\n40\n41\n42\n43\n44\n45\n46\n47\n48\n49\n50\n51\n52\n53\n54\n55\n56\n57\n58\n59";
  hour_ = lv_dropdown_create(c.parent);
  minute_ = lv_dropdown_create(c.parent);
  period_ = lv_dropdown_create(c.parent);
  lv_dropdown_set_options_static(hour_, twelve_hour_ ? hours12 : hours);
  lv_dropdown_set_options_static(minute_, minutes);
  lv_dropdown_set_options_static(period_, "AM\nPM");
  lv_dropdown_set_symbol(hour_, nullptr);
  lv_dropdown_set_symbol(minute_, nullptr);
  lv_dropdown_set_symbol(period_, nullptr);
  hour_arrow_ = ui::label(hour_, Font::BODY, theme::INK);
  minute_arrow_ = ui::label(minute_, Font::BODY, theme::INK);
  period_arrow_ = ui::label(period_, Font::BODY, theme::INK);
  ui::set_text(hour_arrow_, "v");
  ui::set_text(minute_arrow_, "v");
  ui::set_text(period_arrow_, "v");
  lv_obj_align(hour_arrow_, LV_ALIGN_RIGHT_MID, -ui::px(4), 0);
  lv_obj_align(minute_arrow_, LV_ALIGN_RIGHT_MID, -ui::px(4), 0);
  lv_obj_align(period_arrow_, LV_ALIGN_RIGHT_MID, -ui::px(4), 0);
  lv_obj_add_event_cb(hour_, time_changed, LV_EVENT_VALUE_CHANGED, this);
  lv_obj_add_event_cb(minute_, time_changed, LV_EVENT_VALUE_CHANGED, this);
  lv_obj_add_event_cb(period_, time_changed, LV_EVENT_VALUE_CHANGED, this);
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
  const int count = twelve_hour_ ? 3 : 2;
  const int dropdown_width = std::max(1, (width_ - (count + 1) * gap) / count);
  const int dropdown_height = std::max(header_height_, line + 2 * gap);
  const int time_y = std::max(line + gap, (footer_top_ - dropdown_height + line) / 2);
  lv_obj_set_pos(hour_label_, gap, time_y - line);
  lv_obj_set_pos(minute_label_, 2 * gap + dropdown_width, time_y - line);
  lv_obj_set_pos(period_label_, 3 * gap + 2 * dropdown_width, time_y - line);
  lv_obj_set_width(hour_label_, dropdown_width);
  lv_obj_set_width(minute_label_, dropdown_width);
  lv_obj_set_width(period_label_, dropdown_width);
  lv_obj_set_pos(hour_, gap, time_y);
  lv_obj_set_pos(minute_, 2 * gap + dropdown_width, time_y);
  lv_obj_set_pos(period_, 3 * gap + 2 * dropdown_width, time_y);
  lv_obj_set_size(hour_, dropdown_width, dropdown_height);
  lv_obj_set_size(minute_, dropdown_width, dropdown_height);
  lv_obj_set_size(period_, dropdown_width, dropdown_height);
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
  if (dropdown == card->hour_) {
    const int selected = lv_dropdown_get_selected(dropdown);
    card->value_.hour = card->twelve_hour_ ? DateTimeValue::hour_from_12(selected, card->value_.hour >= 12) : selected;
  }
  if (dropdown == card->minute_) card->value_.minute = lv_dropdown_get_selected(dropdown);
  if (dropdown == card->period_)
    card->value_.hour = DateTimeValue::hour_from_12(card->value_.hour, lv_dropdown_get_selected(dropdown) == 1);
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
  show(period_label_, time && twelve_hour_);
  if (!time) {
    lv_dropdown_close(hour_);
    lv_dropdown_close(minute_);
    lv_dropdown_close(period_);
  }
  show(hour_, time);
  show(minute_, time);
  show(period_, time && twelve_hour_);
  if (time) {
    lv_dropdown_set_selected(hour_, twelve_hour_ ? value_.hour % 12 : value_.hour);
    lv_dropdown_set_selected(minute_, value_.minute);
    lv_dropdown_set_selected(period_, value_.hour >= 12 ? 1 : 0);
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
  ui::set_color(period_label_, theme::MUTED);
  ui::set_color(hour_arrow_, theme::INK);
  ui::set_color(minute_arrow_, theme::INK);
  ui::set_color(period_arrow_, theme::INK);
  for (auto *weekday : weekdays_) ui::set_color(weekday, theme::MUTED);
  for (auto *dropdown : {hour_, minute_, period_}) {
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
  add_card("editor", [this]() { return new DatetimeCard(this, editor_twelve_hour_); }, true);
}

bool DatetimeInput::open_editor(const std::string &entity, int tile, bool twelve_hour) {
  editor_twelve_hour_ = twelve_hour;
  const bool opened = tessera::open_card(plugin_id(), "editor", entity, tile);
  editor_twelve_hour_ = false;
  return opened;
}

}  // namespace esphome::datetime_input
