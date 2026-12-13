#include "BorrowRecord.h"

BorrowRecord::BorrowRecord()
    : borrowId(0), bookId(0), readerId(0), borrowDate(""), dueDate(""),
      returned(false), returnDate(""), fineAmount(0) {}

BorrowRecord::BorrowRecord(int borrowId, int bookId, int readerId, const string& borrowDate, const string& dueDate)
    : borrowId(borrowId), bookId(bookId), readerId(readerId), borrowDate(borrowDate),
      dueDate(dueDate), returned(false), returnDate(""), fineAmount(0) {}

BorrowRecord::BorrowRecord(int borrowId, const string& bookISBN, const string& readerCMND,
                           const string& borrowDate, const string& dueDate)
    : borrowId(borrowId), bookId(0), readerId(0), bookISBN(bookISBN), readerCMND(readerCMND),
      borrowDate(borrowDate), dueDate(dueDate), returned(false), returnDate(""), fineAmount(0) {}

int BorrowRecord::getBorrowId() const { return borrowId; }
int BorrowRecord::getBookId() const { return bookId; }
int BorrowRecord::getReaderId() const { return readerId; }
string BorrowRecord::getBookISBN() const { return bookISBN; }
string BorrowRecord::getReaderCMND() const { return readerCMND; }
string BorrowRecord::getBorrowDate() const { return borrowDate; }
string BorrowRecord::getDueDate() const { return dueDate; }
bool BorrowRecord::isReturned() const { return returned; }
string BorrowRecord::getReturnDate() const { return returnDate; }
long long BorrowRecord::getFineAmount() const { return fineAmount; }

void BorrowRecord::setBorrowId(int borrowId) { this->borrowId = borrowId; }
void BorrowRecord::setBookId(int bookId) { this->bookId = bookId; }
void BorrowRecord::setReaderId(int readerId) { this->readerId = readerId; }
void BorrowRecord::setBookISBN(const string& isbn) { bookISBN = isbn; }
void BorrowRecord::setReaderCMND(const string& cmnd) { readerCMND = cmnd; }
void BorrowRecord::setBorrowDate(const string& borrowDate) { this->borrowDate = borrowDate; }
void BorrowRecord::setDueDate(const string& dueDate) { this->dueDate = dueDate; }
void BorrowRecord::markReturned(const string& date, long long fine) {
    returned = true;
    returnDate = date;
    fineAmount = fine;
}
