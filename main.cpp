#include <iostream>

#include "models.hpp"
#include "storage.hpp"
#include "ui.hpp"

static const char* DB_PATH = "focusboard.db";

static void saveNow(Storage& storage) {
  std::string e;
  if (storage.save(DB_PATH, e)) {
    std::cout << "[OK] Сохранено.\n";
  } else {
    std::cout << "[!] " << e << "\n";
  }
}

int main() {
  setupConsole();

  Storage storage;
  std::string err;
  if (!storage.load(DB_PATH, err)) {
    std::cout << "[i] " << err << "\n";
  } else {
    std::cout << "[i] " << err << "\n";
  }

  while (true) {
    printMenu();
    std::string line;
    if (!std::getline(std::cin, line)) {
      std::cout << "\nВвод завершён.\n";
      break;
    }
    int choice = -1;
    try {
      choice = std::stoi(line);
    } catch (...) {
      std::cout << "Некорректный ввод.\n";
      continue;
    }

    switch (choice) {
      case 0:
        saveNow(storage);
        std::cout << "Выход.\n";
        return 0;
      case 1:
        uiShowToday(storage);
        break;
      case 2:
        uiShowWeek(storage);
        break;
      case 3:
        uiShowAll(storage);
        break;
      case 4:
        uiAddTask(storage);
        saveNow(storage);
        break;
      case 5:
        uiComplete(storage);
        saveNow(storage);
        break;
      case 6:
        uiReschedule(storage);
        saveNow(storage);
        break;
      case 7:
        uiShowDetail(storage);
        break;
      case 8:
        uiByClient(storage);
        break;
      case 9:
        uiSearch(storage);
        break;
      case 10:
        uiShowStats(storage);
        break;
      default:
        std::cout << "Нет такого пункта.\n";
    }
  }

  saveNow(storage);
  std::cout << "Выход.\n";
  return 0;
}
