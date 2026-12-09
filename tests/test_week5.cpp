// test_week5.cpp - Kiem thu tu dong tuan 5: LinkedList, DynamicArray, Date, File I/O, Library
#include <iostream>
#include <cstring>
#include <string>
#include "Models.h"
#include "LinkedList.h"
#include "DynamicArray.h"
#include "FileIO.h"
#include "Library.h"
#include "SampleData.h"
#include "InputUtils.h"

static int passed = 0, failed = 0;
#define CHECK(cond) do { \
    if (cond) { ++passed; } \
    else { ++failed; std::cout << "  FAIL dong " << __LINE__ << ": " #cond "\n"; } \
} while (0)

static Book makeBook(const char* isbn, const char* title, const char* cat, int qty) {
    Book b; std::memset(&b, 0, sizeof(b));
    std::strcpy(b.isbn, isbn); std::strcpy(b.title, title);
    std::strcpy(b.author, "Tac gia"); std::strcpy(b.category, cat);
    b.publishYear = 2020; b.quantity = qty; b.available = qty;
    return b;
}
static Date D(int d, int m, int y) { Date x; makeDate(d, m, y, x); return x; }

void testLinkedList() {
    std::cout << "[LinkedList]\n";
    LinkedList<int> list;
    CHECK(list.empty());
    list.pushBack(2); list.pushBack(3); list.pushFront(1);
    CHECK(list.size() == 3);
    int* p = list.findIf([](int x) { return x == 3; });
    CHECK(p && *p == 3);
    CHECK(list.removeIf([](int x) { return x == 3; }));   // xoa cuoi -> tail phai cap nhat
    list.pushBack(4);
    int sum = 0; list.forEach([&](int x) { sum += x; });
    CHECK(sum == 1 + 2 + 4);
    CHECK(!list.removeIf([](int x) { return x == 99; }));
    CHECK(list.countIf([](int x) { return x > 1; }) == 2);
}

void testDynamicArray() {
    std::cout << "[DynamicArray]\n";
    DynamicArray<int> a;
    for (int i = 0; i < 1000; ++i) a.pushBack(i);
    CHECK(a.size() == 1000);
    CHECK(a[999] == 999);
    CHECK(a.getCapacity() >= 1000);
    a.removeAt(0);
    CHECK(a[0] == 1 && a.size() == 999);
    bool threw = false;
    try { a[5000]; } catch (const std::out_of_range&) { threw = true; }
    CHECK(threw);
    DynamicArray<int> b = a;   // copy sau
    b[0] = -1;
    CHECK(a[0] == 1);
}

void testDate() {
    std::cout << "[Date]\n";
    CHECK(daysBetween(D(28, 2, 2024), D(1, 3, 2024)) == 2);   // nam nhuan
    CHECK(daysBetween(D(28, 2, 2026), D(1, 3, 2026)) == 1);
    Date x = addDays(D(25, 12, 2026), 14);
    CHECK(x.day == 8 && x.month == 1 && x.year == 2027);
    Date p; CHECK(parseDate("05/11/2026", p) && p.day == 5 && p.month == 11);
    CHECK(!parseDate("31/02/2026", p));
    CHECK(!parseDate("abc", p));
}

void testFileIO() {
    std::cout << "[File I/O]\n";
    DynamicArray<Book> books;
    books.pushBack(makeBook("978-001", "Lap trinh C++", "CNTT", 3));
    books.pushBack(makeBook("978-002", "Cau truc du lieu", "CNTT", 2));
    CHECK(saveBinary("tests/test_books.dat", books) == FILE_OK);

    DynamicArray<Book> loaded;
    CHECK(loadBinary("tests/test_books.dat", loaded) == FILE_OK);
    CHECK(loaded.size() == 2);
    CHECK(std::strcmp(loaded[1].title, "Cau truc du lieu") == 0);

    CHECK(loadBinary("tests/khong_co.dat", loaded) == FILE_NOT_FOUND);

    // File sai loai: doc file sach nhu file doc gia -> phai bao sai dinh dang
    DynamicArray<Reader> wrong;
    CHECK(loadBinary("tests/test_books.dat", wrong) == FILE_BAD_FORMAT);

    // File rac
    { std::ofstream f("tests/test_garbage.dat", std::ios::binary); f << "xyz"; }
    CHECK(loadBinary("tests/test_garbage.dat", loaded) == FILE_BAD_FORMAT);

    CHECK(appendLog("tests/test_log.txt", "Test ghi log"));
    std::remove("tests/test_books.dat");
    std::remove("tests/test_garbage.dat");
    std::remove("tests/test_log.txt");
}

void testLibrary() {
    std::cout << "[Library - them/xoa/luu/doc lai]\n";
    Library lib("tests");
    generateSampleData(lib);
    CHECK(lib.books().size() == 50);
    CHECK(lib.readers().size() == 20);
    CHECK(lib.loans().size() == 30);
    CHECK(lib.history().size() == 30);
    CHECK(!lib.addBook(makeBook("978-604-01001", "Trung", "CNTT", 1)));   // trung ISBN

    std::string id;
    CHECK(lib.addLoan("khong-co", "978-604-01001", D(1, 11, 2026), 14, id) == LoanError::ReaderNotFound);
    CHECK(lib.addLoan("079204001001", "khong-co", D(1, 11, 2026), 14, id) == LoanError::BookNotFound);
    CHECK(lib.addLoan("079204001001", "978-604-01002", D(1, 11, 2026), 14, id) == LoanError::None);
    CHECK(id == "PM00031");
    CHECK(lib.removeBook("978-604-01002") == RemoveResult::InUse);   // dang co nguoi muon
    CHECK(lib.removeLoan("PM00031"));
    CHECK(!lib.removeLoan("PM00031"));
    CHECK(lib.removeBook("khong-co") == RemoveResult::NotFound);

    CHECK(lib.save().allOk(false));
    Library lib2("tests");
    CHECK(lib2.load().allOk(false));
    CHECK(lib2.books().size() == 50 && lib2.readers().size() == 20 && lib2.loans().size() == 30);
    const Book* b = lib2.findBook("978-604-01001");
    CHECK(b && std::strcmp(b->title, "Lap trinh C++") == 0);
    CHECK(lib2.findReader("079204001020") != nullptr);
    CHECK(lib2.addLoan("079204001005", "978-604-05010", D(2, 11, 2026), 14, id) == LoanError::None);
    CHECK(id == "PM00032");   // khong cap lai ma PM00031 da xoa (van con trong lich su)

    const char* files[] = {"books.dat", "readers.dat", "loans.dat", "history.dat", "log.txt"};
    for (const char* f : files) std::remove((std::string("tests/") + f).c_str());
}

void testValidation() {
    std::cout << "[Kiem tra du lieu nhap]\n";
    CHECK(isValidEmail("a@b.com"));
    CHECK(!isValidEmail("ab.com"));
    CHECK(!isValidEmail("@b.com"));
    CHECK(!isValidEmail("a@bcom"));
    CHECK(isValidPhone("0901234567"));
    CHECK(!isValidPhone("09012"));
    CHECK(!isValidPhone("09012345a7"));
}

int main() {
    testLinkedList();
    testDynamicArray();
    testDate();
    testFileIO();
    testLibrary();
    testValidation();
    std::cout << "\nKet qua: " << passed << " dat, " << failed << " loi\n";
    return failed == 0 ? 0 : 1;
}
