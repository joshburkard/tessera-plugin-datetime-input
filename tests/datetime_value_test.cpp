#include "../components/datetime_input/datetime_value.h"

#include <cassert>
#include <cstring>

using esphome::datetime_input::DateTimeValue;
using esphome::datetime_input::Field;

static void is(const DateTimeValue &value, const char *expected) {
  char text[20];
  value.format(text, sizeof(text));
  assert(std::strcmp(text, expected) == 0);
}

int main() {
  DateTimeValue value;
  assert(value.parse("2024-02-29", true, false));
  value.adjust(Field::YEAR, 1);
  is(value, "2025-02-28");
  assert(value.parse("2024-01-31", true, false));
  value.adjust(Field::MONTH, 1);
  is(value, "2024-02-29");
  value.adjust(Field::DAY, 1);
  is(value, "2024-02-01");
  assert(value.parse("23:59:37", false, true));
  value.adjust(Field::MINUTE, 1);
  is(value, "23:00:37");
  value.adjust(Field::HOUR, 1);
  is(value, "00:00:37");
  assert(value.parse("2026-12-22 07:30:15", true, true));
  value.adjust(Field::SECOND, -1);
  is(value, "2026-12-22 07:30:14");
  assert(!value.parse("2023-02-29", true, false));
  assert(!value.parse("1900-02-29", true, false));
  assert(value.parse("2000-02-29", true, false));
  assert(value.parse("1-01-01 07:30:15", true, true));
  is(value, "0001-01-01 07:30:15");
  assert(value.parse("999-12-31", true, false));
  is(value, "0999-12-31");
  assert(!value.parse("0-01-01", true, false));
  assert(!value.parse("2026-13-01", true, false));
  assert(!value.parse("24:00:00", false, true));
  assert(!value.parse("07:30", false, true));
  assert(!value.parse("2026-12-22T07:30:15", true, true));
  assert(!value.parse("2026-12-22", false, false));
}
