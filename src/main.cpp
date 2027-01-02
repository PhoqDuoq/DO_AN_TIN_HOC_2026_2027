// main.cpp - Demo tuan 5: tu dong doc file khi mo, tu dong luu khi thoat.
#include <iostream>

#include "Config.h"
#include "Library.h"
#include "Menu.h"

int main() {
    Library lib(Config::DATA_DIR);

    std::cout << "Dang tai du lieu...\n";
    StorageReport loaded = lib.load();
    printStorageReport("Doc file", loaded);
    if (!loaded.allOk(true))
        std::cout << "Canh bao: co file loi (da doi ten thanh .bad), chay tiep voi du lieu doc duoc.\n";
    if (lib.books().size() == 0)
        std::cout << "(Chua co du lieu - vao muc 5 > 4 de nap du lieu mau)\n";
    lib.log("Khoi dong chuong trinh");

    runMainMenu(lib);

    std::cout << "\nDang luu du lieu truoc khi thoat...\n";
    StorageReport saved = lib.save();
    printStorageReport("Ghi file", saved);

    bool ok = saved.allOk(false);
    std::cout << (ok ? "Da luu. Tam biet!\n" : "LOI: khong luu duoc du lieu!\n");
    lib.log("Thoat chuong trinh");
    return ok ? 0 : 1;
}
