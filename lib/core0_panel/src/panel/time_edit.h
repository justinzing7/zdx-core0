// time_edit.h — the time and date editor model (pure). Moved from REMtrak (002 data-model §3) in 010.
// Fields wrap at their limits; any change of month or year clamps the day to the month's length.
#pragma once
#include <core0/core0.h>

namespace panel {

struct TimeEdit {
  enum class Field : uint8_t { Hour, Minute, Year, Month, Day };

  static const int16_t kYearMin = 2025;
  static const int16_t kYearMax = 2099;

  Field   field = Field::Hour;
  int16_t hour = 0, minute = 0, year = 2026, month = 1, day = 1;

  static bool is_leap(int16_t y) { return (y % 4 == 0 && y % 100 != 0) || y % 400 == 0; }
  static uint8_t days_in_month(int16_t y, int16_t m) {
    static const uint8_t kDays[12] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    if (m < 1 || m > 12) return 31;
    return static_cast<uint8_t>(kDays[m - 1] + (m == 2 && is_leap(y) ? 1 : 0));
  }
  static uint8_t hour12(int16_t h) { return static_cast<uint8_t>(h % 12 == 0 ? 12 : h % 12); }
  static bool    is_pm(int16_t h) { return h >= 12; }

  // From the current local time if it is valid, otherwise 2026-01-01 00:00.
  void start(bool valid, core0::epoch_t local) {
    field = Field::Hour;
    if (!valid) {
      hour = minute = 0;
      year = 2026;
      month = day = 1;
      return;
    }
    core0::DateTime dt;
    core0::clock::to_datetime(local, dt);
    hour = dt.hour;
    minute = dt.minute;
    year = static_cast<int16_t>(dt.year < kYearMin ? kYearMin : (dt.year > kYearMax ? kYearMax : dt.year));
    month = dt.month;
    day = dt.day;
    clamp_day();
  }

  void step(int8_t d) {
    switch (field) {
      case Field::Hour: hour = wrap(hour + d, 0, 23); break;
      case Field::Minute: minute = wrap(minute + d, 0, 59); break;
      case Field::Year: year = wrap(year + d, kYearMin, kYearMax); clamp_day(); break;
      case Field::Month: month = wrap(month + d, 1, 12); clamp_day(); break;
      case Field::Day: day = wrap(day + d, 1, days_in_month(year, month)); break;
    }
  }

  // Next field. Returns true when moving past Day, which means "confirm".
  bool next() {
    if (field == Field::Day) return true;
    field = static_cast<Field>(static_cast<uint8_t>(field) + 1);
    return false;
  }

  core0::DateTime to_datetime() const {
    const core0::DateTime dt = {static_cast<uint16_t>(year), static_cast<uint8_t>(month), static_cast<uint8_t>(day),
                                static_cast<uint8_t>(hour),  static_cast<uint8_t>(minute), 0, 0};
    return dt;
  }

 private:
  static int16_t wrap(int v, int lo, int hi) {
    const int span = hi - lo + 1;
    int r = (v - lo) % span;
    if (r < 0) r += span;
    return static_cast<int16_t>(lo + r);
  }
  void clamp_day() {
    const uint8_t dim = days_in_month(year, month);
    if (day > dim) day = dim;
    if (day < 1) day = 1;
  }
};

}  // namespace panel
