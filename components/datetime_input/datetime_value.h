#pragma once

#include <cstdio>
#include <cstring>
#include <string>

namespace esphome::datetime_input {

enum class Field { YEAR, MONTH, DAY, HOUR, MINUTE, SECOND };
enum class DateFormat { DMY_DOT, YMD_DASH, MDY_SLASH, DMY_SLASH };

struct DateTimeValue {
  int year = 1;
  int month = 1;
  int day = 1;
  int hour = 0;
  int minute = 0;
  int second = 0;
  bool has_date = false;
  bool has_time = false;

  static int days_in_month(int year, int month) {
    static constexpr int days[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    if (month == 2 && year % 4 == 0 && (year % 100 != 0 || year % 400 == 0)) return 29;
    return days[month - 1];
  }

  // Monday is zero, matching the calendar's first column.
  static int first_weekday(int year, int month) {
    static constexpr int offsets[] = {0, 3, 2, 5, 0, 3, 5, 1, 4, 6, 2, 4};
    int y = year - (month < 3 ? 1 : 0);
    return (y + y / 4 - y / 100 + y / 400 + offsets[month - 1] + 7) % 7;
  }

  static bool shift_month(int &year, int &month, int delta) {
    if ((year == 1 && month == 1 && delta < 0) || (year == 9999 && month == 12 && delta > 0)) return false;
    month += delta;
    if (month < 1) { month = 12; --year; }
    if (month > 12) { month = 1; ++year; }
    return true;
  }

  static bool digits(const char *s, int length) {
    for (int i = 0; i < length; ++i)
      if (s[i] < '0' || s[i] > '9') return false;
    return true;
  }

  static int number(const char *s, int length) {
    int result = 0;
    for (int i = 0; i < length; ++i) result = result * 10 + s[i] - '0';
    return result;
  }

  bool parse(const char *state, bool date, bool time) {
    if (!state || (!date && !time)) return false;
    const size_t length = std::strlen(state);
    if ((!date && length != 8) || (date && (length < (time ? 16 : 7) || length > (time ? 19 : 10))))
      return false;
    DateTimeValue parsed;
    parsed.has_date = date;
    parsed.has_time = time;
    const size_t date_length = date ? length - (time ? 9 : 0) : 0;
    if (date) {
      const int year_length = static_cast<int>(date_length) - 6;
      if (!digits(state, year_length) || state[year_length] != '-' || !digits(state + year_length + 1, 2) ||
          state[year_length + 3] != '-' || !digits(state + year_length + 4, 2)) return false;
      parsed.year = number(state, year_length);
      parsed.month = number(state + year_length + 1, 2);
      parsed.day = number(state + year_length + 4, 2);
      if (parsed.year < 1 || parsed.month < 1 || parsed.month > 12 || parsed.day < 1 ||
          parsed.day > days_in_month(parsed.year, parsed.month)) return false;
    }
    if (time) {
      const char *t = state + (date ? date_length + 1 : 0);
      if ((date && state[date_length] != ' ') || !digits(t, 2) || t[2] != ':' ||
          !digits(t + 3, 2) || t[5] != ':' || !digits(t + 6, 2)) return false;
      parsed.hour = number(t, 2);
      parsed.minute = number(t + 3, 2);
      parsed.second = number(t + 6, 2);
      if (parsed.hour > 23 || parsed.minute > 59 || parsed.second > 59) return false;
    }
    *this = parsed;
    return true;
  }

  void adjust(Field field, int delta) {
    auto wrap = [delta](int value, int min, int max) {
      value += delta;
      return value < min ? max : value > max ? min : value;
    };
    switch (field) {
      case Field::YEAR: year = wrap(year, 1, 9999); break;
      case Field::MONTH: month = wrap(month, 1, 12); break;
      case Field::DAY: day = wrap(day, 1, days_in_month(year, month)); break;
      case Field::HOUR: hour = wrap(hour, 0, 23); break;
      case Field::MINUTE: minute = wrap(minute, 0, 59); break;
      case Field::SECOND: second = wrap(second, 0, 59); break;
    }
    if (has_date && day > days_in_month(year, month)) day = days_in_month(year, month);
  }

  void format(char *out, size_t size) const {
    if (has_date && has_time)
      std::snprintf(out, size, "%04d-%02d-%02d %02d:%02d:%02d", year, month, day, hour, minute, second);
    else if (has_date)
      std::snprintf(out, size, "%04d-%02d-%02d", year, month, day);
    else
      std::snprintf(out, size, "%02d:%02d:%02d", hour, minute, second);
  }

  void format_date(char *out, size_t size, DateFormat format) const {
    switch (format) {
      case DateFormat::DMY_DOT: std::snprintf(out, size, "%02d.%02d.%04d", day, month, year); break;
      case DateFormat::YMD_DASH: std::snprintf(out, size, "%04d-%02d-%02d", year, month, day); break;
      case DateFormat::MDY_SLASH: std::snprintf(out, size, "%02d/%02d/%04d", month, day, year); break;
      case DateFormat::DMY_SLASH: std::snprintf(out, size, "%02d/%02d/%04d", day, month, year); break;
    }
  }

  std::string format_time(bool twelve_hour, bool seconds, const char *period) const {
    char out[16];
    const int display_hour = twelve_hour ? (hour % 12 == 0 ? 12 : hour % 12) : hour;
    if (seconds)
      std::snprintf(out, sizeof(out), "%02d:%02d:%02d", display_hour, minute, second);
    else
      std::snprintf(out, sizeof(out), "%02d:%02d", display_hour, minute);
    std::string result(out);
    if (twelve_hour) result += std::string(" ") + period;
    return result;
  }

  static int hour_from_12(int selected_hour, bool pm) {
    return selected_hour % 12 + (pm ? 12 : 0);
  }
};

}  // namespace esphome::datetime_input
