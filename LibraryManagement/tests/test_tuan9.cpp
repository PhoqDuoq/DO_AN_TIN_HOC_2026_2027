#include "BookGraph.h"
#include "BorrowLinkedList.h"
#include "BorrowRecord.h"
#include "LibraryManager.h"
#include "ReaderHashTable.h"
#include "TransactionArray.h"
#include <cstdio>
#include <iomanip>
#include <iostream>
#include <string>
#include <vector>

#ifdef _WIN32
#include <direct.h>
#define MAKE_DIR(path) _mkdir(path)
#define CHANGE_DIR(path) _chdir(path)
#else
#include <sys/stat.h>
#include <unistd.h>
#define MAKE_DIR(path) mkdir(path, 0755)
#define CHANGE_DIR(path) chdir(path)
#endif

using namespace std;

/**
 * Kiem thu Tuan 9: bo sung cac CTDL chua co test rieng va kiem thu tich hop toan luong.
 *   HT01-HT08: bang bam doc gia (ReaderHashTable)
 *   LL01-LL05: danh sach lien ket phieu muon (BorrowLinkedList)
 *   TA01-TA02: mang lich su giao dich (TransactionArray)
 *   GR01-GR06: do thi goi y sach (BookGraph: BFS, DFS, duong di ngan nhat)
 *   IT01-IT10: tich hop trong LibraryManager (muon / tra / phat / xoa / luu file / goi y)
 *
 * Cac test tich hop chay trong thu muc tam "test_sandbox" (tu tao), nen chay o dau cung duoc
 * va KHONG dong vao du lieu that trong LibraryManagement/data.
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

static Reader makeReader(const string& cmnd, const string& name) {
    Reader r;
    r.CMND = cmnd;
    r.fullName = name;
    r.email = "sv@hcmue.edu.vn";
    r.phone = "0900000000";
    r.cardType = "Student";
    return r;
}

// Xoa toan bo file du lieu trong thu muc tam de moi test tich hop bat dau tu trang thai rong
static void resetSandboxData() {
    const char* const names[] = {"books.dat", "readers.dat", "borrows.dat", "transactions.dat"};
    for (const char* name : names) {
        string path = string("LibraryManagement/data/") + name;
        remove(path.c_str());
        remove((path + ".bak").c_str());
    }
}

static bool enterSandbox() {
    MAKE_DIR("test_sandbox");
    if (CHANGE_DIR("test_sandbox") != 0) return false;
    MAKE_DIR("LibraryManagement");
    MAKE_DIR("LibraryManagement/data");
    resetSandboxData();
    return true;
}

static void leaveSandbox() {
    resetSandboxData();
    remove("LibraryManagement/data");
    remove("LibraryManagement");
    if (CHANGE_DIR("..") == 0) remove("test_sandbox");
}

// Tao 1 thu vien nho dung chung cho cac test tich hop
static void seedLibrary(LibraryManager& mgr) {
    string err;
    mgr.addBook(Book("978-01", "Lap trinh C++", "Nguyen Van A", "IT", 2020, 1), err);
    mgr.addBook(Book("978-02", "Cau truc du lieu", "Tran Thi B", "IT", 2021, 2), err);
    mgr.addBook(Book("978-03", "Giai thuat", "Le Van C", "IT", 2019, 2), err);
    mgr.addBook(Book("978-04", "Lao Hac", "Nam Cao", "Van hoc", 1943, 3), err);
    mgr.addReader(makeReader("079200000001", "Truong Phuc Loc"));
    mgr.addReader(makeReader("079200000002", "Duong Hoai Phong"));
}

int main() {
    cout << "\n==========================================================================================================================================================\n";
    cout << "                         BANG KIEM THU TUAN 9 - BANG BAM, DANH SACH LIEN KET, MANG, DO THI VA KIEM THU TICH HOP TOAN LUONG\n";
    cout << "==========================================================================================================================================================\n";

    // ===================== BANG BAM DOC GIA =====================

    // HT01: Them va tim doc gia
    {
        ReaderHashTable table;
        bool ins = table.insert(makeReader("079200000001", "Nguyen Van A"));
        const Reader* found = table.find("079200000001");
        bool ok = ins && table.size() == 1 && found && found->fullName == "Nguyen Van A";
        addResult("HT01", "Them va tim doc gia", "CMND 079200000001", "Tim thay dung ho ten, size=1", ok);
    }

    // HT02: Tu choi CMND trung
    {
        ReaderHashTable table;
        table.insert(makeReader("079200000001", "Nguyen Van A"));
        bool dup = table.insert(makeReader("079200000001", "Tran Van B"));
        bool ok = !dup && table.size() == 1 && table.find("079200000001")->fullName == "Nguyen Van A";
        addResult("HT02", "Tu choi CMND trung", "Them 2 lan cung CMND", "Lan 2 bi tu choi, giu ban cu", ok);
    }

    // HT03: Tu choi du lieu rong
    {
        ReaderHashTable table;
        bool noId = table.insert(makeReader("", "Nguyen Van A"));
        bool noName = table.insert(makeReader("079200000009", ""));
        bool ok = !noId && !noName && table.size() == 0;
        addResult("HT03", "Tu choi CMND / ho ten rong", "CMND rong; ho ten rong", "Ca 2 bi tu choi, size=0", ok);
    }

    // HT04: Tim CMND khong ton tai
    {
        ReaderHashTable table;
        table.insert(makeReader("079200000001", "Nguyen Van A"));
        bool ok = table.find("999999999999") == nullptr && table.find("") == nullptr;
        addResult("HT04", "Tim CMND khong ton tai", "Tim '999999999999' va ''", "Tra ve nullptr", ok);
    }

    // HT05: Cap nhat doc gia
    {
        ReaderHashTable table;
        table.insert(makeReader("079200000001", "Nguyen Van A"));
        bool upd = table.update(makeReader("079200000001", "Nguyen Van A2"));
        bool missing = table.update(makeReader("000", "Ai do"));
        bool ok = upd && !missing && table.find("079200000001")->fullName == "Nguyen Van A2";
        addResult("HT05", "Cap nhat doc gia", "Doi ten; cap nhat CMND khong co", "Doi dung, CMND la bi tu choi", ok);
    }

    // HT06: Xoa doc gia
    {
        ReaderHashTable table;
        table.insert(makeReader("079200000001", "Nguyen Van A"));
        table.insert(makeReader("079200000002", "Tran Van B"));
        bool rm = table.remove("079200000001");
        bool again = table.remove("079200000001");
        bool ok = rm && !again && table.size() == 1 && !table.find("079200000001") && table.find("079200000002");
        addResult("HT06", "Xoa doc gia", "Xoa 1 trong 2; xoa lai lan 2", "size=1, lan 2 bao khong co", ok);
    }

    // HT07: Va cham trong cung bucket (chaining)
    {
        ReaderHashTable table(1);   // 1 bucket: moi khoa deu va cham
        for (int i = 0; i < 50; ++i) table.insert(makeReader("CM" + to_string(i), "Doc gia " + to_string(i)));
        bool allFound = true;
        for (int i = 0; i < 50; ++i) {
            const Reader* r = table.find("CM" + to_string(i));
            if (!r || r->fullName != "Doc gia " + to_string(i)) allFound = false;
        }
        table.remove("CM25");
        bool ok = allFound && table.size() == 49 && !table.find("CM25") && table.find("CM49");
        addResult("HT07", "Va cham trong 1 bucket", "50 doc gia, bang 1 bucket", "Tim du 50, xoa giua chuoi dung", ok);
    }

    // HT08: Nhieu du lieu, toVector va clear
    {
        ReaderHashTable table;
        for (int i = 0; i < 10000; ++i) table.insert(makeReader(to_string(100000 + i), "DG"));
        bool sizeOk = table.size() == 10000 && table.toVector().size() == 10000;
        bool indexOk = table.bucketIndex("079200000001") < table.bucketCount();
        table.clear();
        bool ok = sizeOk && indexOk && table.size() == 0 && !table.find("100000");
        addResult("HT08", "10.000 doc gia, toVector/clear", "Them 10.000 roi clear()", "Du 10.000, sau clear size=0", ok);
    }

    // ===================== DANH SACH LIEN KET PHIEU MUON =====================

    // LL01: Danh sach rong
    {
        BorrowLinkedList list;
        bool ok = list.isEmpty() && list.size() == 0 && list.find(1) == nullptr && list.toVector().empty();
        addResult("LL01", "Danh sach phieu muon rong", "Chua them phieu nao", "isEmpty, size=0, find=nullptr", ok);
    }

    // LL02: Them cuoi giu dung thu tu
    {
        BorrowLinkedList list;
        for (int id = 1; id <= 3; ++id)
            list.pushBack(new BorrowRecord(id, "978-0" + to_string(id), "CM1", "2027-01-01", "2027-01-15"));
        vector<BorrowRecord> v = list.toVector();
        bool ok = list.size() == 3 && v.size() == 3 && v[0].getBorrowId() == 1 && v[2].getBorrowId() == 3;
        addResult("LL02", "Them cuoi giu thu tu", "pushBack phieu 1, 2, 3", "Thu tu 1 -> 2 -> 3, size=3", ok);
    }

    // LL03: Tim phieu theo ma
    {
        BorrowLinkedList list;
        list.pushBack(new BorrowRecord(10, "978-01", "CM1", "2027-01-01", "2027-01-15"));
        list.pushBack(new BorrowRecord(20, "978-02", "CM2", "2027-01-02", "2027-01-16"));
        BorrowRecord* r = list.find(20);
        bool ok = r && r->getBookISBN() == "978-02" && list.find(30) == nullptr;
        addResult("LL03", "Tim phieu theo ma", "Tim #20 va #30", "#20 dung sach, #30 khong co", ok);
    }

    // LL04: Xoa dau, giua, cuoi
    {
        BorrowLinkedList list;
        for (int id = 1; id <= 5; ++id)
            list.pushBack(new BorrowRecord(id, "978-01", "CM1", "2027-01-01", "2027-01-15"));
        list.remove(1);   // dau
        list.remove(3);   // giua
        list.remove(5);   // cuoi
        list.pushBack(new BorrowRecord(6, "978-01", "CM1", "2027-01-01", "2027-01-15"));  // tail phai dung
        vector<BorrowRecord> v = list.toVector();
        bool ok = v.size() == 3 && v[0].getBorrowId() == 2 && v[1].getBorrowId() == 4 && v[2].getBorrowId() == 6;
        addResult("LL04", "Xoa dau / giua / cuoi", "5 phieu; xoa #1 #3 #5; them #6", "Con 2 -> 4 -> 6", ok);
    }

    // LL05: Xoa ma khong co va clear
    {
        BorrowLinkedList list;
        list.pushBack(new BorrowRecord(1, "978-01", "CM1", "2027-01-01", "2027-01-15"));
        list.remove(99);
        bool kept = list.size() == 1;
        list.clear();
        bool ok = kept && list.isEmpty() && list.size() == 0;
        addResult("LL05", "Xoa ma khong co, clear", "Xoa #99; roi clear()", "Giu nguyen, sau clear rong", ok);
    }

    // ===================== MANG LICH SU GIAO DICH =====================

    // TA01: Them giao dich theo thu tu
    {
        TransactionArray arr;
        arr.addTransaction({1, "BORROW", "Muon #1", "2027-01-01 08:00"});
        arr.addTransaction({2, "RETURN", "Tra #1", "2027-01-05 09:00"});
        const vector<Transaction>& t = arr.getTransactions();
        bool ok = t.size() == 2 && t[0].type == "BORROW" && t[1].id == 2;
        addResult("TA01", "Them giao dich theo thu tu", "BORROW roi RETURN", "2 giao dich, dung thu tu", ok);
    }

    // TA02: Xoa theo id va clear
    {
        TransactionArray arr;
        for (int i = 1; i <= 4; ++i) arr.addTransaction({i, "X", "", ""});
        arr.removeTransaction(2);
        arr.removeTransaction(99);
        bool afterRemove = arr.getTransactions().size() == 3 && arr.getTransactions()[1].id == 3;
        arr.clear();
        bool ok = afterRemove && arr.getTransactions().empty();
        addResult("TA02", "Xoa giao dich, clear", "4 giao dich; xoa #2, #99; clear", "Con 3 (1,3,4), sau clear rong", ok);
    }

    // ===================== DO THI GOI Y SACH =====================
    //      0 -> 1 -> 3
    //      0 -> 2 -> 3 -> 4        5 (dinh co lap)
    BookGraph g;
    for (int i = 0; i <= 5; ++i) g.addBook(i);
    g.addEdge(0, 1); g.addEdge(0, 2); g.addEdge(1, 3); g.addEdge(2, 3); g.addEdge(3, 4);

    // GR01: BFS theo tung lop
    {
        vector<int> order = g.breadthFirst(0);
        bool ok = order == vector<int>({0, 1, 2, 3, 4});
        addResult("GR01", "BFS duyet theo lop", "Do thi 6 dinh, bat dau 0", "0 1 2 3 4 (khong co 5)", ok);
    }

    // GR02: DFS di sau truoc
    {
        vector<int> order = g.depthFirst(0);
        bool ok = order == vector<int>({0, 1, 3, 4, 2});
        addResult("GR02", "DFS di sau truoc", "Do thi 6 dinh, bat dau 0", "0 1 3 4 2", ok);
    }

    // GR03: Gioi han so dinh
    {
        bool ok = g.breadthFirst(0, 2) == vector<int>({0, 1}) && g.depthFirst(0, 3) == vector<int>({0, 1, 3}) &&
                  g.breadthFirst(0, 0).empty();
        addResult("GR03", "Gioi han so dinh tra ve", "BFS max 2, DFS max 3, max 0", "0 1 | 0 1 3 | rong", ok);
    }

    // GR04: Duong di ngan nhat
    {
        vector<int> path = g.shortestPath(0, 4);
        bool ok = path.size() == 4 && path.front() == 0 && path.back() == 4 && path[2] == 3;
        addResult("GR04", "Duong di ngan nhat", "Tu 0 den 4", "4 dinh: 0 -> (1|2) -> 3 -> 4", ok);
    }

    // GR05: Khong co duong / dinh khong ton tai
    {
        bool ok = g.shortestPath(0, 5).empty() && g.shortestPath(99, 0).empty() && g.breadthFirst(99).empty() &&
                  g.depthFirst(5) == vector<int>({5});
        addResult("GR05", "Khong co duong di", "0->5, 99->0, BFS(99), DFS(5)", "Rong, rong, rong, chi co 5", ok);
    }

    // GR06: Canh trung va canh tu than bi bo qua
    {
        BookGraph h;
        h.addEdge(1, 2); h.addEdge(1, 2); h.addEdge(1, 1);
        bool ok = h.breadthFirst(1) == vector<int>({1, 2}) && h.breadthFirst(2) == vector<int>({2});
        addResult("GR06", "Bo qua canh trung / tu than", "Them 1->2 hai lan, 1->1", "BFS(1) = 1 2, canh co huong", ok);
    }

    // ===================== KIEM THU TICH HOP (LibraryManager) =====================
    if (!enterSandbox()) {
        cout << "[!] Khong tao duoc thu muc tam test_sandbox, bo qua kiem thu tich hop.\n";
    } else {
        // IT01: Muon sach giam so luong va ghi lich su
        {
            resetSandboxData();
            LibraryManager mgr;
            seedLibrary(mgr);
            string err;
            size_t before = mgr.getTransactionHistory().size();
            bool ok1 = mgr.borrowBook(1, "978-02", "079200000001", "2027-01-01", "2027-01-15", err);
            const Book* b = mgr.searchByISBN("978-02");
            vector<Transaction> hist = mgr.getTransactionHistory();
            bool ok = ok1 && b && b->quantity == 1 && mgr.getBorrowRecords().size() == 1 &&
                      hist.size() == before + 1 && hist.back().type == "BORROW";
            addResult("IT01", "Muon sach -> giam so luong", "Muon 978-02 (con 2)", "Con 1, co 1 phieu, ghi BORROW", ok, err.empty() ? "That bai" : err);
        }

        // IT02: Cac truong hop muon khong hop le
        {
            resetSandboxData();
            LibraryManager mgr;
            seedLibrary(mgr);
            string e1, e2, e3, e4, e5, e6;
            mgr.borrowBook(1, "978-01", "079200000001", "2027-01-01", "2027-01-15", e1);   // lay cuon cuoi
            bool outOfStock = !mgr.borrowBook(2, "978-01", "079200000002", "2027-01-01", "2027-01-15", e2);
            bool noBook = !mgr.borrowBook(3, "999", "079200000001", "2027-01-01", "2027-01-15", e3);
            bool noReader = !mgr.borrowBook(4, "978-02", "000", "2027-01-01", "2027-01-15", e4);
            bool dupId = !mgr.borrowBook(1, "978-02", "079200000002", "2027-01-01", "2027-01-15", e5);
            bool badDate = !mgr.borrowBook(5, "978-02", "079200000002", "2027-02-30", "2027-01-15", e6);
            bool ok = outOfStock && noBook && noReader && dupId && badDate && mgr.getBorrowRecords().size() == 1;
            addResult("IT02", "Tu choi muon khong hop le", "Het sach, sai ISBN/CMND, trung ma, ngay sai", "Ca 5 bi tu choi, van 1 phieu", ok);
        }

        // IT03: Khong cho muon 2 lan cung 1 sach khi chua tra
        {
            resetSandboxData();
            LibraryManager mgr;
            seedLibrary(mgr);
            string e1, e2;
            mgr.borrowBook(1, "978-03", "079200000001", "2027-01-01", "2027-01-15", e1);
            bool ok = !mgr.borrowBook(2, "978-03", "079200000001", "2027-01-02", "2027-01-16", e2) &&
                      mgr.searchByISBN("978-03")->quantity == 1;
            addResult("IT03", "Chan muon trung khi chua tra", "Cung doc gia muon 978-03 hai lan", "Lan 2 bi tu choi, so luong = 1", ok);
        }

        // IT04: Tra dung han khong phat
        {
            resetSandboxData();
            LibraryManager mgr;
            seedLibrary(mgr);
            string err;
            long long fine = -1;
            mgr.borrowBook(1, "978-01", "079200000001", "2027-01-01", "2027-01-15", err);
            bool ret = mgr.returnBook(1, "2027-01-15", fine, err);
            vector<BorrowRecord> recs = mgr.getBorrowRecords();
            bool ok = ret && fine == 0 && mgr.searchByISBN("978-01")->quantity == 1 &&
                      recs.size() == 1 && recs[0].isReturned();
            addResult("IT04", "Tra dung han", "Han 15/01, tra 15/01", "Phat 0, so luong tro lai 1", ok);
        }

        // IT05: Tra tre tinh tien phat 1.000 VND / ngay
        {
            resetSandboxData();
            LibraryManager mgr;
            seedLibrary(mgr);
            string err;
            long long fine = -1;
            mgr.borrowBook(1, "978-04", "079200000002", "2027-01-25", "2027-01-30", err);
            bool ret = mgr.returnBook(1, "2027-02-02", fine, err);   // qua thang: tre 3 ngay
            bool ok = ret && fine == 3000 && mgr.getBorrowRecords()[0].getFineAmount() == 3000;
            addResult("IT05", "Tra tre tinh tien phat", "Han 30/01, tra 02/02", "Tre 3 ngay, phat 3.000 VND", ok);
        }

        // IT06: Tra khong hop le
        {
            resetSandboxData();
            LibraryManager mgr;
            seedLibrary(mgr);
            string err;
            long long fine = 0;
            mgr.borrowBook(1, "978-02", "079200000001", "2027-01-10", "2027-01-20", err);
            bool beforeBorrow = !mgr.returnBook(1, "2027-01-05", fine, err);
            bool noRecord = !mgr.returnBook(99, "2027-01-12", fine, err);
            mgr.returnBook(1, "2027-01-12", fine, err);
            bool twice = !mgr.returnBook(1, "2027-01-13", fine, err);
            bool ok = beforeBorrow && noRecord && twice && mgr.searchByISBN("978-02")->quantity == 2;
            addResult("IT06", "Tu choi tra khong hop le", "Tra truoc ngay muon, sai ma, tra 2 lan", "Ca 3 bi tu choi, so luong = 2", ok);
        }

        // IT07: Khong xoa sach / doc gia dang co phieu chua tra
        {
            resetSandboxData();
            LibraryManager mgr;
            seedLibrary(mgr);
            string err;
            long long fine = 0;
            mgr.borrowBook(1, "978-03", "079200000001", "2027-01-01", "2027-01-15", err);
            bool keepBook = !mgr.removeBook("978-03", err);
            bool keepReader = !mgr.removeReader("079200000001");
            bool keepRecord = !mgr.removeBorrowRecord(1);
            mgr.returnBook(1, "2027-01-10", fine, err);
            bool removedAfter = mgr.removeBorrowRecord(1) && mgr.removeBook("978-03", err) &&
                                mgr.removeReader("079200000001");
            bool ok = keepBook && keepReader && keepRecord && removedAfter &&
                      !mgr.searchByISBN("978-03") && !mgr.searchReader("079200000001");
            addResult("IT07", "Chan xoa khi dang muon", "Xoa sach/doc gia/phieu khi chua tra", "Bi chan; tra xong moi xoa duoc", ok);
        }

        // IT08: Luu file va doc lai (AVL, BST, Trie, Hash, phieu muon)
        {
            resetSandboxData();
            {
                LibraryManager mgr;
                seedLibrary(mgr);
                string err;
                mgr.borrowBook(7, "978-02", "079200000002", "2027-01-01", "2027-01-15", err);
            }
            LibraryManager reloaded;   // doi tuong moi, doc lai tu file
            size_t total = 0;
            reloaded.searchByTitlePrefix("lap", 10, &total);
            vector<BorrowRecord> recs = reloaded.getBorrowRecords();
            bool ok = reloaded.getTotalBooks() == 4 && reloaded.getTotalReaders() == 2 && total == 1 &&
                      reloaded.searchByTitle("Lao Hac").size() == 1 && reloaded.searchByISBN("978-02")->quantity == 1 &&
                      recs.size() == 1 && recs[0].getBorrowId() == 7 && reloaded.searchReader("079200000002");
            addResult("IT08", "Luu file va doc lai", "Tao du lieu, huy, tao manager moi", "4 sach, 2 doc gia, 1 phieu, Trie dung", ok);
        }

        // IT09: Goi y sach cung the loai bang BFS / DFS
        {
            resetSandboxData();
            LibraryManager mgr;
            seedLibrary(mgr);
            vector<Book> bfs = mgr.recommendBooksBFS("978-01", 10);
            vector<Book> dfs = mgr.recommendBooksDFS("978-01", 10);
            bool sameCategory = true;
            for (const Book& b : bfs) if (b.category != "IT" || b.ISBN == "978-01") sameCategory = false;
            bool ok = bfs.size() == 2 && dfs.size() == 2 && sameCategory &&
                      mgr.recommendBooksBFS("978-04", 10).empty() && mgr.recommendBooksBFS("999", 10).empty() &&
                      mgr.recommendBooksBFS("978-01", 1).size() == 1;
            addResult("IT09", "Goi y sach cung the loai", "Goi y cho 978-01 (IT), 978-04, 999", "2 sach IT khac; con lai rong", ok);
        }

        // IT10: Cac CTDL dong bo sau khi sua ten sach
        {
            resetSandboxData();
            LibraryManager mgr;
            seedLibrary(mgr);
            string err;
            Book info = *mgr.searchByISBN("978-03");
            info.title = "Thuat toan nang cao";
            bool upd = mgr.updateBook("978-03", info, err);
            size_t oldCount = 0, newCount = 0;
            mgr.searchByTitlePrefix("giai", 10, &oldCount);
            mgr.searchByTitlePrefix("thuat", 10, &newCount);
            int height = 0;
            bool balanced = false;
            mgr.checkAVLBalance(height, balanced);
            bool ok = upd && mgr.searchByISBN("978-03")->title == "Thuat toan nang cao" &&
                      mgr.searchByTitle("Giai thuat").empty() && mgr.searchByTitle("Thuat toan nang cao").size() == 1 &&
                      oldCount == 0 && newCount == 1 && balanced;
            addResult("IT10", "AVL/BST/Trie dong bo khi sua", "Doi ten 978-03", "Ca 3 cay thay ten moi, AVL can bang", ok);
        }

        leaveSandbox();
    }

    // In bang ket qua
    cout << "+--------+--------------------------------+----------------------------------------------+---------------------------------------+---------------------------------------+--------+\n";
    cout << "| Ma TC  | Noi dung kiem thu              | Du lieu dau vao                              | Ket qua mong doi                      | Ket qua thuc te                       | Status |\n";
    cout << "+--------+--------------------------------+----------------------------------------------+---------------------------------------+---------------------------------------+--------+\n";

    int passCount = 0;
    for (const auto& r : report) {
        cout << "| " << left << setw(6) << r.code
             << " | " << left << setw(30) << r.name
             << " | " << left << setw(44) << r.input
             << " | " << left << setw(37) << r.expected.substr(0, 37)
             << " | " << left << setw(37) << r.actual.substr(0, 37)
             << " | " << (r.passed ? "\033[32mPASS\033[0m  " : "\033[31mFAIL\033[0m  ")
             << " |\n";
        if (r.passed) passCount++;
    }

    cout << "+--------+--------------------------------+----------------------------------------------+---------------------------------------+---------------------------------------+--------+\n";
    cout << "\n>>> TONG KET TUAN 9: " << passCount << "/" << report.size() << " TEST CASES DAT YEU CAU (TY LE: "
         << (passCount * 100 / report.size()) << "%).\n\n";

    return (passCount == (int)report.size()) ? 0 : 1;
}
