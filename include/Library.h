// Library.h - Tang du lieu cua chuong trinh (khong in ra man hinh).
//
// CTDL dung trong tuan 5:
//   - LinkedList<LoanSlip>      : danh sach phieu muon  (CTDL #4 - DSLK don)
//   - DynamicArray<Transaction> : lich su giao dich     (CTDL #5 - mang dong)
//   - File nhi phan .dat        : luu toan bo du lieu   (CTDL #8)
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

const char* cardTypeName(int cardType);

// Ket qua xoa sach / doc gia
enum class RemoveResult { Ok, NotFound, InUse };

// Ly do lap phieu muon that bai
enum class LoanError { None, ReaderNotFound, BookNotFound, OutOfStock };
const char* loanErrorMessage(LoanError error);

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
    const DynamicArray<Book>& books() const { return books_; }

    // ----- Doc gia -----
    bool         addReader(const Reader& reader);      // false neu trung CMND
    Reader*      findReader(const std::string& cmnd);
    RemoveResult removeReader(const std::string& cmnd);  // InUse neu dang muon sach
    const DynamicArray<Reader>& readers() const { return readers_; }

    // ----- Phieu muon (DSLK don) -----
    // Tuan 5 chi lap phieu va luu tru; kiem tra rang buoc day du + tinh phat o tuan 6.
    LoanError addLoan(const std::string& cmnd, const std::string& isbn, const Date& borrowDate,
                      int loanDays, std::string& outLoanId);
    bool      removeLoan(const std::string& loanId);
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
    int                       nextLoanNumber_;

    std::string pathOf(const char* fileName) const;
    long        indexOfBook(const std::string& isbn) const;     // -1 neu khong co
    long        indexOfReader(const std::string& cmnd) const;
    void        recordTransaction(const LoanSlip& slip, int type, const Date& date);
    void        updateNextLoanNumber(const char* loanId);
    void        quarantineBadFiles(const StorageReport& report);
};

#endif
