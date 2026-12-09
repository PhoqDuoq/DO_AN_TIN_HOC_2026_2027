// Library.cpp
#include "Library.h"

#include <cstdio>
#include <cstdlib>
#include <cstring>

#include "Config.h"
#include "StringUtils.h"

namespace {

const char* const BOOK_FILE    = "books.dat";
const char* const READER_FILE  = "readers.dat";
const char* const LOAN_FILE    = "loans.dat";
const char* const HISTORY_FILE = "history.dat";

const char* const LOAN_ID_PREFIX = "PM";   // ma phieu: PM00001, PM00002, ...

// "PM00012" -> 12
int loanNumberOf(const char* loanId) {
    return std::atoi(loanId + std::strlen(LOAN_ID_PREFIX));
}

bool isFileError(FileResult r) {
    return r == FILE_BAD_FORMAT || r == FILE_READ_ERROR;
}

}  // namespace

// ======================= Ham tu do =======================

const char* cardTypeName(int cardType) {
    switch (cardType) {
        case CARD_STUDENT: return "Sinh vien";
        case CARD_VIP:     return "VIP";
        default:           return "Thuong";
    }
}

const char* loanErrorMessage(LoanError error) {
    switch (error) {
        case LoanError::None:             return "Thanh cong";
        case LoanError::ReaderNotFound:   return "Khong tim thay doc gia";
        case LoanError::BookNotFound:     return "Khong tim thay sach";
        case LoanError::OutOfStock:       return "Sach da duoc muon het";
        case LoanError::LimitReached:     return "Doc gia da muon toi da so sach cua loai the";
        case LoanError::HasOverdue:       return "Doc gia dang giu sach qua han, phai tra truoc";
        case LoanError::AlreadyBorrowing: return "Doc gia dang muon cuon sach nay roi";
        case LoanError::LoanNotFound:     return "Khong tim thay phieu muon";
        case LoanError::AlreadyReturned:  return "Phieu nay da tra sach roi";
        case LoanError::InvalidDate:      return "Ngay tra khong duoc truoc ngay muon";
    }
    return "Loi khong xac dinh";
}

long calculateFine(const Date& dueDate, const Date& returnDate) {
    long lateDays = daysBetween(dueDate, returnDate);
    if (lateDays <= 0) return 0;
    long fine = lateDays * Config::FINE_PER_DAY;
    return fine > Config::FINE_MAX ? Config::FINE_MAX : fine;
}

bool StorageReport::allOk(bool allowMissing) const {
    for (const FileReport& f : files) {
        bool ok = f.result == FILE_OK || (allowMissing && f.result == FILE_NOT_FOUND);
        if (!ok) return false;
    }
    return true;
}

// ======================= Library =======================

Library::Library(const std::string& dataDir) : dataDir_(dataDir), nextLoanNumber_(1) {}

std::string Library::pathOf(const char* fileName) const {
    return dataDir_ + "/" + fileName;
}

void Library::log(const std::string& message) {
    appendLog(pathOf(Config::LOG_FILE), message);
}

// ----- Sach -----

long Library::indexOfBook(const std::string& isbn) const {
    for (size_t i = 0; i < books_.size(); ++i)
        if (isbn == books_[i].isbn) return static_cast<long>(i);
    return -1;
}

Book* Library::findBook(const std::string& isbn) {
    long i = indexOfBook(isbn);
    return i < 0 ? nullptr : &books_[i];
}

bool Library::addBook(const Book& book) {
    if (indexOfBook(book.isbn) >= 0) return false;
    books_.pushBack(book);
    titleIndex_.insert(book.title, book.isbn);
    log(std::string("Them sach ") + book.isbn);
    return true;
}

RemoveResult Library::removeBook(const std::string& isbn) {
    long i = indexOfBook(isbn);
    if (i < 0) return RemoveResult::NotFound;
    if (books_[i].available < books_[i].quantity) return RemoveResult::InUse;

    titleIndex_.remove(books_[i].title, isbn);
    books_.removeAt(i);
    log("Xoa sach " + isbn);
    return RemoveResult::Ok;
}

bool Library::updateBook(const Book& updated) {
    long i = indexOfBook(updated.isbn);
    if (i < 0) return false;

    Book& current = books_[i];
    if (std::strcmp(current.title, updated.title) != 0) {   // doi ten -> cap nhat chi muc
        titleIndex_.remove(current.title, current.isbn);
        titleIndex_.insert(updated.title, updated.isbn);
    }
    current = updated;
    log(std::string("Sua sach ") + updated.isbn);
    return true;
}

size_t Library::searchTitlePrefix(const std::string& prefix, size_t limit,
                                  DynamicArray<std::string>& outIsbns) const {
    titleIndex_.collectByPrefix(prefix, limit, outIsbns);
    return titleIndex_.countPrefix(prefix);
}

void Library::rebuildTitleIndex() {
    titleIndex_.clear();
    for (size_t i = 0; i < books_.size(); ++i) titleIndex_.insert(books_[i].title, books_[i].isbn);
}

// ----- Doc gia -----

long Library::indexOfReader(const std::string& cmnd) const {
    for (size_t i = 0; i < readers_.size(); ++i)
        if (cmnd == readers_[i].cmnd) return static_cast<long>(i);
    return -1;
}

Reader* Library::findReader(const std::string& cmnd) {
    long i = indexOfReader(cmnd);
    return i < 0 ? nullptr : &readers_[i];
}

bool Library::addReader(const Reader& reader) {
    if (indexOfReader(reader.cmnd) >= 0) return false;
    readers_.pushBack(reader);
    log(std::string("Them doc gia ") + reader.cmnd);
    return true;
}

RemoveResult Library::removeReader(const std::string& cmnd) {
    long i = indexOfReader(cmnd);
    if (i < 0) return RemoveResult::NotFound;
    if (readers_[i].currentLoans > 0) return RemoveResult::InUse;

    readers_.removeAt(i);
    log("Xoa doc gia " + cmnd);
    return RemoveResult::Ok;
}

// ----- Muon / tra sach (DSLK don) -----

void Library::recordTransaction(const LoanSlip& slip, int type, const Date& date, long fine) {
    Transaction t = makeEmpty<Transaction>();
    std::memcpy(t.loanId, slip.loanId, LOANID_LEN);
    std::memcpy(t.cmnd, slip.cmnd, CMND_LEN);
    std::memcpy(t.isbn, slip.isbn, ISBN_LEN);
    t.date = date;
    t.type = type;
    t.fine = fine;
    history_.pushBack(t);   // mang dong: them cuoi O(1) trung binh
}

const LoanSlip* Library::findLoan(const std::string& loanId) {
    return loans_.findIf([&](const LoanSlip& s) { return loanId == s.loanId; });
}

int Library::countBorrowing(const std::string& cmnd) const {
    return static_cast<int>(loans_.countIf([&](const LoanSlip& s) {
        return s.status == LOAN_BORROWING && cmnd == s.cmnd;
    }));
}

bool Library::hasOverdue(const std::string& cmnd, const Date& today) const {
    return loans_.countIf([&](const LoanSlip& s) {
        return s.status == LOAN_BORROWING && cmnd == s.cmnd && compareDate(s.dueDate, today) < 0;
    }) > 0;
}

LoanError Library::borrowBook(const std::string& cmnd, const std::string& isbn,
                              const Date& borrowDate, std::string& outLoanId) {
    // Kiem tra rang buoc theo thu tu, dung o loi dau tien
    Reader* reader = findReader(cmnd);
    if (!reader) return LoanError::ReaderNotFound;
    Book* book = findBook(isbn);
    if (!book) return LoanError::BookNotFound;
    if (book->available <= 0) return LoanError::OutOfStock;
    if (hasOverdue(cmnd, borrowDate)) return LoanError::HasOverdue;

    CardPolicy policy = cardPolicy(reader->cardType);
    if (countBorrowing(cmnd) >= policy.maxBooks) return LoanError::LimitReached;

    bool sameBook = loans_.countIf([&](const LoanSlip& s) {
        return s.status == LOAN_BORROWING && cmnd == s.cmnd && isbn == s.isbn;
    }) > 0;
    if (sameBook) return LoanError::AlreadyBorrowing;

    char id[LOANID_LEN];
    std::snprintf(id, sizeof(id), "%s%05d", LOAN_ID_PREFIX, nextLoanNumber_++);
    outLoanId = id;

    LoanSlip slip = makeEmpty<LoanSlip>();
    copyField(slip.loanId, LOANID_LEN, outLoanId);
    copyField(slip.cmnd, CMND_LEN, cmnd);
    copyField(slip.isbn, ISBN_LEN, isbn);
    slip.borrowDate = borrowDate;
    slip.dueDate    = addDays(borrowDate, policy.loanDays);
    slip.status     = LOAN_BORROWING;
    loans_.pushBack(slip);   // DSLK: them cuoi O(1) nho con tro tail

    book->available--;
    book->borrowCount++;
    reader->currentLoans++;
    reader->totalLoans++;
    recordTransaction(slip, TRANS_BORROW, borrowDate, 0);
    log("Muon sach: phieu " + outLoanId + " CMND " + cmnd + " ISBN " + isbn);
    return LoanError::None;
}

LoanError Library::returnBook(const std::string& loanId, const Date& returnDate, long& outFine) {
    outFine = 0;
    LoanSlip* slip = loans_.findIf([&](const LoanSlip& s) { return loanId == s.loanId; });
    if (!slip) return LoanError::LoanNotFound;
    if (slip->status == LOAN_RETURNED) return LoanError::AlreadyReturned;
    if (compareDate(returnDate, slip->borrowDate) < 0) return LoanError::InvalidDate;

    outFine          = calculateFine(slip->dueDate, returnDate);
    slip->returnDate = returnDate;
    slip->status     = LOAN_RETURNED;
    slip->fine       = outFine;

    // Sach / doc gia co the da bi xoa sau khi lap phieu -> kiem tra null
    if (Book* book = findBook(slip->isbn)) book->available++;
    Reader* reader = findReader(slip->cmnd);
    if (reader && reader->currentLoans > 0) reader->currentLoans--;

    recordTransaction(*slip, TRANS_RETURN, returnDate, outFine);
    log("Tra sach: phieu " + loanId + " phat " + std::to_string(outFine));
    return LoanError::None;
}

bool Library::removeLoan(const std::string& loanId) {
    auto matches = [&](const LoanSlip& s) { return loanId == s.loanId; };

    const LoanSlip* slip = loans_.findIf(matches);
    if (!slip) return false;

    // Huy phieu dang muon -> tra lai so luong cho sach va doc gia
    if (slip->status == LOAN_BORROWING) {
        if (Book* book = findBook(slip->isbn)) book->available++;
        Reader* reader = findReader(slip->cmnd);
        if (reader && reader->currentLoans > 0) reader->currentLoans--;
    }
    loans_.removeIf(matches);
    log("Xoa phieu " + loanId);
    return true;
}

// ----- Luu tru -----

StorageReport Library::save() {
    // Node cua DSLK khong nam lien tuc trong bo nho -> chep sang mang dong roi ghi 1 lan
    DynamicArray<LoanSlip> loanBuffer;
    loanBuffer.reserve(loans_.size());
    loans_.forEach([&](const LoanSlip& s) { loanBuffer.pushBack(s); });

    StorageReport report = {{
        {BOOK_FILE,    saveBinary(pathOf(BOOK_FILE), books_),       books_.size()},
        {READER_FILE,  saveBinary(pathOf(READER_FILE), readers_),   readers_.size()},
        {LOAN_FILE,    saveBinary(pathOf(LOAN_FILE), loanBuffer),   loanBuffer.size()},
        {HISTORY_FILE, saveBinary(pathOf(HISTORY_FILE), history_),  history_.size()},
    }};
    log(report.allOk(false) ? "Luu du lieu thanh cong" : "Luu du lieu THAT BAI");
    return report;
}

StorageReport Library::load() {
    clear();
    DynamicArray<LoanSlip> loanBuffer;
    FileResult bookResult    = loadBinary(pathOf(BOOK_FILE), books_);
    FileResult readerResult  = loadBinary(pathOf(READER_FILE), readers_);
    FileResult loanResult    = loadBinary(pathOf(LOAN_FILE), loanBuffer);
    FileResult historyResult = loadBinary(pathOf(HISTORY_FILE), history_);

    rebuildTitleIndex();   // chi muc khong luu ra file, dung lai tu danh sach sach

    for (size_t i = 0; i < loanBuffer.size(); ++i) {
        loans_.pushBack(loanBuffer[i]);
        updateNextLoanNumber(loanBuffer[i].loanId);
    }
    // Phieu da xoa van con trong lich su -> quet them de khong cap lai ma cu
    for (size_t i = 0; i < history_.size(); ++i)
        updateNextLoanNumber(history_[i].loanId);

    StorageReport report = {{
        {BOOK_FILE,    bookResult,    books_.size()},
        {READER_FILE,  readerResult,  readers_.size()},
        {LOAN_FILE,    loanResult,    loanBuffer.size()},
        {HISTORY_FILE, historyResult, history_.size()},
    }};
    quarantineBadFiles(report);
    log(report.allOk(true) ? "Doc du lieu thanh cong" : "Doc du lieu co LOI");
    return report;
}

void Library::updateNextLoanNumber(const char* loanId) {
    int number = loanNumberOf(loanId);
    if (number >= nextLoanNumber_) nextLoanNumber_ = number + 1;
}

// File hong -> doi ten thanh .bad: khong bi ghi de khi thoat, van giu lai de kiem tra.
void Library::quarantineBadFiles(const StorageReport& report) {
    for (const FileReport& f : report.files) {
        if (!isFileError(f.result)) continue;
        std::string path = pathOf(f.fileName);
        std::string badPath = path + ".bad";
        std::remove(badPath.c_str());
        std::rename(path.c_str(), badPath.c_str());
    }
}

bool Library::backup() {
    const std::string backupDir = pathOf(Config::BACKUP_DIR);
    const char* const files[] = {BOOK_FILE, READER_FILE, LOAN_FILE, HISTORY_FILE};

    bool ok = true;
    for (const char* f : files) ok = backupFile(pathOf(f), backupDir) && ok;
    log(ok ? "Sao luu thanh cong" : "Sao luu THAT BAI");
    return ok;
}

void Library::clear() {
    books_.clear();
    readers_.clear();
    loans_.clear();
    history_.clear();
    titleIndex_.clear();
    nextLoanNumber_ = 1;
}
