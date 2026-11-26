#include "storage.hpp"

#include <algorithm>
#include <cctype>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <set>
#include <sstream>

static std::string toLower(const std::string& s) {
  std::string r = s;
  for (auto& c : r)
    c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
  return r;
}

static std::string importanceLabel(Importance i) {
  switch (i) {
    case Importance::High:
      return "высокая";
    case Importance::Low:
      return "низкая";
    default:
      return "обычная";
  }
}

static std::string importanceToStr(Importance i) {
  switch (i) {
    case Importance::High:
      return "high";
    case Importance::Low:
      return "low";
    default:
      return "normal";
  }
}

static Importance parseImportance(const std::string& s) {
  std::string t = toLower(s);
  if (t == "high" || t == "высокая" || t == "важно" || t == "2")
    return Importance::High;
  if (t == "low" || t == "низкая" || t == "низко" || t == "0")
    return Importance::Low;
  return Importance::Normal;
}

static std::string fmtHours(double h) {
  std::ostringstream os;
  os << std::fixed << std::setprecision(2) << h;
  std::string s = os.str();
  while (s.size() > 1 && s.back() == '0') s.pop_back();
  if (!s.empty() && s.back() == '.') s.pop_back();
  return s;
}

// Общая шапка карточки задачи.
static std::string head(const Task* t) {
  std::ostringstream os;
  os << "ID: " << t->getId() << "\n"
     << "Тип: " << t->typeName() << "\n"
     << "Название: " << t->getTitle() << "\n"
     << "Статус: " << (t->isDone() ? "выполнена" : "активна") << "\n"
     << "Важность: " << importanceLabel(t->getImportance()) << "\n"
     << "Оценка: ~" << fmtHours(t->getHours()) << " ч\n";
  return os.str();
}

// Общий «подвал» карточки: заметки, теги, дата создания.
static std::string foot(const Entry* t) {
  std::ostringstream os;
  if (!t->getNotes().empty()) os << "Заметки: " << t->getNotes() << "\n";
  if (!t->getTags().empty()) os << "Теги: " << t->getTags() << "\n";
  os << "Создана: " << t->getCreatedAt() << "\n";
  return os.str();
}

// ---------- OneOff ----------

std::string OneOff::detail() const {
  std::ostringstream os;
  os << head(this) << "Срок: " << (dueDate.empty() ? "—" : dueDate) << " ("
     << shortInfo() << ")\n"
     << foot(this);
  return os.str();
}

// ---------- Deadline ----------

double Deadline::score() const {
  double s = baseScore();
  int due = dueInDays();
  if (due < 0)
    s += 60 - due;  // просрочено — давит сильнее с каждым днем
  else if (due == 0)
    s += 50;
  else if (due <= 2)
    s += 40;
  else if (due <= 7)
    s += 20;
  return s;
}

// ---------- HardDeadline ----------

double HardDeadline::score() const { return Deadline::score() + 15; }

std::string HardDeadline::shortInfo() const {
  return OneOff::shortInfo() + " · жёсткий";
}

std::string HardDeadline::detail() const {
  std::ostringstream os;
  os << head(this) << "Срок: " << (getDueDate().empty() ? "—" : getDueDate())
     << " (" << OneOff::shortInfo() << ")\n"
     << "Перенос: нельзя (жёсткий дедлайн)\n"
     << foot(this);
  return os.str();
}

// ---------- SoftDeadline ----------

bool SoftDeadline::reschedule(int days) {
  if (!canReschedule() || days <= 0) return false;
  setDueDate(addDays(getDueDate(), days));
  return true;
}

double SoftDeadline::score() const {
  double s = baseScore();
  int due = dueInDays();
  if (due < 0)
    s += 10;  // мягкая просрочка — не давит как жёсткая
  else if (due == 0)
    s += 30;
  else if (due <= 2)
    s += 25;
  else if (due <= 7)
    s += 15;
  return s;
}

std::string SoftDeadline::shortInfo() const {
  return OneOff::shortInfo() + " · гибкий";
}

std::string SoftDeadline::detail() const {
  std::ostringstream os;
  os << head(this) << "Срок: " << (getDueDate().empty() ? "—" : getDueDate())
     << " (" << OneOff::shortInfo() << ")\n"
     << "Перенос: можно (пункт меню 6)\n"
     << foot(this);
  return os.str();
}

// ---------- Appointment ----------

double Appointment::score() const {
  double s = baseScore() + durationMin / 60.0;
  int due = dueInDays();
  if (due < 0)
    s += 55;
  else if (due == 0)
    s += 45;
  else if (due <= 2)
    s += 35;
  else if (due <= 7)
    s += 18;
  return s;
}

std::string Appointment::shortInfo() const {
  std::ostringstream os;
  os << (hasDue() ? dueWording(dueInDays()) : std::string("без даты"));
  if (!startTime.empty()) os << " " << startTime;
  if (!place.empty()) os << " · " << place;
  if (durationMin > 0) os << " · " << durationMin << " мин";
  return os.str();
}

std::string Appointment::detail() const {
  std::ostringstream os;
  os << head(this) << "Дата: " << (getDueDate().empty() ? "—" : getDueDate())
     << " (" << (hasDue() ? dueWording(dueInDays()) : std::string("без даты"))
     << ")\n"
     << "Место: " << (place.empty() ? "—" : place) << "\n"
     << "Начало: " << (startTime.empty() ? "—" : startTime) << "\n"
     << "Длительность: " << durationMin << " мин\n"
     << foot(this);
  return os.str();
}

// ---------- ClientMeeting ----------

double ClientMeeting::score() const { return Appointment::score() + 10; }

std::string ClientMeeting::shortInfo() const {
  return Appointment::shortInfo() + " · " + clientName;
}

std::string ClientMeeting::detail() const {
  std::ostringstream os;
  os << head(this) << "Дата: " << (getDueDate().empty() ? "—" : getDueDate())
     << " (" << (hasDue() ? dueWording(dueInDays()) : std::string("без даты"))
     << ")\n"
     << "Клиент: " << clientName << "\n"
     << "Место: " << (place.empty() ? "—" : place) << "\n"
     << "Начало: " << (startTime.empty() ? "—" : startTime) << "\n"
     << "Длительность: " << durationMin << " мин\n"
     << foot(this);
  return os.str();
}

// ---------- Recurring ----------

double Recurring::score() const {
  double s = baseScore();
  if (dueInDays() < 0) s += 15;  // пора — давно не выполнялась
  return s;
}

std::string Recurring::shortInfo() const {
  return "каждые " + std::to_string(intervalDays) + " д. · " +
         dueWording(dueInDays());
}

std::string Recurring::detail() const {
  std::ostringstream os;
  os << head(this) << "Повтор: каждые " << intervalDays << " д.\n"
     << "Последнее выполнение: " << (lastDoneDate.empty() ? "—" : lastDoneDate)
     << "\n"
     << "Следующее: " << dueWording(dueInDays()) << "\n"
     << foot(this);
  return os.str();
}

// ---------- Habit ----------

double Habit::score() const {
  return Recurring::score() + streak * 0.5 + targetPerWeek * 2.0;
}

std::string Habit::shortInfo() const {
  std::string s = "каждые " + std::to_string(intervalDays) + " д. · серия " +
                  std::to_string(streak);
  if (streakAtRisk()) s += " (сгорит!)";
  s += " · " + dueWording(dueInDays());
  return s;
}

std::string Habit::detail() const {
  std::ostringstream os;
  os << head(this) << "Повтор: каждые " << intervalDays << " д.\n"
     << "Серия: " << streak << " подряд"
     << (streakAtRisk() ? " — под угрозой сгорания" : "") << "\n"
     << "Цель: " << targetPerWeek << " раз(а) в неделю\n"
     << "Последнее выполнение: " << (lastDoneDate.empty() ? "—" : lastDoneDate)
     << "\n"
     << "Следующее: " << dueWording(dueInDays()) << "\n"
     << foot(this);
  return os.str();
}

// ---------- DailyHabit ----------

double DailyHabit::score() const {
  double s = Habit::score();
  if (dueInDays() >= 0) s += 20;  // ежедневные всегда на виду
  return s;
}

std::string DailyHabit::shortInfo() const {
  std::ostringstream os;
  os << "ежедневно";
  if (!timeOfDay.empty()) os << " " << timeOfDay;
  os << " · серия " << streak;
  if (streakAtRisk()) os << " (сгорит!)";
  os << " · " << dueWording(dueInDays());
  return os.str();
}

std::string DailyHabit::detail() const {
  std::ostringstream os;
  os << head(this) << "Повтор: ежедневно\n"
     << "Время дня: " << (timeOfDay.empty() ? "—" : timeOfDay) << "\n"
     << "Серия: " << streak << " подряд"
     << (streakAtRisk() ? " — под угрозой сгорания" : "") << "\n"
     << "Цель: " << targetPerWeek << " раз(а) в неделю\n"
     << "Последнее выполнение: "
     << (getLastDoneDate().empty() ? "—" : getLastDoneDate()) << "\n"
     << "Следующее: " << dueWording(dueInDays()) << "\n"
     << foot(this);
  return os.str();
}

// ---------- Storage ----------

void Storage::add(TaskPtr t) { tasks.push_back(std::move(t)); }

Entry* Storage::findById(const std::string& id) {
  for (auto& t : tasks)
    if (t->getId() == id) return t.get();
  return nullptr;
}

static void sortByScore(std::vector<Entry*>& v) {
  std::sort(v.begin(), v.end(),
            [](Entry* a, Entry* b) { return a->score() > b->score(); });
}

// Повторяющиеся сортируем по близости срока; при равенстве — по времени дня
// (ежедневные привычки и встречи встают в порядок дня).
static void sortBySchedule(std::vector<Entry*>& v) {
  std::sort(v.begin(), v.end(), [](Entry* a, Entry* b) {
    if (a->dueInDays() != b->dueInDays()) return a->dueInDays() < b->dueInDays();
    std::string ta = a->timeKey(), tb = b->timeKey();
    if (ta.empty() != tb.empty()) return !ta.empty();
    if (ta != tb) return ta < tb;
    return a->score() > b->score();
  });
}

std::vector<Entry*> Storage::activeSortedByScore() const {
  std::vector<Entry*> v;
  for (const auto& t : tasks)
    if (!t->isDone()) v.push_back(t.get());
  sortByScore(v);
  return v;
}

std::vector<Entry*> Storage::overdue(bool soft) const {
  std::vector<Entry*> v;
  for (const auto& t : tasks) {
    if (t->isDone() || t->isRecurring() || !t->hasDue()) continue;
    if (t->dueInDays() < 0 && t->canReschedule() == soft) v.push_back(t.get());
  }
  sortByScore(v);
  return v;
}

std::vector<Entry*> Storage::dueOn(int n) const {
  std::vector<Entry*> v;
  for (const auto& t : tasks) {
    if (t->isDone() || t->isRecurring() || !t->hasDue()) continue;
    if (t->dueInDays() == n) v.push_back(t.get());
  }
  sortByScore(v);
  return v;
}

std::vector<Entry*> Storage::meetingsToday() const {
  std::vector<Entry*> v;
  for (const auto& t : tasks) {
    if (t->isDone() || t->isRecurring() || !t->hasDue()) continue;
    if (dynamic_cast<const Appointment*>(t.get()) && t->dueInDays() == 0)
      v.push_back(t.get());
  }
  sortBySchedule(v);
  return v;
}

std::vector<Entry*> Storage::recurringDue() const {
  std::vector<Entry*> v;
  for (const auto& t : tasks) {
    if (t->isDone() || !t->isRecurring()) continue;
    if (t->dueInDays() <= 0) v.push_back(t.get());
  }
  sortBySchedule(v);
  return v;
}

std::vector<Entry*> Storage::search(const std::string& query) const {
  std::string q = toLower(query);
  std::vector<Entry*> v;
  for (const auto& t : tasks) {
    if (toLower(t->getTitle()).find(q) != std::string::npos ||
        toLower(t->getTags()).find(q) != std::string::npos ||
        toLower(t->typeName()).find(q) != std::string::npos ||
        toLower(t->detail()).find(q) != std::string::npos) {
      v.push_back(t.get());
    }
  }
  sortByScore(v);
  return v;
}

std::vector<std::string> Storage::clients() const {
  std::set<std::string> names;
  for (const auto& t : tasks) {
    std::string g = t->groupKey();
    if (!g.empty()) names.insert(g);
  }
  return std::vector<std::string>(names.begin(), names.end());
}

std::vector<Entry*> Storage::byClient(const std::string& client) const {
  std::vector<Entry*> v;
  for (const auto& t : tasks)
    if (t->groupKey() == client) v.push_back(t.get());
  sortByScore(v);
  return v;
}

Stats Storage::buildStats() const {
  Stats s;
  for (const auto& t : tasks) {
    s.total++;
    if (t->isDone()) {
      s.done++;
    } else {
      s.active++;
      if (!t->isRecurring() && t->hasDue() && t->dueInDays() < 0) {
        if (t->canReschedule())
          s.softOverdue++;
        else
          s.overdue++;
      }
      if (auto* task = dynamic_cast<const Task*>(t.get())) {
        if (task->getImportance() == Importance::High) s.highImportance++;
      }
      if (auto* habit = dynamic_cast<const Habit*>(t.get())) {
        s.habits++;
        if (habit->getStreak() > s.bestStreak)
          s.bestStreak = habit->getStreak();
      }
    }
  }
  if (s.total > 0) s.donePct = 100.0 * s.done / s.total;
  return s;
}

bool Storage::save(const std::string& path, std::string& err) const {
  std::string tmp = path + ".tmp";
  std::ofstream out(tmp);
  if (!out) {
    err = "Не удалось открыть " + tmp;
    return false;
  }

  out << "FORMAT|2\n";
  for (const auto& t : tasks) {
    out << "TYPE|" << t->typeName() << "\n";
    out << "ID|" << t->getId() << "\n";
    out << "TITLE|" << t->getTitle() << "\n";
    out << "CREATED|" << t->getCreatedAt() << "\n";
    out << "DONE|" << (t->isDone() ? 1 : 0) << "\n";
    if (!t->getTags().empty()) out << "TAGS|" << t->getTags() << "\n";
    if (!t->getNotes().empty()) out << "NOTES|" << t->getNotes() << "\n";

    if (auto* task = dynamic_cast<Task*>(t.get())) {
      out << "IMPORTANCE|" << importanceToStr(task->getImportance()) << "\n";
      out << "HOURS|" << task->getHours() << "\n";
    }
    // Порядок важен: от самых производных классов к базовым.
    if (auto* cm = dynamic_cast<ClientMeeting*>(t.get()))
      out << "CLIENT|" << cm->getClientName() << "\n";
    if (auto* ap = dynamic_cast<Appointment*>(t.get())) {
      out << "PLACE|" << ap->getPlace() << "\n";
      if (!ap->getStartTime().empty())
        out << "START|" << ap->getStartTime() << "\n";
      out << "DURATION|" << ap->getDurationMin() << "\n";
    }
    if (auto* dh = dynamic_cast<DailyHabit*>(t.get())) {
      out << "STREAK|" << dh->getStreak() << "\n";
      out << "TARGET|" << dh->getTargetPerWeek() << "\n";
      if (!dh->getTimeOfDay().empty()) out << "TIME|" << dh->getTimeOfDay() << "\n";
      out << "LASTDONE|" << dh->getLastDoneDate() << "\n";
    } else if (auto* hb = dynamic_cast<Habit*>(t.get())) {
      out << "INTERVAL|" << hb->getIntervalDays() << "\n";
      out << "STREAK|" << hb->getStreak() << "\n";
      out << "TARGET|" << hb->getTargetPerWeek() << "\n";
      out << "LASTDONE|" << hb->getLastDoneDate() << "\n";
    } else if (auto* rt = dynamic_cast<Recurring*>(t.get())) {
      out << "INTERVAL|" << rt->getIntervalDays() << "\n";
      out << "LASTDONE|" << rt->getLastDoneDate() << "\n";
    }
    if (auto* oo = dynamic_cast<OneOff*>(t.get())) {
      if (!oo->getDueDate().empty()) out << "DUE|" << oo->getDueDate() << "\n";
    }
    out << "---\n";
  }
  out.close();
  if (!out) {
    err = "Ошибка записи " + tmp;
    return false;
  }

  std::error_code ec;
  std::filesystem::rename(tmp, path, ec);
  if (ec) {
    err = "Не удалось сохранить " + path + ": " + ec.message();
    return false;
  }
  return true;
}

bool Storage::load(const std::string& path, std::string& err) {
  std::ifstream in(path);
  if (!in) {
    err = "Файл " + path + " не найден (стартуем с пустой базы)";
    return false;
  }

  std::string line;
  // Поля текущего формата.
  std::string type, id, title, created, tags, notes, due, place, start, client,
      lastDone;
  // Поля старого формата (нужны только при миграции).
  std::string severity, sprint, steps;
  Importance importance = Importance::Normal;
  int interval = 1, streak = 0, target = 1, duration = 0, done = 0, hard = 0;
  double hours = 0;

  auto resetFields = [&]() {
    type.clear();
    id.clear();
    title.clear();
    created.clear();
    tags.clear();
    notes.clear();
    due.clear();
    place.clear();
    start.clear();
    client.clear();
    lastDone.clear();
    severity.clear();
    sprint.clear();
    steps.clear();
    importance = Importance::Normal;
    interval = 1;
    streak = 0;
    target = 1;
    duration = 0;
    done = 0;
    hard = 0;
    hours = 0;
  };

  // Миграция типов формата 1 на новое дерево классов.
  auto migratedType = [&]() -> std::string {
    const std::string& old = type;
    if (old == "HardDeadline" || old == "SoftDeadline" ||
        old == "Appointment" || old == "ClientMeeting" || old == "Habit" ||
        old == "DailyHabit" || old == "Recurring")
      return old;
    if (old == "DeadlineTask")
      return hard ? "HardDeadline" : "SoftDeadline";
    if (old == "ClientDeadline") {
      if (notes.empty()) notes = "мигрировано из ClientDeadline";
      return "ClientMeeting";
    }
    if (old == "BugfixTask") {
      if (!steps.empty())
        notes = notes.empty() ? steps : notes + " | " + steps;
      return (severity == "critical" || severity == "high") ? "HardDeadline"
                                                            : "SoftDeadline";
    }
    if (old == "BacklogTask") {
      if (!sprint.empty())
        notes = notes.empty() ? "Спринт: " + sprint
                              : notes + " | Спринт: " + sprint;
      return "SoftDeadline";
    }
    if (old == "HabitTask") return "Habit";
    if (old == "OneOffTask") return "SoftDeadline";
    return old;
  };

  auto flush = [&]() {
    if (type.empty()) return;
    std::string t = migratedType();
    TaskPtr p;
    if (t == "HardDeadline")
      p = std::make_unique<HardDeadline>(id, title, importance, hours, due);
    else if (t == "SoftDeadline")
      p = std::make_unique<SoftDeadline>(id, title, importance, hours, due);
    else if (t == "ClientMeeting")
      p = std::make_unique<ClientMeeting>(id, title, importance, hours, due,
                                          place, start, duration, client);
    else if (t == "Appointment")
      p = std::make_unique<Appointment>(id, title, importance, hours, due,
                                        place, start, duration);
    else if (t == "DailyHabit")
      p = std::make_unique<DailyHabit>(id, title, importance, hours, streak,
                                       target, start);
    else if (t == "Habit")
      p = std::make_unique<Habit>(id, title, importance, hours, interval,
                                  streak, target);
    else if (t == "Recurring")
      p = std::make_unique<Recurring>(id, title, importance, hours, interval);
    else {
      resetFields();
      return;
    }
    if (!created.empty()) p->setCreatedAt(created);
    if (!tags.empty()) p->setTags(tags);
    if (!notes.empty()) p->setNotes(notes);
    p->setDone(done != 0);
    if (auto* rt = dynamic_cast<Recurring*>(p.get()))
      rt->setLastDoneDate(lastDone);
    tasks.push_back(std::move(p));
    resetFields();
  };

  while (std::getline(in, line)) {
    if (!line.empty() && line.back() == '\r') line.pop_back();
    if (line == "---") {
      flush();
      continue;
    }
    auto pos = line.find('|');
    if (pos == std::string::npos) continue;
    std::string key = line.substr(0, pos);
    std::string val = line.substr(pos + 1);

    if (key == "TYPE" || key == "FORMAT")
      type = val;
    else if (key == "ID")
      id = val;
    else if (key == "TITLE")
      title = val;
    else if (key == "CREATED")
      created = val;
    else if (key == "TAGS")
      tags = val;
    else if (key == "NOTES")
      notes = val;
    else if (key == "DONE")
      done = std::stoi(val);
    else if (key == "IMPORTANCE")
      importance = parseImportance(val);
    else if (key == "PRIORITY") {  // старый формат: 1..10 -> важность
      int p = std::stoi(val);
      importance = p >= 7 ? Importance::High
                          : (p <= 3 ? Importance::Low : Importance::Normal);
    } else if (key == "HOURS")
      hours = std::stod(val);
    else if (key == "DUE" || key == "DEADLINE")
      due = val;
    else if (key == "HARD")
      hard = std::stoi(val);
    else if (key == "PLACE")
      place = val;
    else if (key == "START" || key == "TIME")
      start = val;
    else if (key == "DURATION")
      duration = std::stoi(val);
    else if (key == "CLIENT")
      client = val;
    else if (key == "SEVERITY")
      severity = val;
    else if (key == "SPRINT")
      sprint = val;
    else if (key == "STEPS")
      steps = val;
    else if (key == "INTERVAL")
      interval = std::stoi(val);
    else if (key == "STREAK")
      streak = std::stoi(val);
    else if (key == "TARGET")
      target = std::stoi(val);
    else if (key == "LASTDONE")
      lastDone = val;
  }
  flush();
  err = "Загружено задач: " + std::to_string(tasks.size());
  return true;
}
