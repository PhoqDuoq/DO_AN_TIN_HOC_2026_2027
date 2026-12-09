// test_week5.cpp - Kiem thu tu dong tuan 5 + 6 + Trie: LinkedList, DynamicArray, Date, File I/O, Library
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
#include "Trie.h"
#include "Config.h"
#include "StringUtils.h"
#include "TrieBenchmark.h"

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

static Reader makeReader(const char* cmnd, int card) {
    Reader r = makeEmpty<Reader>();
    std::strcpy(r.cmnd, cmnd);
    std::strcpy(r.fullName, "Doc gia test");
    std::strcpy(r.email, "a@b.com");
    std::strcpy(r.phone, "0900000000");
    r.cardType = card;
    return r;
}

void testLibrary() {
    std::cout << "[Library - them/xoa/luu/doc lai]\n";
    Library lib("tests");
    generateSampleData(lib);
    CHECK(lib.books().size() == 50);
    CHECK(lib.readers().size() == 20);
    CHECK(lib.loans().size() == 30);
    CHECK(lib.history().size() == 50);   // 30 lan muon + 20 lan tra
    CHECK(lib.loans().countIf([](const LoanSlip& s) { return s.status == LOAN_BORROWING; }) == 10);
    CHECK(lib.loans().countIf([](const LoanSlip& s) { return s.fine > 0; }) == 5);
    CHECK(!lib.addBook(makeBook("978-604-01001", "Trung", "CNTT", 1)));   // trung ISBN

    std::string id;
    CHECK(lib.borrowBook("079204001006", "978-604-01002", D(1, 12, 2026), id) == LoanError::None);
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
    CHECK(lib2.borrowBook("079204001002", "978-604-05010", D(2, 12, 2026), id) == LoanError::HasOverdue);
    CHECK(lib2.borrowBook("079204001005", "978-604-05010", D(2, 12, 2026), id) == LoanError::None);
    CHECK(id == "PM00032");   // khong cap lai ma PM00031 da huy (van con trong lich su)

    const char* files[] = {"books.dat", "readers.dat", "loans.dat", "history.dat", "log.txt"};
    for (const char* f : files) std::remove((std::string("tests/") + f).c_str());
}

void testBorrowReturn() {
    std::cout << "[Muon - tra sach (tuan 6)]\n";
    Library lib("tests");
    lib.addBook(makeBook("B1", "Sach 1", "CNTT", 1));
    lib.addBook(makeBook("B2", "Sach 2", "CNTT", 5));
    lib.addBook(makeBook("B3", "Sach 3", "Van hoc", 5));
    lib.addBook(makeBook("B4", "Sach 4", "Van hoc", 5));
    lib.addReader(makeReader("R1", CARD_STUDENT));   // toi da 3 cuon, 14 ngay
    lib.addReader(makeReader("R2", CARD_NORMAL));    // toi da 5 cuon, 21 ngay

    std::string id;
    Date d0 = D(1, 11, 2026);
    CHECK(lib.borrowBook("R9", "B1", d0, id) == LoanError::ReaderNotFound);
    CHECK(lib.borrowBook("R1", "B9", d0, id) == LoanError::BookNotFound);

    CHECK(lib.borrowBook("R1", "B1", d0, id) == LoanError::None);
    CHECK(id == "PM00001");
    CHECK(lib.findLoan(id)->dueDate.day == 15);                   // the SV: 14 ngay
    CHECK(lib.findBook("B1")->available == 0 && lib.findReader("R1")->currentLoans == 1);
    CHECK(lib.borrowBook("R2", "B1", d0, id) == LoanError::OutOfStock);

    CHECK(lib.borrowBook("R1", "B2", d0, id) == LoanError::None);
    CHECK(lib.borrowBook("R1", "B2", d0, id) == LoanError::AlreadyBorrowing);
    CHECK(lib.borrowBook("R1", "B3", d0, id) == LoanError::None);
    CHECK(lib.borrowBook("R1", "B4", d0, id) == LoanError::LimitReached);   // the SV toi da 3

    CHECK(lib.borrowBook("R2", "B4", d0, id) == LoanError::None);
    CHECK(lib.findLoan(id)->dueDate.day == 22);                   // the thuong: 21 ngay

    long fine = -1;
    CHECK(lib.returnBook("PM00002", D(15, 11, 2026), fine) == LoanError::None);   // dung han
    CHECK(fine == 0);
    CHECK(lib.returnBook("PM00002", D(16, 11, 2026), fine) == LoanError::AlreadyReturned);
    CHECK(lib.returnBook("PM99999", D(16, 11, 2026), fine) == LoanError::LoanNotFound);
    CHECK(lib.returnBook("PM00001", D(31, 10, 2026), fine) == LoanError::InvalidDate);

    // 20/11: R1 con PM00001, PM00003 qua han -> khong duoc muon them
    CHECK(lib.hasOverdue("R1", D(20, 11, 2026)));
    CHECK(lib.borrowBook("R1", "B4", D(20, 11, 2026), id) == LoanError::HasOverdue);

    CHECK(lib.returnBook("PM00001", D(20, 11, 2026), fine) == LoanError::None);
    CHECK(fine == 5 * Config::FINE_PER_DAY);                      // tre 5 ngay
    CHECK(lib.findBook("B1")->available == 1);
    CHECK(lib.returnBook("PM00003", addDays(D(15, 11, 2026), 100), fine) == LoanError::None);
    CHECK(fine == Config::FINE_MAX);                              // cham tran
    CHECK(lib.findReader("R1")->currentLoans == 0 && lib.findReader("R1")->totalLoans == 3);
    CHECK(lib.history().size() == 7);                             // 4 muon + 3 tra
    CHECK(lib.history()[6].fine == Config::FINE_MAX);

    CHECK(calculateFine(D(10, 1, 2027), D(9, 1, 2027)) == 0);     // tra som
    CHECK(calculateFine(D(28, 2, 2028), D(1, 3, 2028)) == 2 * Config::FINE_PER_DAY);   // nam nhuan
    std::remove("tests/log.txt");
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

void testTrie() {
    std::cout << "[Trie]\n";
    Trie t;
    CHECK(t.wordCount() == 0 && t.nodeCount() == 1);
    t.insert("Lap trinh C++", "B1");
    t.insert("Lap trinh Python", "B2");
    t.insert("Lao Hac", "B3");
    t.insert("lap trinh c++", "B4");               // trung ten (khac hoa/thuong) -> cung nut
    CHECK(t.wordCount() == 4);
    CHECK(t.countPrefix("la") == 4);
    CHECK(t.countPrefix("LAP") == 3);               // khong phan biet hoa thuong
    CHECK(t.countPrefix("lap trinh p") == 1);
    CHECK(t.countPrefix("x") == 0);
    const DynamicArray<std::string>* exact = t.findExact("Lap trinh C++");
    CHECK(exact && exact->size() == 2);
    CHECK(t.findExact("Lap trinh") == nullptr);    // chi la tien to, khong phai ten

    DynamicArray<std::string> out;
    t.collectByPrefix("la", 0, out);
    CHECK(out.size() == 4);
    CHECK(out[0] == "B3");                          // "lao" < "lap" theo bang chu cai
    t.collectByPrefix("la", 2, out);
    CHECK(out.size() == 2);                         // gioi han so goi y
    t.collectByPrefix("zz", 0, out);
    CHECK(out.empty());

    size_t nodesBefore = t.nodeCount();
    CHECK(t.remove("Lap trinh Python", "B2"));
    CHECK(t.nodeCount() == nodesBefore - 6);        // cat "python" (6 nut chi thuoc ten nay)
    CHECK(!t.remove("Lap trinh Python", "B2"));
    CHECK(!t.remove("Lap trinh C++", "B9"));        // dung ten, sai ISBN
    CHECK(t.countPrefix("lap") == 2);
    CHECK(t.remove("Lap trinh C++", "B1") && t.remove("Lap trinh C++", "B4") && t.remove("Lao Hac", "B3"));
    CHECK(t.wordCount() == 0 && t.nodeCount() == 1);   // xoa het -> chi con goc

    CHECK(Trie::normalize("C++ & Java!") == "c++  java");
}

void testLibraryTrie() {
    std::cout << "[Library + Trie]\n";
    Library lib("tests");
    generateSampleData(lib);
    DynamicArray<std::string> isbns;
    CHECK(lib.searchTitlePrefix("kinh te", 0, isbns) == 3);   // vi mo, vi mo nang cao, luong
    CHECK(isbns.size() == 3);
    CHECK(lib.searchTitlePrefix("tieng", 3, isbns) == 5 && isbns.size() == 3);

    Book b = *lib.findBook("978-604-01001");
    std::strcpy(b.title, "Ky thuat lap trinh");
    CHECK(lib.updateBook(b));
    CHECK(lib.searchTitlePrefix("lap trinh c", 0, isbns) == 0);   // ten cu da bi go
    CHECK(lib.searchTitlePrefix("ky thuat", 0, isbns) == 1);

    lib.addBook(makeBook("NEW-1", "Lap trinh Java", "CNTT", 1));
    CHECK(lib.searchTitlePrefix("lap trinh", 0, isbns) == 2);     // Python + Java
    CHECK(lib.removeBook("NEW-1") == RemoveResult::Ok);
    CHECK(lib.searchTitlePrefix("lap trinh", 0, isbns) == 1);

    // Sau khi luu va doc lai, chi muc Trie duoc dung lai tu danh sach sach
    CHECK(lib.save().allOk(false));
    Library lib2("tests");
    lib2.load();
    CHECK(lib2.titleIndex().wordCount() == 50);
    CHECK(lib2.searchTitlePrefix("ky thuat", 0, isbns) == 1);

    BenchmarkResult r = runTrieBenchmark(2000, 200);
    CHECK(r.sameResults);                                          // Trie va tuan tu cung ket qua

    const char* files[] = {"books.dat", "readers.dat", "loans.dat", "history.dat", "log.txt"};
    for (const char* f : files) std::remove((std::string("tests/") + f).c_str());
}

int main() {
    testLinkedList();
    testDynamicArray();
    testDate();
    testFileIO();
    testLibrary();
    testBorrowReturn();
    testValidation();
    testTrie();
    testLibraryTrie();
    std::cout << "\nKet qua: " << passed << " dat, " << failed << " loi\n";
    return failed == 0 ? 0 : 1;
}
