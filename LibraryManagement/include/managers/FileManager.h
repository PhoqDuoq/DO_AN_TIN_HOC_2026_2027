#ifndef FILEMANAGER_H
#define FILEMANAGER_H
using namespace std;
#include <string>
#include <vector>
#include "Book.h"
#include "Reader.h"
#include "BorrowRecord.h"
#include "TransactionArray.h"



class FileManager {
public:
    FileManager();
    ~FileManager();

    bool saveBooks(const string& filePath, const vector<string>& records);
    bool loadBooks(const string& filePath, vector<string>& records);
    bool saveReaders(const string& filePath, const vector<string>& records);
    bool loadReaders(const string& filePath, vector<string>& records);
    bool saveBorrows(const string& filePath, const vector<string>& records);
    bool loadBorrows(const string& filePath, vector<string>& records);

    bool saveSnapshot(const string& filePath, const vector<string>& records);
    bool loadSnapshot(const string& filePath, vector<string>& records) const;
    bool restoreBackup(const string& filePath) const;

    bool saveBooksBinary(const string& filePath, const vector<Book>& books) const;
    bool loadBooksBinary(const string& filePath, vector<Book>& books) const;
    bool saveReadersBinary(const string& filePath, const vector<Reader>& readers) const;
    bool loadReadersBinary(const string& filePath, vector<Reader>& readers) const;
    bool saveBorrowsBinary(const string& filePath, const vector<BorrowRecord>& records) const;
    bool loadBorrowsBinary(const string& filePath, vector<BorrowRecord>& records) const;
    bool saveTransactionsBinary(const string& filePath, const vector<Transaction>& transactions) const;
    bool loadTransactionsBinary(const string& filePath, vector<Transaction>& transactions) const;

private:
    string trim(const string& value) const;
};

#endif
