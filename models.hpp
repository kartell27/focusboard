#pragma once

#include <ctime>
#include <string>

#include "dates.hpp"

// Дерево классов: 5 уровней, ветвистое. Каждый класс добавляет поведение,
// которое реально используется в интерфейсе и хранении:
//
//   Entry                     [1]  общее: id, название, теги, заметки, статус
//    └─ Task                   [2]  важность + оценка в часах
//       ├─ OneOff              [3]  разовая задача с датой (или без)
//       │  ├─ Deadline         [4]  срочная задача (важность + близость срока)
//       │  │  ├─ HardDeadline  [5]  жёсткий срок: нельзя перенести
//       │  │  └─ SoftDeadline  [5]  гибкий срок: переносится из меню
//       │  └─ Appointment      [4]  встреча: место, время, длительность
//       │     └─ ClientMeeting [5]  встреча с клиентом: группировка по клиентам
//       └─ Recurring           [3]  повтор по интервалу + последнее выполнение
//          └─ Habit            [4]  привычка: серия + цель в неделю
//             └─ DailyHabit    [5]  ежедневная: время дня, серия сгорает при пропуске
//
// Виртуальные «крючки», по которым дерево работает в программе:
//   score()            — внутренняя сортировка (фокус, списки)
//   canReschedule() / reschedule() — только SoftDeadline умеет переноситься
//   groupKey()         — только ClientMeeting отдаёт клиента (вид «по клиенту»)
//   markDoneToday()    — разовые закрываются, привычки ведут серию
//   isRecurring()      — повторяющиеся не попадают в «просрочено»
//   timeKey()          — DailyHabit и Appointment сортируются по времени дня

enum class Importance { Low = 0, Normal = 1, High = 2 };

class Entry {
 protected:
  std::string id;
  std::string title;
  std::string createdAt;
  std::string tags;
  std::string notes;
  bool done = false;

 public:
  Entry(const std::string& id_, const std::string& title_)
      : id(id_), title(title_) {
    std::time_t t = std::time(nullptr);
    char buf[64];
    std::strftime(buf, sizeof(buf), "%Y-%m-%d %H:%M:%S", std::localtime(&t));
    createdAt = buf;
  }
  virtual ~Entry() = default;

  const std::string& getId() const { return id; }
  const std::string& getTitle() const { return title; }
  const std::string& getCreatedAt() const { return createdAt; }
  const std::string& getTags() const { return tags; }
  const std::string& getNotes() const { return notes; }
  bool isDone() const { return done; }

  void setDone(bool v) { done = v; }
  void setCreatedAt(const std::string& s) { createdAt = s; }
  void setTags(const std::string& s) { tags = s; }
  void setNotes(const std::string& s) { notes = s; }

  virtual std::string typeName() const = 0;
  // Внутренняя оценка важности/срочности; пользователю не показывается.
  virtual double score() const = 0;

  // Срок: 0 = сегодня, +N = через N дней, -N = просрочено на N.
  virtual int dueInDays() const { return -1; }
  virtual bool hasDue() const { return false; }

  // Перенос срока — умеет только SoftDeadline.
  virtual bool canReschedule() const { return false; }
  virtual bool reschedule(int /*days*/) { return false; }

  // Группировка (клиент, проект...) — умеет только ClientMeeting.
  virtual std::string groupKey() const { return ""; }

  // Время дня для сортировки ("07:30") — DailyHabit и Appointment.
  virtual std::string timeKey() const { return ""; }

  // Повторяющиеся задачи не закрываются, а отмечают выполнение.
  virtual bool isRecurring() const { return false; }
  virtual void markDoneToday() { done = true; }
  virtual void unmarkDone() { done = false; }

  virtual std::string shortInfo() const = 0;
  virtual std::string detail() const { return shortInfo(); }  // полная карточка
};

class Task : public Entry {
 protected:
  Importance importance;
  double estimatedHours;

 public:
  Task(const std::string& id_, const std::string& title_, Importance imp_,
       double hours_)
      : Entry(id_, title_), importance(imp_), estimatedHours(hours_) {}

  Importance getImportance() const { return importance; }
  void setImportance(Importance i) { importance = i; }
  double getHours() const { return estimatedHours; }

  double baseScore() const {
    double imp = importance == Importance::High
                     ? 24.0
                     : (importance == Importance::Normal ? 8.0 : 0.0);
    return imp + estimatedHours * 0.5;
  }
};

// ---------- Разовые ----------

class OneOff : public Task {
 protected:
  std::string dueDate;  // YYYY-MM-DD, пусто = «когда-нибудь»

 public:
  OneOff(const std::string& id_, const std::string& title_, Importance imp_,
         double hours_, const std::string& due_)
      : Task(id_, title_, imp_, hours_), dueDate(due_) {}

  const std::string& getDueDate() const { return dueDate; }
  void setDueDate(const std::string& s) { dueDate = s; }

  int dueInDays() const override {
    return dueDate.empty() ? -1 : daysUntil(dueDate);
  }
  bool hasDue() const override { return !dueDate.empty(); }

  std::string shortInfo() const override {
    if (!hasDue()) return "без срока";
    return dueWording(dueInDays());
  }
  std::string detail() const override;
};

// Срочная разовая задача: сортировка по близости дедлайна.
class Deadline : public OneOff {
 public:
  using OneOff::OneOff;
  double score() const override;
};

// Жёсткий дедлайн: сдвинуть нельзя, просрочка давит сильнее всего.
class HardDeadline : public Deadline {
 public:
  using Deadline::Deadline;
  std::string typeName() const override { return "HardDeadline"; }
  double score() const override;
  std::string shortInfo() const override;
  std::string detail() const override;
};

// Гибкий дедлайн: можно перенести из меню, просрочка мягкая.
class SoftDeadline : public Deadline {
 public:
  using Deadline::Deadline;
  std::string typeName() const override { return "SoftDeadline"; }

  bool canReschedule() const override { return hasDue(); }
  bool reschedule(int days) override;

  double score() const override;
  std::string shortInfo() const override;
  std::string detail() const override;
};

// Встреча: место, время начала, длительность.
class Appointment : public OneOff {
 protected:
  std::string place;
  std::string startTime;  // HH:MM, может быть пустым
  int durationMin;

 public:
  Appointment(const std::string& id_, const std::string& title_,
              Importance imp_, double hours_, const std::string& due_,
              const std::string& place_, const std::string& start_,
              int durationMin_)
      : OneOff(id_, title_, imp_, hours_, due_),
        place(place_),
        startTime(start_),
        durationMin(durationMin_) {}

  const std::string& getPlace() const { return place; }
  const std::string& getStartTime() const { return startTime; }
  int getDurationMin() const { return durationMin; }
  std::string timeKey() const override { return startTime; }

  std::string typeName() const override { return "Appointment"; }
  double score() const override;
  std::string shortInfo() const override;
  std::string detail() const override;
};

// Встреча с клиентом: группируется и фильтруется по клиенту.
class ClientMeeting : public Appointment {
 private:
  std::string clientName;

 public:
  ClientMeeting(const std::string& id_, const std::string& title_,
                Importance imp_, double hours_, const std::string& due_,
                const std::string& place_, const std::string& start_,
                int durationMin_, const std::string& client_)
      : Appointment(id_, title_, imp_, hours_, due_, place_, start_,
                    durationMin_),
        clientName(client_) {}

  const std::string& getClientName() const { return clientName; }
  std::string groupKey() const override { return clientName; }

  std::string typeName() const override { return "ClientMeeting"; }
  double score() const override;
  std::string shortInfo() const override;
  std::string detail() const override;
};

// ---------- Повторяющиеся ----------

class Recurring : public Task {
 protected:
  int intervalDays;
  std::string lastDoneDate;  // YYYY-MM-DD, пусто = ещё ни разу не выполнялась

 public:
  Recurring(const std::string& id_, const std::string& title_, Importance imp_,
            double hours_, int interval_)
      : Task(id_, title_, imp_, hours_), intervalDays(interval_) {}

  int getIntervalDays() const { return intervalDays; }
  const std::string& getLastDoneDate() const { return lastDoneDate; }
  void setLastDoneDate(const std::string& s) { lastDoneDate = s; }

  // Дней с последнего выполнения (или с создания).
  int daysSinceLastDone() const {
    std::string anchor =
        lastDoneDate.empty() ? getCreatedAt().substr(0, 10) : lastDoneDate;
    return daysFromToday(anchor);
  }

  int dueInDays() const override { return intervalDays - daysSinceLastDone(); }
  bool hasDue() const override { return true; }
  bool isRecurring() const override { return true; }

  void markDoneToday() override { lastDoneDate = todayYmd(); }
  void unmarkDone() override { lastDoneDate.clear(); }

  std::string typeName() const override { return "Recurring"; }
  double score() const override;
  std::string shortInfo() const override;
  std::string detail() const override;
};

class Habit : public Recurring {
 protected:
  int streak;
  int targetPerWeek;

 public:
  Habit(const std::string& id_, const std::string& title_, Importance imp_,
        double hours_, int interval_, int streak_, int target_)
      : Recurring(id_, title_, imp_, hours_, interval_),
        streak(streak_),
        targetPerWeek(target_) {}

  int getStreak() const { return streak; }
  void setStreak(int s) { streak = s; }
  int getTargetPerWeek() const { return targetPerWeek; }

  // Серия сгорает, если выполнить позже интервала.
  void markDoneToday() override {
    bool onTime = daysSinceLastDone() <= getIntervalDays();
    streak = onTime ? streak + 1 : 1;
    Recurring::markDoneToday();
  }

  // Серия под угрозой: давно не выполняли, но серия ещё не сброшена.
  bool streakAtRisk() const { return streak > 0 && dueInDays() < 0; }

  std::string typeName() const override { return "Habit"; }
  double score() const override;
  std::string shortInfo() const override;
  std::string detail() const override;
};

class DailyHabit : public Habit {
 private:
  std::string timeOfDay;  // HH:MM, может быть пустым

 public:
  DailyHabit(const std::string& id_, const std::string& title_,
             Importance imp_, double hours_, int streak_, int target_,
             const std::string& time_)
      : Habit(id_, title_, imp_, hours_, 1, streak_, target_),
        timeOfDay(time_) {}

  const std::string& getTimeOfDay() const { return timeOfDay; }
  std::string timeKey() const override { return timeOfDay; }

  std::string typeName() const override { return "DailyHabit"; }
  double score() const override;
  std::string shortInfo() const override;
  std::string detail() const override;
};
