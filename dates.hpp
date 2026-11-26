#pragma once

// Небольшие helpers для работы с датами в формате YYYY-MM-DD.

#include <ctime>
#include <string>

inline bool parseYmd(const std::string& s, int& y, int& m, int& d) {
  if (s.size() != 10 || s[4] != '-' || s[7] != '-') return false;
  try {
    y = std::stoi(s.substr(0, 4));
    m = std::stoi(s.substr(5, 2));
    d = std::stoi(s.substr(8, 2));
  } catch (...) {
    return false;
  }
  if (m < 1 || m > 12 || d < 1 || d > 31) return false;
  return true;
}

inline std::tm ymdToTm(int y, int m, int d) {
  std::tm tm{};
  tm.tm_year = y - 1900;
  tm.tm_mon = m - 1;
  tm.tm_mday = d;
  tm.tm_hour = 0;
  tm.tm_min = 0;
  tm.tm_sec = 0;
  return tm;
}

inline std::string tmToYmd(const std::tm& tm) {
  char buf[16];
  std::snprintf(buf, sizeof(buf), "%04d-%02d-%02d", tm.tm_year + 1900,
                tm.tm_mon + 1, tm.tm_mday);
  return buf;
}

// Сегодня в полночь как time_t.
inline std::time_t todayMidnight() {
  std::time_t now = std::time(nullptr);
  std::tm tm = *std::localtime(&now);
  tm.tm_hour = 0;
  tm.tm_min = 0;
  tm.tm_sec = 0;
  return std::mktime(&tm);
}

inline std::string todayYmd() {
  std::time_t now = std::time(nullptr);
  std::tm tm = *std::localtime(&now);
  return tmToYmd(tm);
}

// Сколько дней от даты до сегодня: +N = через N дней, 0 = сегодня, -N = назад.
inline int daysUntil(const std::string& date) {
  int y, m, d;
  if (!parseYmd(date, y, m, d)) return 0;
  std::tm tm = ymdToTm(y, m, d);
  std::time_t t = std::mktime(&tm);
  return static_cast<int>(std::difftime(t, todayMidnight()) / 86400.0);
}

// Сколько дней прошло с даты до сегодня.
inline int daysFromToday(const std::string& date) {
  int y, m, d;
  if (!parseYmd(date, y, m, d)) return 0;
  std::tm tm = ymdToTm(y, m, d);
  std::time_t t = std::mktime(&tm);
  return static_cast<int>(std::difftime(todayMidnight(), t) / 86400.0);
}

// Дата, сдвинутая на days дней вперёд (или назад при отрицательных).
inline std::string addDays(const std::string& date, int days) {
  int y, m, d;
  if (!parseYmd(date, y, m, d)) return date;
  std::tm tm = ymdToTm(y, m, d);
  tm.tm_mday += days;
  std::mktime(&tm);
  return tmToYmd(tm);
}

// Человекочитаемое описание срока.
inline std::string dueWording(int due) {
  if (due < 0) return "просрочено " + std::to_string(-due) + " д.";
  if (due == 0) return "сегодня";
  if (due == 1) return "завтра";
  return "через " + std::to_string(due) + " д.";
}

// Проверка строки времени HH:MM.
inline bool isTimeStr(const std::string& s) {
  if (s.empty()) return true;
  if (s.size() != 5 || s[2] != ':') return false;
  try {
    int h = std::stoi(s.substr(0, 2));
    int m = std::stoi(s.substr(3, 2));
    return h >= 0 && h <= 23 && m >= 0 && m <= 59;
  } catch (...) {
    return false;
  }
}
