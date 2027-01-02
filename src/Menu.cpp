// Menu.cpp - Tang giao dien: hien thi bang + xu ly lua chon menu.
// Moi chuc nang la 1 ham nho; menu chi la bang anh xa "so -> ham".
#include "Menu.h"

#include <chrono>
#include <iomanip>
#include <iostream>

#include "Config.h"
#include "InputUtils.h"
#include "SampleData.h"
#include "StringUtils.h"
#include "Trie.h"
#include "TrieBenchmark.h"

namespace {

// =====================================================================
//  Khung menu dung chung
// =====================================================================

typedef void (*MenuAction)(Library&);

struct MenuItem {
    const char* label;
    MenuAction  action;
};

// Hien menu, goi ham tuong ung voi lua chon; chon 0 de thoat.
template <size_t N>
void runMenu(const char* title, const MenuItem (&items)[N], Library& lib,
             void (*printHeader)(const Library&) = nullptr) {
    while (std::cin) {
        std::cout << "\n" << std::string(52, '=') << "\n  " << title << "\n";
        if (printHeader) printHeader(lib);
        std::cout << std::string(52, '=') << "\n";
        for (size_t i = 0; i < N; ++i) std::cout << i + 1 << ". " << items[i].label << "\n";
        std::cout << "0. Quay lai / Thoat\n";

        int choice = readInt("Chon: ", 0, static_cast<int>(N));
        if (choice == 0) return;
        items[choice - 1].action(lib);
    }
}

// Do thoi gian chay 1 thao tac (ms) - dung cho doc/ghi file.
template <typename Func>
double measureMs(Func work) {
    auto start = std::chrono::steady_clock::now();
    work();
    return std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - start).count();
}

void printRule(int width) { std::cout << std::string(width, '-') << "\n"; }

// =====================================================================
//  Hien thi
// =====================================================================

void printBookTable(const DynamicArray<Book>& books) {
    std::cout << std::left << std::setw(16) << "ISBN" << std::setw(32) << "Ten sach"
              << std::setw(22) << "Tac gia" << std::setw(14) << "The loai" << std::right
              << std::setw(6) << "Nam" << std::setw(6) << "SL" << std::setw(6) << "Con" << "\n";
    printRule(102);
    for (size_t i = 0; i < books.size(); ++i) {
        const Book& b = books[i];
        std::cout << std::left << std::setw(16) << b.isbn << std::setw(32) << fitWidth(b.title, 30)
                  << std::setw(22) << fitWidth(b.author, 20) << std::setw(14) << fitWidth(b.category, 12)
                  << std::right << std::setw(6) << b.publishYear << std::setw(6) << b.quantity
                  << std::setw(6) << b.available << "\n";
    }
    std::cout << "Tong: " << books.size() << " dau sach\n";
}

void printBookDetail(const Book& b) {
    std::cout << "  ISBN     : " << b.isbn << "\n  Ten sach : " << b.title
              << "\n  Tac gia  : " << b.author << "\n  The loai : " << b.category
              << "\n  Nam XB   : " << b.publishYear << "\n  So luong : " << b.quantity
              << " (con " << b.available << ")\n";
}

void printReaderTable(const DynamicArray<Reader>& readers) {
    std::cout << std::left << std::setw(14) << "CMND" << std::setw(26) << "Ho ten"
              << std::setw(26) << "Email" << std::setw(13) << "SDT" << std::setw(11) << "Loai the"
              << std::right << std::setw(9) << "Dang muon" << "\n";
    printRule(99);
    for (size_t i = 0; i < readers.size(); ++i) {
        const Reader& r = readers[i];
        std::cout << std::left << std::setw(14) << r.cmnd << std::setw(26) << fitWidth(r.fullName, 24)
                  << std::setw(26) << fitWidth(r.email, 24) << std::setw(13) << r.phone
                  << std::setw(11) << cardTypeName(r.cardType) << std::right << std::setw(9)
                  << r.currentLoans << "\n";
    }
    std::cout << "Tong: " << readers.size() << " doc gia\n";
}

void printReaderDetail(const Reader& r) {
    std::cout << "  CMND     : " << r.cmnd << "\n  Ho ten   : " << r.fullName
              << "\n  Email    : " << r.email << "\n  SDT      : " << r.phone
              << "\n  Loai the : " << cardTypeName(r.cardType) << "\n  Dang muon: " << r.currentLoans
              << " | Tong luot muon: " << r.totalLoans << "\n";
}

void printLoanRow(const LoanSlip& s, const Date& today) {
    bool overdue = s.status == LOAN_BORROWING && compareDate(s.dueDate, today) < 0;
    const char* status = s.status == LOAN_RETURNED ? "Da tra" : (overdue ? "QUA HAN" : "Dang muon");
    std::cout << std::left << std::setw(10) << s.loanId << std::setw(14) << s.cmnd << std::setw(16)
              << s.isbn << std::setw(12) << dateToString(s.borrowDate) << std::setw(12)
              << dateToString(s.dueDate) << std::setw(12)
              << (s.status == LOAN_RETURNED ? dateToString(s.returnDate) : "-") << std::setw(11) << status
              << std::right << std::setw(9) << s.fine << "\n";
}

// Duyet DSLK, in cac phieu thoa dieu kien `keep`
template <typename Keep>
void printLoanTable(const LinkedList<LoanSlip>& loans, Keep keep, const char* note) {
    const Date now = today();
    std::cout << std::left << std::setw(10) << "Ma phieu" << std::setw(14) << "CMND" << std::setw(16)
              << "ISBN" << std::setw(12) << "Ngay muon" << std::setw(12) << "Hen tra" << std::setw(12)
              << "Ngay tra" << std::setw(11) << "Trang thai" << std::right << std::setw(9) << "Phat"
              << "\n";
    printRule(96);
    size_t shown = 0;
    loans.forEach([&](const LoanSlip& s) {
        if (!keep(s)) return;
        printLoanRow(s, now);
        ++shown;
    });
    std::cout << "Co " << shown << " phieu" << note << "\n";
}

void printHistoryTable(const DynamicArray<Transaction>& history) {
    std::cout << std::left << std::setw(6) << "STT" << std::setw(12) << "Ngay" << std::setw(8)
              << "Loai" << std::setw(10) << "Ma phieu" << std::setw(14) << "CMND" << std::setw(16)
              << "ISBN" << std::right << std::setw(9) << "Phat" << "\n";
    printRule(75);
    for (size_t i = 0; i < history.size(); ++i) {   // truy cap theo chi so O(1)
        const Transaction& t = history[i];
        std::cout << std::left << std::setw(6) << i << std::setw(12) << dateToString(t.date)
                  << std::setw(8) << (t.type == TRANS_BORROW ? "Muon" : "Tra") << std::setw(10)
                  << t.loanId << std::setw(14) << t.cmnd << std::setw(16) << t.isbn << std::right
                  << std::setw(9) << t.fine << "\n";
    }
    std::cout << "So phan tu: " << history.size() << " | Dung luong mang: " << history.getCapacity()
              << "\n";
}

void printRemoveResult(RemoveResult result, const char* inUseReason) {
    switch (result) {
        case RemoveResult::Ok:       std::cout << "  -> Da xoa.\n"; break;
        case RemoveResult::NotFound: std::cout << "  -> Khong tim thay.\n"; break;
        case RemoveResult::InUse:    std::cout << "  -> Khong xoa duoc: " << inUseReason << ".\n"; break;
    }
}

// =====================================================================
//  Sach
// =====================================================================

void inputBookInfo(Book& b) {
    copyField(b.title, TEXT_LEN, readNonEmpty("Ten sach: ", TEXT_LEN));
    copyField(b.author, TEXT_LEN, readNonEmpty("Tac gia: ", TEXT_LEN));
    copyField(b.category, TEXT_LEN, readNonEmpty("The loai: ", TEXT_LEN));
    b.publishYear = readInt("Nam xuat ban: ", 1900, 2100);
}

void addBookAction(Library& lib) {
    std::string isbn = readNonEmpty("ISBN: ", ISBN_LEN);
    if (lib.findBook(isbn)) { std::cout << "  -> ISBN da ton tai.\n"; return; }

    Book b = makeEmpty<Book>();
    copyField(b.isbn, ISBN_LEN, isbn);
    inputBookInfo(b);
    b.quantity  = readInt("So luong: ", 1, 10000);
    b.available = b.quantity;
    lib.addBook(b);
    std::cout << "  -> Da them sach.\n";
}

void findBookAction(Library& lib) {
    const Book* b = lib.findBook(readNonEmpty("ISBN can tim: ", ISBN_LEN));
    if (b) printBookDetail(*b);
    else std::cout << "  -> Khong tim thay.\n";
}

void editBookAction(Library& lib) {
    const Book* current = lib.findBook(readNonEmpty("ISBN can sua: ", ISBN_LEN));
    if (!current) { std::cout << "  -> Khong tim thay.\n"; return; }

    printBookDetail(*current);
    Book edited = *current;   // sua tren ban sao, Library cap nhat ca chi muc Trie
    inputBookInfo(edited);
    // So luong moi khong duoc nho hon so cuon dang cho muon
    int borrowed     = edited.quantity - edited.available;
    edited.quantity  = readInt("So luong moi: ", borrowed > 0 ? borrowed : 1, 10000);
    edited.available = edited.quantity - borrowed;
    lib.updateBook(edited);
    std::cout << "  -> Da cap nhat.\n";
}

void removeBookAction(Library& lib) {
    std::string isbn = readNonEmpty("ISBN can xoa: ", ISBN_LEN);
    if (!lib.findBook(isbn)) { std::cout << "  -> Khong tim thay.\n"; return; }
    if (!confirm("Chac chan xoa?")) return;
    printRemoveResult(lib.removeBook(isbn), "sach dang co nguoi muon");
}

void listBooksAction(Library& lib) { printBookTable(lib.books()); }

// =====================================================================
//  Doc gia
// =====================================================================

void inputReaderInfo(Reader& r) {
    copyField(r.fullName, TEXT_LEN, readNonEmpty("Ho ten: ", TEXT_LEN));
    copyField(r.email, TEXT_LEN, readEmail("Email: ", TEXT_LEN));
    copyField(r.phone, PHONE_LEN, readPhone("SDT: ", PHONE_LEN));
    r.cardType = readInt("Loai the (0=Thuong, 1=Sinh vien, 2=VIP): ", CARD_NORMAL, CARD_VIP);
}

void addReaderAction(Library& lib) {
    std::string cmnd = readNonEmpty("CMND: ", CMND_LEN);
    if (lib.findReader(cmnd)) { std::cout << "  -> CMND da ton tai.\n"; return; }

    Reader r = makeEmpty<Reader>();
    copyField(r.cmnd, CMND_LEN, cmnd);
    inputReaderInfo(r);
    lib.addReader(r);
    std::cout << "  -> Da them doc gia.\n";
}

void findReaderAction(Library& lib) {
    const Reader* r = lib.findReader(readNonEmpty("CMND can tim: ", CMND_LEN));
    if (r) printReaderDetail(*r);
    else std::cout << "  -> Khong tim thay.\n";
}

void editReaderAction(Library& lib) {
    Reader* r = lib.findReader(readNonEmpty("CMND can sua: ", CMND_LEN));
    if (!r) { std::cout << "  -> Khong tim thay.\n"; return; }

    printReaderDetail(*r);
    inputReaderInfo(*r);
    lib.log(std::string("Sua doc gia ") + r->cmnd);
    std::cout << "  -> Da cap nhat.\n";
}

void removeReaderAction(Library& lib) {
    std::string cmnd = readNonEmpty("CMND can xoa: ", CMND_LEN);
    if (!lib.findReader(cmnd)) { std::cout << "  -> Khong tim thay.\n"; return; }
    if (!confirm("Chac chan xoa?")) return;
    printRemoveResult(lib.removeReader(cmnd), "doc gia dang muon sach");
}

void listReadersAction(Library& lib) { printReaderTable(lib.readers()); }

// =====================================================================
//  Phieu muon & lich su
// =====================================================================

void borrowAction(Library& lib) {
    std::string cmnd = readNonEmpty("CMND doc gia: ", CMND_LEN);
    const Reader* reader = lib.findReader(cmnd);
    if (reader) {
        CardPolicy policy = cardPolicy(reader->cardType);
        std::cout << "  " << reader->fullName << " - the " << cardTypeName(reader->cardType) << ": dang muon "
                  << lib.countBorrowing(cmnd) << "/" << policy.maxBooks << " cuon, han " << policy.loanDays
                  << " ngay\n";
    }
    std::string isbn = readNonEmpty("ISBN sach: ", ISBN_LEN);
    Date borrowDate  = readDate("Ngay muon");

    std::string loanId;
    LoanError error = lib.borrowBook(cmnd, isbn, borrowDate, loanId);
    if (error != LoanError::None) {
        std::cout << "  -> Khong muon duoc: " << loanErrorMessage(error) << "\n";
        return;
    }
    std::cout << "  -> Da lap phieu " << loanId << ". Han tra: " << dateToString(lib.findLoan(loanId)->dueDate)
              << "\n";
}

void returnAction(Library& lib) {
    std::string loanId = readNonEmpty("Ma phieu: ", LOANID_LEN);
    const LoanSlip* slip = lib.findLoan(loanId);
    if (slip)
        std::cout << "  Phieu " << slip->loanId << ": CMND " << slip->cmnd << ", ISBN " << slip->isbn
                  << ", han tra " << dateToString(slip->dueDate) << "\n";
    Date returnDate = readDate("Ngay tra");

    long fine = 0;
    LoanError error = lib.returnBook(loanId, returnDate, fine);
    if (error != LoanError::None) {
        std::cout << "  -> Khong tra duoc: " << loanErrorMessage(error) << "\n";
        return;
    }
    if (fine > 0)
        std::cout << "  -> Da tra sach. Tre " << fine / Config::FINE_PER_DAY << " ngay, tien phat: " << fine
                  << " VND" << (fine == Config::FINE_MAX ? " (da cham tran)" : "") << "\n";
    else
        std::cout << "  -> Da tra sach dung han, khong bi phat.\n";
}

void listLoansAction(Library& lib) {
    printLoanTable(lib.loans(), [](const LoanSlip&) { return true; }, " (luu trong danh sach lien ket don)");
}

void listOverdueAction(Library& lib) {
    const Date now = today();
    std::cout << "Tinh den hom nay " << dateToString(now) << ":\n";
    printLoanTable(lib.loans(), [&](const LoanSlip& s) {
        return s.status == LOAN_BORROWING && compareDate(s.dueDate, now) < 0;
    }, " qua han");
}

void listReaderLoansAction(Library& lib) {
    std::string cmnd = readNonEmpty("CMND: ", CMND_LEN);
    printLoanTable(lib.loans(), [&](const LoanSlip& s) { return cmnd == s.cmnd; }, " cua doc gia nay");
}

void cancelLoanAction(Library& lib) {
    std::string loanId = readNonEmpty("Ma phieu can huy: ", LOANID_LEN);
    if (!confirm("Huy phieu (xoa node khoi DSLK)?")) return;
    std::cout << (lib.removeLoan(loanId) ? "  -> Da huy phieu.\n" : "  -> Khong tim thay phieu.\n");
}

void showHistoryAction(Library& lib) {
    printHistoryTable(lib.history());
    waitForEnter();
}

// =====================================================================
//  Du lieu & file
// =====================================================================

void saveAction(Library& lib) {
    StorageReport report;
    double ms = measureMs([&] { report = lib.save(); });
    printStorageReport("Ghi file", report);
    std::cout << (report.allOk(false) ? "  -> Luu thanh cong" : "  -> Luu THAT BAI") << " (" << ms
              << " ms)\n";
}

void loadAction(Library& lib) {
    if (!confirm("Moi thay doi chua luu se mat. Tiep tuc?")) return;
    StorageReport report;
    double ms = measureMs([&] { report = lib.load(); });
    printStorageReport("Doc file", report);
    std::cout << (report.allOk(true) ? "  -> Doc thanh cong" : "  -> Doc co loi") << " (" << ms
              << " ms)\n";
}

void backupAction(Library& lib) {
    std::cout << (lib.backup() ? "  -> Sao luu xong.\n" : "  -> Sao luu loi: hay Luu truoc.\n");
}

void sampleDataAction(Library& lib) {
    if (!confirm("Du lieu hien tai se bi thay bang du lieu mau. Tiep tuc?")) return;
    generateSampleData(lib);
    std::cout << "  -> Da nap " << lib.books().size() << " sach, " << lib.readers().size()
              << " doc gia, " << lib.loans().size() << " phieu muon.\n";
}

// =====================================================================
//  CTDL tu tim hieu: Cay Trie
// =====================================================================

const size_t SUGGESTION_LIMIT = 10;

void printTrieTree(const Trie& trie, const std::string& prefix, size_t maxNodes) {
    std::cout << "(goc" << (prefix.empty() ? "" : ": \"" + prefix + "\"") << ")\n";
    size_t printed = 0;
    trie.traverse(prefix, maxNodes, [&](int depth, char c, int words, bool isEnd) {
        std::cout << std::string(2 * depth, ' ') << "+-" << (c == ' ' ? '_' : c) << " (" << words
                  << ")" << (isEnd ? "  * het ten sach" : "") << "\n";
        ++printed;
    });
    if (printed == maxNodes) std::cout << "... (chi in " << maxNodes << " nut dau)\n";
    std::cout << "Ghi chu: (n) = so ten sach di qua nut, '_' = dau cach\n";
}

void prefixSearchAction(Library& lib) {
    std::string prefix = readLine("Nhap tien to ten sach (vd: lap, kinh te): ");
    if (Trie::normalize(prefix).empty()) { std::cout << "  -> Tien to rong.\n"; return; }

    DynamicArray<std::string> isbns;
    auto start = std::chrono::steady_clock::now();
    size_t total = lib.searchTitlePrefix(prefix, SUGGESTION_LIMIT, isbns);
    double us = std::chrono::duration<double, std::micro>(std::chrono::steady_clock::now() - start).count();

    std::cout << "Co " << total << " sach bat dau bang \"" << prefix << "\" (" << us << " us)";
    if (total > isbns.size()) std::cout << ", hien " << isbns.size() << " goi y dau";
    std::cout << ":\n";
    for (size_t i = 0; i < isbns.size(); ++i) {
        const Book* b = lib.findBook(isbns[i]);
        if (b) std::cout << "  " << i + 1 << ". " << b->title << "  [" << b->isbn << ", " << b->author << "]\n";
    }
}

void showTrieTreeAction(Library& lib) {
    std::string prefix = readLine("In cay con cua tien to (Enter = tu goc): ");
    printTrieTree(lib.titleIndex(), prefix, 60);
}

void trieStatsAction(Library& lib) {
    const Trie& t = lib.titleIndex();
    size_t chars = 0;
    for (size_t i = 0; i < lib.books().size(); ++i) chars += Trie::normalize(lib.books()[i].title).size();
    std::cout << "  So ten sach trong Trie : " << t.wordCount() << "\n"
              << "  So nut                 : " << t.nodeCount() << "\n"
              << "  Tong so ky tu cac ten  : " << chars << "\n"
              << "  Bo nho cac nut (uoc)   : " << t.memoryBytes() / 1024 << " KB ("
              << sizeof(void*) * Trie::ALPHABET << " byte con tro / nut)\n";
    if (chars) std::cout << "  -> Tien to chung giup tiet kiem " << (chars + 1 - t.nodeCount()) * 100 / chars
                         << "% so nut so voi luu tung ky tu rieng\n";
}

// Demo rieng: tu dung 1 Trie nho, chen tung ten va in cay sau moi buoc
void standaloneDemoAction(Library&) {
    const char* const words[] = {"Lap trinh C++", "Lap trinh Python", "Lao Hac", "Toan roi rac", "Toan cao cap"};
    Trie demo;
    for (const char* w : words) {
        demo.insert(w, w);
        std::cout << "\n>>> Them \"" << w << "\"  (so nut: " << demo.nodeCount() << ")\n";
        printTrieTree(demo, "", 200);
        waitForEnter();
    }
    DynamicArray<std::string> found;
    demo.collectByPrefix("la", 0, found);
    std::cout << "Tim tien to \"la\": " << demo.countPrefix("la") << " ket qua\n";
    for (size_t i = 0; i < found.size(); ++i) std::cout << "  - " << found[i] << "\n";

    demo.remove("Lap trinh Python", "Lap trinh Python");
    std::cout << "\n>>> Xoa \"Lap trinh Python\" -> cac nut chi thuoc ten nay bi cat (so nut: "
              << demo.nodeCount() << ")\n";
    printTrieTree(demo, "", 200);
}

void benchmarkAction(Library&) {
    const size_t sizes[] = {1000, 10000, 100000};
    const size_t QUERIES = 1000;
    std::cout << "Dang do (" << QUERIES << " tien to dai 2-6 ky tu cho moi co du lieu)...\n\n"
              << std::right << std::setw(8) << "So sach" << std::setw(10) << "KQ TB" << " |"
              << std::setw(11) << "Trie" << std::setw(11) << "Tuan tu" << std::setw(8) << "x" << " |"
              << std::setw(11) << "Trie" << std::setw(11) << "Tuan tu" << std::setw(8) << "x" << " |"
              << std::setw(10) << "Dung Trie" << std::setw(10) << "Bo nho" << "\n"
              << std::setw(18) << "" << " |   Autocomplete (dem + 10 goi y)  |"
              << "     Lay het ket qua khop       |\n";
    printRule(118);
    std::cout << std::fixed;
    for (size_t n : sizes) {
        BenchmarkResult r = runTrieBenchmark(n, QUERIES);
        std::cout << std::setprecision(1) << std::setw(8) << r.titleCount << std::setw(10) << r.avgMatches
                  << " |" << std::setw(8) << r.trieSuggestUs << " us" << std::setw(8) << r.scanSuggestUs
                  << " us" << std::setw(7) << r.scanSuggestUs / r.trieSuggestUs << "x |" << std::setw(8)
                  << r.trieAllUs << " us" << std::setw(8) << r.scanAllUs << " us" << std::setw(7)
                  << r.scanAllUs / r.trieAllUs << "x |" << std::setw(7) << r.buildMs << " ms" << std::setw(7)
                  << r.memoryKB / 1024 << " MB" << (r.sameResults ? "" : "  (KHAC KET QUA!)") << "\n";
    }
    std::cout.unsetf(std::ios::fixed);
    std::cout << std::setprecision(6)
              << "\nThoi gian = trung binh 1 lan tim. x = Trie nhanh hon bao nhieu lan (< 1 = cham hon).\n"
              << "KQ TB = so sach khop trung binh moi lan tim.\n";
    waitForEnter();
}

// =====================================================================
//  Cac menu
// =====================================================================

void bookMenu(Library& lib) {
    static const MenuItem items[] = {
        {"Them sach", addBookAction},          {"Tim sach theo ISBN", findBookAction},
        {"Sua sach", editBookAction},          {"Xoa sach", removeBookAction},
        {"Xem tat ca", listBooksAction},       {"Tim theo tien to ten (Trie)", prefixSearchAction},
    };
    runMenu("QUAN LY SACH", items, lib);
}

void readerMenu(Library& lib) {
    static const MenuItem items[] = {
        {"Them doc gia", addReaderAction},     {"Tim theo CMND", findReaderAction},
        {"Sua doc gia", editReaderAction},     {"Xoa doc gia", removeReaderAction},
        {"Xem tat ca", listReadersAction},
    };
    runMenu("QUAN LY DOC GIA", items, lib);
}

void loanMenu(Library& lib) {
    static const MenuItem items[] = {
        {"Lap phieu muon", borrowAction},
        {"Tra sach (tinh tien phat)", returnAction},
        {"Xem tat ca phieu (duyet DSLK)", listLoansAction},
        {"Xem phieu qua han", listOverdueAction},
        {"Xem phieu cua 1 doc gia", listReaderLoansAction},
        {"Huy phieu lap nham (xoa node)", cancelLoanAction},
    };
    runMenu("MUON - TRA SACH (Danh sach lien ket don)", items, lib);
}

void fileMenu(Library& lib) {
    static const MenuItem items[] = {
        {"Luu tat ca ra file nhi phan (.dat)", saveAction},
        {"Doc lai tu file (bo thay doi chua luu)", loadAction},
        {"Sao luu theo ngay (data/backup)", backupAction},
        {"Nap du lieu mau (50 sach, 20 doc gia, 30 phieu)", sampleDataAction},
    };
    runMenu("DU LIEU & FILE", items, lib);
}

void trieMenu(Library& lib) {
    static const MenuItem items[] = {
        {"Tim sach theo tien to ten (autocomplete)", prefixSearchAction},
        {"In cau truc cay Trie", showTrieTreeAction},
        {"Thong ke Trie (so nut, bo nho)", trieStatsAction},
        {"Demo rieng: chen / tim / xoa tung buoc", standaloneDemoAction},
        {"Do hieu nang: Trie vs tim tuan tu", benchmarkAction},
    };
    runMenu("CTDL TU TIM HIEU - CAY TRIE", items, lib);
}

void printSummary(const Library& lib) {
    std::cout << "  Sach: " << lib.books().size() << " | Doc gia: " << lib.readers().size()
              << " | Phieu: " << lib.loans().size() << " | Giao dich: " << lib.history().size()
              << "\n";
}

}  // namespace

void runMainMenu(Library& lib) {
    static const MenuItem items[] = {
        {"Quan ly sach", bookMenu},
        {"Quan ly doc gia", readerMenu},
        {"Muon - tra sach   (Danh sach lien ket don)", loanMenu},
        {"Lich su giao dich (Mang dong)", showHistoryAction},
        {"Du lieu & file    (File nhi phan)", fileMenu},
        {"Cay Trie          (CTDL tu tim hieu)", trieMenu},
    };
    runMenu("QUAN LY THU VIEN", items, lib, printSummary);
}

void printStorageReport(const char* title, const StorageReport& report) {
    std::cout << title << ":\n";
    for (const FileReport& f : report.files) {
        std::cout << "  " << std::left << std::setw(14) << f.fileName << ": ";
        if (f.result == FILE_OK) std::cout << f.records << " ban ghi\n";
        else std::cout << fileResultToString(f.result) << "\n";
    }
}
