#ifndef BORROW_RECORD_H
#define BORROW_RECORD_H

#include <string>
using namespace std;

class BorrowRecord {
public:
    BorrowRecord();
    BorrowRecord(int borrowId, int bookId, int readerId, const string& borrowDate, const string& dueDate);
    BorrowRecord(int borrowId, const string& bookISBN, const string& readerCMND,
                 const string& borrowDate, const string& dueDate);

    int getBorrowId() const;
    int getBookId() const;
    int getReaderId() const;
    string getBookISBN() const;
    string getReaderCMND() const;
    string getBorrowDate() const;
    string getDueDate() const;
    bool isReturned() const;
    string getReturnDate() const;
    long long getFineAmount() const;

    void setBorrowId(int borrowId);
    void setBookId(int bookId);
    void setReaderId(int readerId);
    void setBookISBN(const string& isbn);
    void setReaderCMND(const string& cmnd);
    void setBorrowDate(const string& borrowDate);
    void setDueDate(const string& dueDate);
    void markReturned(const string& returnDate, long long fineAmount);

private:
    int borrowId;
    int bookId;
    int readerId;
    string bookISBN;
    string readerCMND;
    string borrowDate;
    string dueDate;
    bool returned;
    string returnDate;
    long long fineAmount;
};

#endif
