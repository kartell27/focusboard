#include "ui.hpp"

#include <algorithm>
#include <cctype>
#include <cstdio>
#include <ctime>
#include <iomanip>
#include <iostream>
#include <sstream>

#ifdef _WIN32
#define NOMINMAX
#include <windows.h>
#endif

static std::string toLower(const std::string& s) {
  std::string r = s;
  for (auto& c : r)
    c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
  return r;
}

static std::string fmtHours(double h) {
  std::ostringstream os;
  os << std::fixed << std::setprecision(2) << h;
  std::string s = os.str();
  while (s.size() > 1 && s.back() == '0') s.pop_back();
  if (!s.empty() && s.back() == '.') s.pop_back();
  return s;
}

static std::string dayLabel(int offset) {
  std::time_t now = std::time(nullptr);
  std::tm tm = *std::localtime(&now);
  tm.tm_mday += offset;
  std::mktime(&tm);
  static const char* wd[7] = {"Вс", "Пн", "Вт", "Ср", "Чт", "Пт", "Сб"};
  char buf[64];
  std::snprintf(buf, sizeof(buf), "%s %02d.%02d", wd[tm.tm_wday], tm.tm_mday,
                tm.tm_mon + 1);
  return buf;
}

static double sumHours(const std::vector<Entry*>& v) {
  double s = 0;
  for (auto* t : v)
    if (auto* task = dynamic_cast<const Task*>(t)) s += task->getHours();
  return s;
}

static void printSection(const std::string& title,
                         const std::vector<Entry*>& items) {
  if (items.empty()) return;
  std::cout << "\n" << title << " (" << items.size() << ")\n";
  for (auto* t : items) printTaskLine(t);
}

static std::string importanceBadge(Importance i) {
  switch (i) {
    case Importance::High:
      return "!!";
    case Importance::Low:
      return "..";
    default:
      return "  ";
  }
}

static std::string taskLineString(const Entry* t) {
  std::ostringstream os;
  os << (t->isDone() ? "[x] " : "[ ] ");

  bool isTask = false;
  Importance imp = Importance::Normal;
  double h = 0.0;
  if (auto* task = dynamic_cast<const Task*>(t)) {
    isTask = true;
    imp = task->getImportance();
    h = task->getHours();
  }

  if (isTask) {
    os << importanceBadge(imp) << "  ";
  } else {
    os << "     ";
  }

  os << std::left << std::setw(12) << t->getId() << "  ";

  if (isTask) {
    std::string hs = "~" + fmtHours(h) + "ч";
    while (hs.size() < 6) hs = " " + hs;
    os << hs << "  ";
  }

  std::string info = t->isDone() ? "выполнено" : t->shortInfo();
  os << std::left << std::setw(34) << info << "  ";

  os << t->getTitle();
  if (!t->getTags().empty()) os << "  #" << t->getTags();
  return os.str();
}

void setupConsole() {
#ifdef _WIN32
  SetConsoleOutputCP(CP_UTF8);
  SetConsoleCP(CP_UTF8);
#endif
}

void printMenu() {
  std::cout << "\n=== FOCUSBOARD ===\n"
            << "1. Сегодня\n"
            << "2. Неделя вперёд\n"
            << "3. Все задачи\n"
            << "4. Добавить задачу\n"
            << "5. Выполнить / снять\n"
            << "6. Перенести срок\n"
            << "7. Подробнее о задаче\n"
            << "8. По клиенту\n"
            << "9. Поиск\n"
            << "10. Статистика\n"
            << "0. Выход\n"
            << "Выбор: ";
}

int readInt(const std::string& prompt, int lo, int hi) {
  while (true) {
    std::cout << prompt;
    std::string line;
    if (!std::getline(std::cin, line)) return lo;  // ввод закончился
    try {
      int v = std::stoi(line);
      if (v >= lo && v <= hi) return v;
    } catch (...) {
    }
    std::cout << "Некорректный ввод. Ожидается число от " << lo << " до " << hi
              << ".\n";
  }
}

double readDouble(const std::string& prompt, double lo) {
  while (true) {
    std::cout << prompt;
    std::string line;
    if (!std::getline(std::cin, line)) return lo;
    try {
      double v = std::stod(line);
      if (v >= lo) return v;
    } catch (...) {
    }
    std::cout << "Некорректное число.\n";
  }
}

std::string readLine(const std::string& prompt) {
  std::cout << prompt;
  std::string s;
  if (!std::getline(std::cin, s)) s.clear();
  return s;
}

bool readYesNo(const std::string& prompt) {
  while (true) {
    std::cout << prompt;
    std::string s;
    if (!std::getline(std::cin, s)) return false;
    if (s == "y" || s == "Y" || s == "д" || s == "Д") return true;
    if (s == "n" || s == "N" || s == "н" || s == "Н") return false;
    std::cout << "Введите y/n.\n";
  }
}

std::string readDate(const std::string& prompt) {
  while (true) {
    std::cout << prompt;
    std::string s;
    if (!std::getline(std::cin, s)) return "";
    if (s.empty()) return "";
    int y, m, d;
    if (parseYmd(s, y, m, d) && y >= 1900 && y <= 2100) return s;
    std::cout << "Формат: YYYY-MM-DD (например, 2026-11-25).\n";
  }
}

std::string readTime(const std::string& prompt) {
  while (true) {
    std::cout << prompt;
    std::string s;
    if (!std::getline(std::cin, s)) return "";
    if (s.empty()) return "";
    if (isTimeStr(s)) return s;
    std::cout << "Формат: HH:MM (например, 09:30).\n";
  }
}

static Importance readImportance(const std::string& prompt) {
  while (true) {
    std::cout << prompt;
    std::string s;
    std::getline(std::cin, s);
    if (s.empty()) return Importance::Normal;
    std::string t = toLower(s);
    if (t == "в" || t == "важно" || t == "важная" || t == "важный" ||
        t == "высокая" || t == "высокий" || t == "high" || t == "2")
      return Importance::High;
    if (t == "н" || t == "низко" || t == "низкая" || t == "низкий" ||
        t == "low" || t == "0")
      return Importance::Low;
    if (t == "о" || t == "обычно" || t == "обычная" || t == "обычный" ||
        t == "normal" || t == "1")
      return Importance::Normal;
    std::cout << "Варианты: важно / обычно / низко (Enter = обычно).\n";
  }
}

void printTaskLine(const Entry* t) { std::cout << taskLineString(t) << "\n"; }

void uiAddTask(Storage& s) {
  std::cout << "\nТипы задач:\n"
            << "1. Жёсткий дедлайн — нельзя перенести\n"
            << "2. Гибкий дедлайн — можно перенести (пункт 6)\n"
            << "3. Встреча — место, время, длительность\n"
            << "4. Встреча с клиентом — группируется по клиентам\n"
            << "5. Привычка — повтор по интервалу, серия\n"
            << "6. Ежедневная привычка — время дня\n";
  int type = readInt("Выбор: ", 1, 6);

  std::string id = readLine("ID: ");
  if (id.empty()) {
    std::cout << "ID не может быть пустым.\n";
    return;
  }
  if (s.findById(id)) {
    std::cout << "ID уже существует.\n";
    return;
  }

  std::string title = readLine("Название: ");
  if (title.empty()) {
    std::cout << "Название не может быть пустым.\n";
    return;
  }

  std::string tags = readLine("Теги через запятую (необязательно): ");
  std::string notes = readLine("Заметки (необязательно): ");
  Importance imp =
      readImportance("Важность (важно / обычно / низко, Enter = обычно): ");
  double hours = readDouble("Оценка в часах: ", 0.0);
  if (hours <= 0) {
    std::cout << "Часы должны быть > 0.\n";
    return;
  }

  auto commit = [&](TaskPtr t) {
    t->setTags(tags);
    t->setNotes(notes);
    s.add(std::move(t));
    std::cout << "[OK] Задача добавлена.\n";
  };

  if (type <= 4) {
    std::string due = readDate("Дата (YYYY-MM-DD, пусто = без срока): ");
    if (type == 1) {
      commit(std::make_unique<HardDeadline>(id, title, imp, hours, due));
    } else if (type == 2) {
      commit(std::make_unique<SoftDeadline>(id, title, imp, hours, due));
    } else {
      std::string place = readLine("Место: ");
      std::string start = readTime("Время начала HH:MM (пусто = без времени): ");
      int duration = readInt("Длительность (мин): ", 5, 1440);
      if (type == 3) {
        commit(std::make_unique<Appointment>(id, title, imp, hours, due, place,
                                             start, duration));
      } else {
        std::string client = readLine("Клиент: ");
        if (client.empty()) {
          std::cout << "Клиент не может быть пустым.\n";
          return;
        }
        commit(std::make_unique<ClientMeeting>(id, title, imp, hours, due,
                                               place, start, duration,
                                               client));
      }
    }
    return;
  }

  int streak = readInt("Текущая серия: ", 0, 100000);
  int target = readInt("Цель в неделю: ", 1, 7);
  if (type == 5) {
    int interval = readInt("Интервал (дни): ", 1, 365);
    commit(std::make_unique<Habit>(id, title, imp, hours, interval, streak,
                                   target));
  } else {
    std::string timeStr = readTime("Время дня HH:MM (пусто = без времени): ");
    commit(std::make_unique<DailyHabit>(id, title, imp, hours, streak, target,
                                        timeStr));
  }
}

void uiShowToday(const Storage& s) {
  std::cout << "\n=== СЕГОДНЯ ===\n";
  auto overdue = s.overdue(false);
  auto soft = s.overdue(true);
  auto meetings = s.meetingsToday();
  auto today = s.dueOn(0);
  // Встречи уже показаны отдельно — убираем их из общего списка.
  std::vector<Entry*> rest;
  for (auto* t : today)
    if (!dynamic_cast<Appointment*>(t)) rest.push_back(t);
  auto habits = s.recurringDue();

  if (overdue.empty() && soft.empty() && meetings.empty() && rest.empty() &&
      habits.empty()) {
    std::cout << "На сегодня ничего не запланировано.\n";
    return;
  }

  printSection("Просрочено", overdue);
  printSection("Пора перенести (гибкий срок)", soft);
  printSection("Встречи сегодня", meetings);
  printSection("Задачи на сегодня", rest);
  printSection("Привычки — пора", habits);

  int n = static_cast<int>(overdue.size() + rest.size());
  if (n > 0)
    std::printf("\nИтого разовых: %d задач · ~%s ч\n", n,
                fmtHours(sumHours(overdue) + sumHours(rest)).c_str());
}

void uiShowWeek(const Storage& s) {
  std::cout << "\n=== НЕДЕЛЯ ВПЕРЁД ===\n";
  auto overdue = s.overdue(false);
  auto soft = s.overdue(true);
  printSection("Просрочено", overdue);
  printSection("Пора перенести", soft);

  double totalH = sumHours(overdue) + sumHours(soft);
  int totalN = static_cast<int>(overdue.size() + soft.size());
  bool any = totalN > 0;

  for (int off = 0; off <= 6; off++) {
    auto day = s.dueOn(off);
    if (day.empty()) continue;
    std::string label =
        off == 0 ? std::string("Сегодня ") + dayLabel(0) : dayLabel(off);
    printSection(label, day);
    double h = sumHours(day);
    std::printf("   ~%s ч\n", fmtHours(h).c_str());
    totalH += h;
    totalN += static_cast<int>(day.size());
    any = true;
  }

  if (!any) {
    std::cout << "На ближайшую неделю дедлайнов нет.\n";
    return;
  }
  std::printf("\nИтого на неделю: %d задач · ~%s ч · в среднем ~%s ч/день\n",
              totalN, fmtHours(totalH).c_str(), fmtHours(totalH / 7.0).c_str());
}

void uiShowAll(const Storage& s) {
  if (s.tasks.empty()) {
    std::cout << "База пуста.\n";
    return;
  }

  std::vector<Entry*> overdue, soft, today, tomorrow, week, later, someday,
      habits, done;
  for (const auto& t : s.tasks) {
    Entry* p = t.get();
    if (p->isDone()) {
      done.push_back(p);
      continue;
    }
    if (p->isRecurring()) {
      habits.push_back(p);
      continue;
    }
    if (!p->hasDue()) {
      someday.push_back(p);
      continue;
    }
    int d = p->dueInDays();
    if (d < 0)
      (p->canReschedule() ? soft : overdue).push_back(p);
    else if (d == 0)
      today.push_back(p);
    else if (d == 1)
      tomorrow.push_back(p);
    else if (d <= 7)
      week.push_back(p);
    else
      later.push_back(p);
  }

  for (auto* v : {&overdue, &soft, &today, &tomorrow, &week, &later, &someday})
    std::sort(v->begin(), v->end(),
              [](Entry* a, Entry* b) { return a->score() > b->score(); });
  std::sort(habits.begin(), habits.end(), [](Entry* a, Entry* b) {
    if (a->dueInDays() != b->dueInDays()) return a->dueInDays() < b->dueInDays();
    std::string ta = a->timeKey(), tb = b->timeKey();
    if (ta.empty() != tb.empty()) return !ta.empty();
    if (ta != tb) return ta < tb;
    return a->score() > b->score();
  });

  std::cout << "\n=== ВСЕ ЗАДАЧИ ===\n";
  printSection("Просрочено", overdue);
  printSection("Пора перенести", soft);
  printSection("Сегодня", today);
  printSection("Завтра", tomorrow);
  printSection("Эта неделя", week);
  printSection("Позже", later);
  printSection("Привычки", habits);
  printSection("Без срока", someday);
  printSection("Выполнено", done);
}

void uiComplete(Storage& s) {
  std::string id = readLine("ID задачи: ");
  Entry* t = s.findById(id);
  if (!t) {
    std::cout << "Не найдено.\n";
    return;
  }

  // Повторяющаяся задача: отмечаем выполнение, серия ведёт себя по-своему.
  if (auto* rec = dynamic_cast<Recurring*>(t)) {
    if (rec->getLastDoneDate() == todayYmd()) {
      if (readYesNo("Уже выполнено сегодня. Снять отметку? (y/n): ")) {
        t->unmarkDone();
        std::cout << "[OK] Отметка снята.\n";
      }
      return;
    }
    bool wasOnTime = t->dueInDays() >= 0;
    t->markDoneToday();

    if (auto* habit = dynamic_cast<Habit*>(t)) {
      std::cout << "[OK] Выполнено. Серия: " << habit->getStreak()
                << (wasOnTime ? " (растёт)" : " — опоздание, начата заново")
                << ".\n";
      if (auto* dh = dynamic_cast<DailyHabit*>(t))
        std::cout << "Время дня: "
                  << (dh->getTimeOfDay().empty() ? "—" : dh->getTimeOfDay())
                  << ".\n";
    } else {
      std::cout << "[OK] Выполнено сегодня.\n";
    }
    std::cout << "Следующее: " << t->shortInfo() << ".\n";
    return;
  }

  t->setDone(!t->isDone());
  std::cout << (t->isDone() ? "[OK] Отмечено выполненным.\n"
                            : "[OK] Снято — задача снова активна.\n");
}

void uiReschedule(Storage& s) {
  std::string id = readLine("ID задачи: ");
  Entry* t = s.findById(id);
  if (!t) {
    std::cout << "Не найдено.\n";
    return;
  }
  if (!t->canReschedule()) {
    std::cout << "«" << t->getTitle() << "» — " << t->typeName()
              << ". Переносить можно только гибкие дедлайны.\n";
    return;
  }
  int days = readInt("На сколько дней перенести: ", 1, 365);
  if (t->reschedule(days)) {
    std::cout << "[OK] «" << t->getTitle() << "»: новый срок — "
              << dynamic_cast<OneOff*>(t)->getDueDate() << " ("
              << dueWording(t->dueInDays()) << ").\n";
  }
}

void uiShowDetail(const Storage& s) {
  std::string id = readLine("ID задачи: ");
  const Entry* t = nullptr;
  for (const auto& x : s.tasks)
    if (x->getId() == id) t = x.get();
  if (!t) {
    std::cout << "Не найдено.\n";
    return;
  }
  std::cout << "\n" << t->detail() << "\n";
}

void uiByClient(const Storage& s) {
  auto names = s.clients();
  if (names.empty()) {
    std::cout << "Встреч с клиентами нет.\n";
    return;
  }

  std::cout << "\n=== КЛИЕНТЫ ===\n";
  for (size_t i = 0; i < names.size(); i++) {
    auto v = s.byClient(names[i]);
    int active = 0, overdueN = 0;
    double h = 0;
    for (auto* t : v) {
      if (t->isDone()) continue;
      active++;
      h += dynamic_cast<const Task*>(t) ? dynamic_cast<const Task*>(t)->getHours() : 0;
      if (t->hasDue() && t->dueInDays() < 0) overdueN++;
    }
    std::printf("%2d. %-24s %d встреч, ~%s ч%s\n", static_cast<int>(i + 1),
                names[i].c_str(), active, fmtHours(h).c_str(),
                overdueN ? ", есть просрочка!" : "");
  }

  std::string line = readLine(
      "\nНомер клиента (Enter — назад): ");
  if (line.empty()) return;
  int n = -1;
  try {
    n = std::stoi(line);
  } catch (...) {
    std::cout << "Пропущено.\n";
    return;
  }
  if (n < 1 || n > static_cast<int>(names.size())) {
    std::cout << "Нет такого номера.\n";
    return;
  }
  std::cout << "\n=== " << names[n - 1] << " ===\n";
  for (auto* t : s.byClient(names[n - 1])) printTaskLine(t);
}

void uiSearch(const Storage& s) {
  std::string q = readLine("Поиск (название / тег / тип / любое поле): ");
  if (q.empty()) return;
  auto v = s.search(q);
  if (v.empty()) {
    std::cout << "Ничего не найдено.\n";
    return;
  }
  std::cout << "\n=== РЕЗУЛЬТАТЫ (" << v.size() << ") ===\n";
  for (auto* t : v) printTaskLine(t);
}

void uiShowStats(const Storage& s) {
  Stats st = s.buildStats();
  std::cout << "\n=== СТАТИСТИКА ===\n";
  std::printf("Всего:             %d\n", st.total);
  std::printf("Активных:          %d\n", st.active);
  std::printf("Выполнено:         %d (%.0f%%)\n", st.done, st.donePct);
  if (st.overdue) std::printf("Просрочено:        %d\n", st.overdue);
  if (st.softOverdue) std::printf("Пора перенести:    %d\n", st.softOverdue);
  if (st.highImportance)
    std::printf("Высокая важность:  %d\n", st.highImportance);
  if (st.habits) {
    std::printf("Привычек:          %d\n", st.habits);
    std::printf("Лучшая серия:      %d\n", st.bestStreak);
  }

  if (st.total > 0) {
    int bar = static_cast<int>(st.donePct / 10.0);
    std::cout << "Прогресс: [";
    for (int i = 0; i < 10; i++) std::cout << (i < bar ? '#' : '.');
    std::cout << "]\n";
  }
}
