#include "BookTrie.h"
#include "LibraryManager.h"
#include <fstream>
#include <iomanip>
#include <iostream>
#include <string>
#include <vector>

using namespace std;

/**
 * Kiem thu Tuan 8: cay Trie (BookTrie) va chuc nang tim sach theo tien to ten.
 * TR01-TR13: kiem thu rieng lop BookTrie.
 * TR14-TR18: kiem thu tich hop trong LibraryManager (dong bo voi them / sua / xoa sach).
 *
 * Chay trong thu muc LibraryManagement (lenh `make test` da tu lam vay), KHONG chay o thu muc goc:
 * LibraryManager tu doc/ghi "LibraryManagement/data/...", chay o goc se ghi de du lieu that.
 */

struct TestCaseResult {
    string code;
    string name;
    string input;
    string expected;
    string actual;
    bool passed;
};

static vector<TestCaseResult> report;

static void addResult(const string& code, const string& name, const string& input,
                      const string& expected, bool ok, const string& failText = "That bai") {
    report.push_back({code, name, input, expected, ok ? expected : failText, ok});
}

int main() {
    // Bao ve du lieu that: neu thay file du lieu cua chuong trinh thi dang dung o thu muc goc
    ifstream realData("LibraryManagement/data/books.dat");
    if (realData.good()) {
        cout << "[!] Dang chay o thu muc goc cua repo. Hay chay trong thu muc LibraryManagement:\n"
             << "    cd LibraryManagement && ./test_trie\n"
             << "    (de kiem thu khong ghi de len du lieu that trong LibraryManagement/data)\n";
        return 1;
    }

    cout << "\n==========================================================================================================================================================\n";
    cout << "                              BANG KIEM THU TUAN 8 - CAY TRIE VA TIM SACH THEO TIEN TO TEN (AUTOCOMPLETE)\n";
    cout << "==========================================================================================================================================================\n";

    // TR01: Trie rong
    {
        BookTrie t;
        bool ok = t.size() == 0 && t.nodeCount() == 1 && t.countPrefix("a") == 0 && t.searchPrefix("a").empty();
        addResult("TR01", "Trie rong", "Chua them ten nao", "size=0, chi co nut goc, tim ra rong", ok);
    }

    // TR02: Them 1 ten va tim chinh xac
    {
        BookTrie t;
        t.insert("Lap trinh C++", "B1");
        vector<string> found = t.findExact("Lap trinh C++");
        bool ok = t.contains("Lap trinh C++") && found.size() == 1 && found[0] == "B1";
        addResult("TR02", "Them 1 ten, tim chinh xac", "insert('Lap trinh C++','B1')", "findExact tra ve [B1]", ok);
    }

    // TR03: Khong phan biet hoa thuong
    {
        BookTrie t;
        t.insert("Lap trinh C++", "B1");
        bool ok = t.contains("LAP TRINH c++") && t.countPrefix("lAp") == 1;
        addResult("TR03", "Khong phan biet hoa thuong", "Tim 'LAP TRINH c++', tien to 'lAp'", "Deu tim thay", ok);
    }

    // TR04: Dem so ket qua theo tien to
    {
        BookTrie t;
        t.insert("Lap trinh C++", "B1");
        t.insert("Lap trinh Python", "B2");
        t.insert("Lao Hac", "B3");
        t.insert("Toan roi rac", "B4");
        bool ok = t.countPrefix("la") == 3 && t.countPrefix("lap") == 2 && t.countPrefix("lap trinh p") == 1;
        addResult("TR04", "Dem so ket qua theo tien to", "4 ten; dem 'la','lap','lap trinh p'", "3 / 2 / 1", ok);
    }

    // TR05: Goi y sap theo thu tu ten
    {
        BookTrie t;
        t.insert("Lap trinh C++", "B1");
        t.insert("Lao Hac", "B3");
        t.insert("Lap trinh Python", "B2");
        vector<string> v = t.searchPrefix("la");
        bool ok = v.size() == 3 && v[0] == "B3" && v[1] == "B1" && v[2] == "B2";
        addResult("TR05", "Goi y sap theo thu tu ten", "Tien to 'la'", "Lao Hac, Lap trinh C++, ... Python", ok);
    }

    // TR06: Gioi han so goi y
    {
        BookTrie t;
        for (int i = 0; i < 15; ++i) t.insert("Sach " + to_string(i), "S" + to_string(i));
        bool ok = t.searchPrefix("sach", 10).size() == 10 && t.countPrefix("sach") == 15;
        addResult("TR06", "Gioi han so goi y", "15 ten 'Sach i', limit=10", "Tra 10 goi y, tong so = 15", ok);
    }

    // TR07: Tien to khong ton tai
    {
        BookTrie t;
        t.insert("Lap trinh C++", "B1");
        bool ok = t.searchPrefix("xyz").empty() && t.countPrefix("xyz") == 0;
        addResult("TR07", "Tien to khong ton tai", "Tim 'xyz'", "Khong co ket qua", ok);
    }

    // TR08: Tien to khong phai ten sach
    {
        BookTrie t;
        t.insert("Lap trinh C++", "B1");
        bool ok = !t.contains("Lap trinh") && t.countPrefix("Lap trinh") == 1;
        addResult("TR08", "Tien to khong phai ten sach", "contains('Lap trinh')", "false, nhung dem tien to = 1", ok);
    }

    // TR09: Hai sach trung ten, khac ISBN
    {
        BookTrie t;
        t.insert("Lap trinh C++", "B1");
        t.insert("lap trinh c++", "B2");
        bool ok = t.findExact("Lap trinh C++").size() == 2 && t.size() == 2;
        addResult("TR09", "Hai sach trung ten, khac ISBN", "2 sach ten 'Lap trinh C++'", "Cung 1 nut, giu ca 2 ISBN", ok);
    }

    // TR10: Xoa ten, cat nut thua
    {
        BookTrie t;
        t.insert("Lap trinh C++", "B1");
        t.insert("Lap trinh Python", "B2");
        size_t before = t.nodeCount();
        bool removed = t.remove("Lap trinh Python", "B2");
        bool ok = removed && t.nodeCount() == before - 6 && t.countPrefix("lap trinh") == 1;
        addResult("TR10", "Xoa ten, cat nut thua", "Xoa 'Lap trinh Python'", "Cat 6 nut 'python', con 1 ten", ok);
    }

    // TR11: Xoa dung ten nhung sai ISBN
    {
        BookTrie t;
        t.insert("Lap trinh C++", "B1");
        bool ok = !t.remove("Lap trinh C++", "B9") && t.size() == 1 && t.contains("Lap trinh C++");
        addResult("TR11", "Xoa dung ten nhung sai ISBN", "remove('Lap trinh C++','B9')", "Tra false, Trie khong doi", ok);
    }

    // TR12: Xoa het chi con goc
    {
        BookTrie t;
        t.insert("Lao Hac", "B1");
        t.insert("Lap trinh C++", "B2");
        bool ok = t.remove("Lao Hac", "B1") && t.remove("Lap trinh C++", "B2") && t.size() == 0 && t.nodeCount() == 1;
        addResult("TR12", "Xoa het chi con goc", "Them 2 ten roi xoa ca 2", "size=0, nodeCount=1", ok);
    }

    // TR13: Chu so va ky tu dac biet
    {
        BookTrie t;
        t.insert("C++ nang cao 2024", "B1");
        t.insert("Tieng Nhat N5", "B2");
        bool ok = t.countPrefix("c++") == 1 && t.contains("tieng nhat n5") && BookTrie::normalize("C++ & Java!") == "c++  java";
        addResult("TR13", "Chu so va ky tu dac biet", "'C++ nang cao 2024', 'Tieng Nhat N5'", "Tim duoc; ky tu la bi bo qua", ok);
    }

    // TR14: LibraryManager - them sach thi tim duoc theo tien to
    {
        LibraryManager mgr;
        string err;
        mgr.addBook(Book("978-01", "Lap trinh C++", "Nguyen Van A", "IT", 2020, 3), err);
        mgr.addBook(Book("978-02", "Lap trinh Python", "Tran Thi B", "IT", 2021, 2), err);
        mgr.addBook(Book("978-03", "Lao Hac", "Nam Cao", "Van hoc", 1943, 5), err);
        size_t total = 0;
        vector<Book> r = mgr.searchByTitlePrefix("LAP", 10, &total);
        bool ok = total == 2 && r.size() == 2 && r[0].ISBN == "978-01" && r[1].ISBN == "978-02";
        addResult("TR14", "Them sach -> tim theo tien to", "3 sach; tim 'LAP'", "2 sach, dung thu tu ten", ok);
    }

    // TR15: LibraryManager - doi ten sach thi chi muc Trie cap nhat
    {
        LibraryManager mgr;
        string err;
        mgr.addBook(Book("978-02", "Lap trinh Python", "Tran Thi B", "IT", 2021, 2), err);
        Book edited = *mgr.searchByISBN("978-02");
        edited.title = "Ky thuat lap trinh";
        bool updated = mgr.updateBook("978-02", edited, err);
        size_t oldTotal = 0, newTotal = 0;
        mgr.searchByTitlePrefix("lap trinh p", 0, &oldTotal);
        mgr.searchByTitlePrefix("ky thuat", 0, &newTotal);
        bool ok = updated && oldTotal == 0 && newTotal == 1;
        addResult("TR15", "Doi ten sach -> Trie cap nhat", "Doi ten 978-02 sang 'Ky thuat...'", "Ten cu mat, ten moi tim duoc", ok);
    }

    // TR16: LibraryManager - xoa sach thi khong con trong ket qua
    {
        LibraryManager mgr;
        string err;
        mgr.addBook(Book("978-01", "Lap trinh C++", "Nguyen Van A", "IT", 2020, 3), err);
        mgr.addBook(Book("978-04", "Lap trinh C++", "Le Van C", "IT", 2024, 1), err);
        bool removed = mgr.removeBook("978-01", err);
        size_t total = 0;
        vector<Book> r = mgr.searchByTitlePrefix("lap trinh c", 0, &total);
        bool ok = removed && total == 1 && r.size() == 1 && r[0].ISBN == "978-04";
        addResult("TR16", "Xoa sach -> khong con trong KQ", "2 sach trung ten; xoa 978-01", "Chi con 978-04", ok);
    }

    // TR17: LibraryManager - them sach that bai thi Trie khong doi
    {
        LibraryManager mgr;
        string err;
        mgr.addBook(Book("978-03", "Lao Hac", "Nam Cao", "Van hoc", 1943, 5), err);
        bool rejected = !mgr.addBook(Book("978-03", "Trung ISBN", "X", "IT", 2020, 1), err);
        size_t total = 0;
        mgr.searchByTitlePrefix("trung", 0, &total);
        bool ok = rejected && total == 0 && mgr.getTitleTrie().size() == mgr.getTotalBooks();
        addResult("TR17", "Them loi -> Trie khong doi", "Them sach trung ISBN 978-03", "Tu choi, Trie van khop AVL", ok);
    }

    // TR18: Trie va tim tuan tu cho cung ket qua tren 1000 ten
    {
        BookTrie t;
        vector<string> titles;
        const char* const words[] = {"lap", "trinh", "cau", "truc", "du", "lieu", "kinh", "te", "van", "hoc"};
        for (int i = 0; i < 1000; ++i) {
            string title = string(words[i % 10]) + " " + words[(i / 10) % 10] + " " + to_string(i);
            titles.push_back(BookTrie::normalize(title));
            t.insert(title, to_string(i));
        }
        const char* const prefixes[] = {"l", "lap", "lap t", "kinh te 5", "van", "xyz", "du lieu 9"};
        bool ok = true;
        for (const char* p : prefixes) {
            size_t scan = 0;
            for (size_t i = 0; i < titles.size(); ++i)
                if (titles[i].compare(0, string(p).size(), p) == 0) ++scan;
            if (t.countPrefix(p) != scan || t.searchPrefix(p).size() != scan) ok = false;
        }
        addResult("TR18", "Trie va tim tuan tu cung KQ", "1000 ten, 7 tien to khac nhau", "So ket qua khop o moi tien to", ok);
    }

    // In bang ket qua
    cout << "+--------+--------------------------------+--------------------------------------+---------------------------------------+---------------------------------------+--------+\n";
    cout << "| Ma TC  | Noi dung kiem thu              | Du lieu dau vao                      | Ket qua mong doi                      | Ket qua thuc te                       | Status |\n";
    cout << "+--------+--------------------------------+--------------------------------------+---------------------------------------+---------------------------------------+--------+\n";

    int passCount = 0;
    for (const auto& r : report) {
        cout << "| " << left << setw(6) << r.code
             << " | " << left << setw(30) << r.name
             << " | " << left << setw(36) << r.input
             << " | " << left << setw(37) << r.expected
             << " | " << left << setw(37) << r.actual
             << " | " << (r.passed ? "\033[32mPASS\033[0m  " : "\033[31mFAIL\033[0m  ")
             << " |\n";
        if (r.passed) passCount++;
    }

    cout << "+--------+--------------------------------+--------------------------------------+---------------------------------------+---------------------------------------+--------+\n";
    cout << "\n>>> TONG KET TUAN 8 (TRIE): " << passCount << "/" << report.size() << " TEST CASES DAT YEU CAU (TY LE: "
         << (passCount * 100 / report.size()) << "%).\n\n";

    return (passCount == (int)report.size()) ? 0 : 1;
}
