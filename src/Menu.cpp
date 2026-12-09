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

void printLoanTable(const LinkedList<LoanSlip>& loans) {
    std::cout << std::left << std::setw(10) << "Ma phieu" << std::setw(14) << "CMND"
              << std::setw(16) << "ISBN" << std::setw(12) << "Ngay muon" << std::setw(12)
              << "Hen tra" << "Trang thai\n";
    printRule(76);
    loans.forEach([](const LoanSlip& s) {
        std::cout << std::left << std::setw(10) << s.loanId << std::setw(14) << s.cmnd
                  << std::setw(16) << s.isbn << std::setw(12) << dateToString(s.borrowDate)
                  << std::setw(12) << dateToString(s.dueDate)
                  << (s.status == LOAN_BORROWING ? "Dang muon" : "Da tra") << "\n";
    });
    std::cout << "Tong: " << loans.size() << " phieu (luu trong danh sach lien ket don)\n";
}

void printHistoryTable(const DynamicArray<Transaction>& history) {
    std::cout << std::left << std::setw(6) << "STT" << std::setw(12) << "Ngay" << std::setw(8)
              << "Loai" << std::setw(10) << "Ma phieu" << std::setw(14) << "CMND" << "ISBN\n";
    printRule(66);
    for (size_t i = 0; i < history.size(); ++i) {   // truy cap theo chi so O(1)
        const Transaction& t = history[i];
        std::cout << std::left << std::setw(6) << i << std::setw(12) << dateToString(t.date)
                  << std::setw(8) << (t.type == TRANS_BORROW ? "Muon" : "Tra") << std::setw(10)
                  << t.loanId << std::setw(14) << t.cmnd << t.isbn << "\n";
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
    Book* b = lib.findBook(readNonEmpty("ISBN can sua: ", ISBN_LEN));
    if (!b) { std::cout << "  -> Khong tim thay.\n"; return; }

    printBookDetail(*b);
    inputBookInfo(*b);
    // So luong moi khong duoc nho hon so cuon dang cho muon
    int borrowed = b->quantity - b->available;
    b->quantity  = readInt("So luong moi: ", borrowed > 0 ? borrowed : 1, 10000);
    b->available = b->quantity - borrowed;
    lib.log(std::string("Sua sach ") + b->isbn);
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

void addLoanAction(Library& lib) {
    std::string cmnd = readNonEmpty("CMND doc gia: ", CMND_LEN);
    std::string isbn = readNonEmpty("ISBN sach: ", ISBN_LEN);
    Date borrowDate  = readDate("Ngay muon");

    std::string loanId;
    LoanError error = lib.addLoan(cmnd, isbn, borrowDate, Config::DEFAULT_LOAN_DAYS, loanId);
    if (error == LoanError::None)
        std::cout << "  -> Da lap phieu " << loanId << " (han tra " << Config::DEFAULT_LOAN_DAYS
                  << " ngay).\n";
    else
        std::cout << "  -> That bai: " << loanErrorMessage(error) << "\n";
}

void removeLoanAction(Library& lib) {
    std::string loanId = readNonEmpty("Ma phieu: ", LOANID_LEN);
    std::cout << (lib.removeLoan(loanId) ? "  -> Da xoa phieu.\n" : "  -> Khong tim thay phieu.\n");
}

void listLoansAction(Library& lib) { printLoanTable(lib.loans()); }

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
//  Cac menu
// =====================================================================

void bookMenu(Library& lib) {
    static const MenuItem items[] = {
        {"Them sach", addBookAction},          {"Tim sach theo ISBN", findBookAction},
        {"Sua sach", editBookAction},          {"Xoa sach", removeBookAction},
        {"Xem tat ca", listBooksAction},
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
        {"Lap phieu muon (them vao cuoi DSLK)", addLoanAction},
        {"Xoa phieu (xoa node)", removeLoanAction},
        {"Xem tat ca phieu (duyet DSLK)", listLoansAction},
    };
    runMenu("PHIEU MUON - Danh sach lien ket don", items, lib);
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
        {"Phieu muon        (Danh sach lien ket don)", loanMenu},
        {"Lich su giao dich (Mang dong)", showHistoryAction},
        {"Du lieu & file    (File nhi phan)", fileMenu},
    };
    runMenu("QUAN LY THU VIEN - DEMO TUAN 5", items, lib, printSummary);
}

void printStorageReport(const char* title, const StorageReport& report) {
    std::cout << title << ":\n";
    for (const FileReport& f : report.files) {
        std::cout << "  " << std::left << std::setw(14) << f.fileName << ": ";
        if (f.result == FILE_OK) std::cout << f.records << " ban ghi\n";
        else std::cout << fileResultToString(f.result) << "\n";
    }
}
