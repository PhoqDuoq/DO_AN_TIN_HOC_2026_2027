// Menu.h - Tang giao dien console (menu + hien thi bang).
#ifndef MENU_H
#define MENU_H

#include "Library.h"

void runMainMenu(Library& lib);

// In ket qua doc/ghi tung file du lieu (dung luc khoi dong va luc thoat)
void printStorageReport(const char* title, const StorageReport& report);

#endif
