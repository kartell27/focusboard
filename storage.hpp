#pragma once

#include <memory>
#include <string>
#include <vector>

#include "models.hpp"

using TaskPtr = std::unique_ptr<Entry>;

struct Stats {
  int total = 0;
  int active = 0;
  int done = 0;
  int overdue = 0;       // жёсткие просроченные сроки
  int softOverdue = 0;   // гибкие просроченные (можно перенести)
  double donePct = 0.0;
  int highImportance = 0;
  int habits = 0;      // активные повторяющиеся
  int bestStreak = 0;  // лучшая текущая серия
};

class Storage {
 public:
  std::vector<TaskPtr> tasks;

  bool load(const std::string& path, std::string& err);
  bool save(const std::string& path, std::string& err) const;
  void add(TaskPtr t);
  Entry* findById(const std::string& id);

  // Активные задачи, отсортированные по важности/срочности.
  std::vector<Entry*> activeSortedByScore() const;
  // Просроченные разовые: soft=false — жёсткие, soft=true — гибкие.
  std::vector<Entry*> overdue(bool soft) const;
  // Разовые задачи со сроком ровно через n дней (0 = сегодня).
  std::vector<Entry*> dueOn(int n) const;
  // Повторяющиеся, которые пора выполнить (сегодня или просрочены).
  std::vector<Entry*> recurringDue() const;
  // Встречи сегодня (для отдельной секции в «Сегодня»).
  std::vector<Entry*> meetingsToday() const;
  // Поиск по названию, тегам, типу и всем полям задачи.
  std::vector<Entry*> search(const std::string& query) const;
  // Список клиентов (groupKey непустой) с задачами, отсортированный по имени.
  std::vector<std::string> clients() const;
  // Все задачи одного клиента.
  std::vector<Entry*> byClient(const std::string& client) const;

  Stats buildStats() const;
};
