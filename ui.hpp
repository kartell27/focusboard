#pragma once

#include <string>

#include "storage.hpp"

void setupConsole();
void printMenu();
int readInt(const std::string& prompt, int lo, int hi);
double readDouble(const std::string& prompt, double lo);
std::string readLine(const std::string& prompt);
bool readYesNo(const std::string& prompt);
std::string readDate(const std::string& prompt);    // пусто допустимо
std::string readTime(const std::string& prompt);    // HH:MM, пусто допустимо

void uiShowToday(const Storage& s);
void uiShowWeek(const Storage& s);
void uiShowAll(const Storage& s);
void uiAddTask(Storage& s);
void uiComplete(Storage& s);
void uiReschedule(Storage& s);  // перенос гибких дедлайнов
void uiShowDetail(const Storage& s);
void uiByClient(const Storage& s);
void uiSearch(const Storage& s);
void uiShowStats(const Storage& s);

void printTaskLine(const Entry* t);
