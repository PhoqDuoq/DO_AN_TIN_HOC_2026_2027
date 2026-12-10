// Library.h - Tang du lieu cua chuong trinh (khong in ra man hinh).
//
// CTDL dung trong tuan 5:
//   - LinkedList<LoanSlip>      : danh sach phieu muon  (CTDL #4 - DSLK don) - muon/tra o tuan 6
//   - DynamicArray<Transaction> : lich su giao dich     (CTDL #5 - mang dong)
//   - File nhi phan .dat        : luu toan bo du lieu   (CTDL #8)
//   - Trie (cay tien to)        : chi muc ten sach -> ISBN, tim theo tien to (CTDL tu tim hieu)
//
// Sach va doc gia tam luu bang DynamicArray + tim tuan tu de demo chay doc lap.
// Khi ghep tuan 3-4: doi `books_` thanh cay AVL, `readers_` thanh HashTable;
// chi phai sua phan cai dat cac ham findBook/addBook/removeBook/findReader/...
#ifndef LIBRARY_H
#define LIBRARY_H

#include <string>

#include "DynamicArray.h"
#include "FileIO.h"
#include "LinkedList.h"
#include "Models.h"
#include "Trie.h"

const char* cardTypeName(int cardType);

// Ket qua xoa sach / doc gia
enum class RemoveResult { Ok, NotFound, InUse };

// Ket qua muon / tra sach
enum class LoanError {
    None,
    ReaderNotFound,
    BookNotFound,
    OutOfStock,         // sach da muon het
    LimitReached,       // vuot so sach toi da cua loai the
    HasOverdue,         // doc gia dang giu sach qua han
    AlreadyBorrowing,   // dang muon cuon cung ISBN
    LoanNotFound,
    AlreadyReturned,
    InvalidDate         // ngay tra truoc ngay muon
};
const char* loanErrorMessage(LoanError error);

// Tien phat: so ngay tre * FINE_PER_DAY, toi da FINE_MAX; tra dung/som han = 0
long calculateFine(const Date& dueDate, const Date& returnDate);

// Ket qua doc/ghi 1 file du lieu
struct FileReport {
    const char* fileName;
    FileResult  result;
    size_t      records;
};

// Ket qua doc/ghi ca 4 file du lieu
struct StorageReport {
    static const int FILE_COUNT = 4;
    FileReport files[FILE_COUNT];

    bool allOk(bool allowMissing) const;
};

class Library {
public:
    explicit Library(const std::string& dataDir);

    // ----- Sach -----
    bool         addBook(const Book& book);            // false neu trung ISBN
    Book*        findBook(const std::string& isbn);
    RemoveResult removeBook(const std::string& isbn);  // InUse neu con sach dang cho muon
    bool         updateBook(const Book& updated);      // tim theo ISBN, cap nhat ca chi muc Trie

    // Tim sach theo tien to ten bang Trie (autocomplete). limit = 0 -> lay het.
    // Tra ve tong so sach khop; outIsbns giu toi da `limit` ISBN theo thu tu ten.
    size_t searchTitlePrefix(const std::string& prefix, size_t limit,
                             DynamicArray<std::string>& outIsbns) const;
    const Trie& titleIndex() const { return titleIndex_; }
    const DynamicArray<Book>& books() const { return books_; }

    // ----- Doc gia -----
    bool         addReader(const Reader& reader);      // false neu trung CMND
    Reader*      findReader(const std::string& cmnd);
    RemoveResult removeReader(const std::string& cmnd);  // InUse neu dang muon sach
    const DynamicArray<Reader>& readers() const { return readers_; }

    // ----- Muon / tra sach (phieu muon luu trong DSLK don) -----
    // Kiem tra: doc gia + sach ton tai, con sach, chua qua han, chua vuot gioi han the,
    // chua muon cung ISBN. Han tra tinh theo loai the (Config.h).
    LoanError borrowBook(const std::string& cmnd, const std::string& isbn, const Date& borrowDate,
                         std::string& outLoanId);
    LoanError returnBook(const std::string& loanId, const Date& returnDate, long& outFine);
    bool      removeLoan(const std::string& loanId);   // huy phieu lap nham
    const LoanSlip* findLoan(const std::string& loanId);
    int       countBorrowing(const std::string& cmnd) const;
    bool      hasOverdue(const std::string& cmnd, const Date& today) const;
    const LinkedList<LoanSlip>& loans() const { return loans_; }

    // ----- Lich su giao dich (mang dong) -----
    const DynamicArray<Transaction>& history() const { return history_; }

    // ----- Luu tru -----
    StorageReport save();
    StorageReport load();      // file chua ton tai -> bao FILE_NOT_FOUND, khong phai loi
    bool          backup();    // chep 4 file vao data/backup, ten kem ngay
    void          clear();
    void          log(const std::string& message);

private:
    std::string               dataDir_;
    DynamicArray<Book>        books_;
    DynamicArray<Reader>      readers_;
    LinkedList<LoanSlip>      loans_;
    DynamicArray<Transaction> history_;
    Trie                      titleIndex_;   // ten sach -> ISBN
    int                       nextLoanNumber_;

    std::string pathOf(const char* fileName) const;
    long        indexOfBook(const std::string& isbn) const;     // -1 neu khong co
    long        indexOfReader(const std::string& cmnd) const;
    void        recordTransaction(const LoanSlip& slip, int type, const Date& date, long fine);
    void        updateNextLoanNumber(const char* loanId);
    void        quarantineBadFiles(const StorageReport& report);
    void        rebuildTitleIndex();
};

#endif
