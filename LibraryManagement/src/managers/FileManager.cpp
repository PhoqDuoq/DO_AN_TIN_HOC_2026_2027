#include "FileManager.h"

#include <fstream>
#include <sstream>
#include <cstdint>
#include <cstring>
#include <limits>
using namespace std;

namespace {
const uint32_t MAX_RECORDS = 1000000u;
const uint32_t MAX_STRING_SIZE = 1024u * 1024u;

bool writeString(ostream& out, const string& value) {
    if (value.size() > MAX_STRING_SIZE) return false;
    uint32_t size = static_cast<uint32_t>(value.size());
    out.write(reinterpret_cast<const char*>(&size), sizeof(size));
    out.write(value.data(), size);
    return out.good();
}

bool readString(istream& in, string& value) {
    uint32_t size = 0;
    in.read(reinterpret_cast<char*>(&size), sizeof(size));
    if (!in.good() || size > MAX_STRING_SIZE) return false;
    value.assign(size, '\0');
    if (size) in.read(&value[0], size);
    return in.good();
}

bool backupFile(const string& path) {
    ifstream current(path.c_str(), ios::binary);
    if (!current.is_open()) return true;
    ofstream backup((path + ".bak").c_str(), ios::binary | ios::trunc);
    if (!backup.is_open()) return false;
    if (current.peek() == char_traits<char>::eof()) return backup.good();
    backup << current.rdbuf();
    return backup.good();
}
}

FileManager::FileManager() = default;

FileManager::~FileManager() = default;

bool FileManager::saveBooksBinary(const string& filePath, const vector<Book>& books) const {
    if (books.size() > MAX_RECORDS || !backupFile(filePath)) return false;
    ofstream out(filePath.c_str(), ios::binary | ios::trunc);
    if (!out.is_open()) return false;
    const char magic[8] = {'L','I','B','B','O','O','K','1'};
    uint32_t count = static_cast<uint32_t>(books.size());
    out.write(magic, sizeof(magic));
    out.write(reinterpret_cast<const char*>(&count), sizeof(count));
    for (size_t i = 0; i < books.size() && out.good(); ++i) {
        const Book& b = books[i];
        out.write(reinterpret_cast<const char*>(&b.publicationYear), sizeof(b.publicationYear));
        out.write(reinterpret_cast<const char*>(&b.quantity), sizeof(b.quantity));
        if (!writeString(out, b.ISBN) || !writeString(out, b.title) ||
            !writeString(out, b.author) || !writeString(out, b.category)) return false;
    }
    return out.good();
}

bool FileManager::loadBooksBinary(const string& filePath, vector<Book>& books) const {
    ifstream in(filePath.c_str(), ios::binary);
    if (!in.is_open()) return false;
    char magic[8]; uint32_t count = 0;
    in.read(magic, sizeof(magic));
    in.read(reinterpret_cast<char*>(&count), sizeof(count));
    const char expected[8] = {'L','I','B','B','O','O','K','1'};
    if (!in.good() || memcmp(magic, expected, sizeof(magic)) != 0 || count > MAX_RECORDS) return false;
    vector<Book> loaded; loaded.reserve(count);
    for (uint32_t i = 0; i < count; ++i) {
        int year = 0, quantity = 0; string isbn, title, author, category;
        in.read(reinterpret_cast<char*>(&year), sizeof(year));
        in.read(reinterpret_cast<char*>(&quantity), sizeof(quantity));
        if (!in.good() || !readString(in, isbn) || !readString(in, title) ||
            !readString(in, author) || !readString(in, category)) return false;
        loaded.push_back(Book(isbn, title, author, category, year, quantity));
    }
    if (in.peek() != char_traits<char>::eof()) return false;
    books.swap(loaded);
    return true;
}

bool FileManager::saveReadersBinary(const string& filePath, const vector<Reader>& readers) const {
    if (readers.size() > MAX_RECORDS || !backupFile(filePath)) return false;
    ofstream out(filePath.c_str(), ios::binary | ios::trunc);
    if (!out.is_open()) return false;
    const char magic[8] = {'L','I','B','R','D','R','1','\0'};
    uint32_t count = static_cast<uint32_t>(readers.size());
    out.write(magic, sizeof(magic));
    out.write(reinterpret_cast<const char*>(&count), sizeof(count));
    for (size_t i = 0; i < readers.size() && out.good(); ++i) {
        if (!writeString(out, readers[i].CMND) || !writeString(out, readers[i].fullName) ||
            !writeString(out, readers[i].email) || !writeString(out, readers[i].phone) ||
            !writeString(out, readers[i].cardType)) return false;
    }
    return out.good();
}

bool FileManager::loadReadersBinary(const string& filePath, vector<Reader>& readers) const {
    ifstream in(filePath.c_str(), ios::binary);
    if (!in.is_open()) return false;
    char magic[8]; uint32_t count = 0;
    in.read(magic, sizeof(magic));
    in.read(reinterpret_cast<char*>(&count), sizeof(count));
    const char expected[8] = {'L','I','B','R','D','R','1','\0'};
    if (!in.good() || memcmp(magic, expected, sizeof(magic)) != 0 || count > MAX_RECORDS) return false;
    vector<Reader> loaded; loaded.reserve(count);
    for (uint32_t i = 0; i < count; ++i) {
        Reader r;
        if (!readString(in, r.CMND) || !readString(in, r.fullName) ||
            !readString(in, r.email) || !readString(in, r.phone) ||
            !readString(in, r.cardType)) return false;
        loaded.push_back(r);
    }
    if (in.peek() != char_traits<char>::eof()) return false;
    readers.swap(loaded);
    return true;
}

bool FileManager::saveBorrowsBinary(const string& filePath, const vector<BorrowRecord>& records) const {
    if (records.size() > MAX_RECORDS || !backupFile(filePath)) return false;
    ofstream out(filePath.c_str(), ios::binary | ios::trunc);
    if (!out.is_open()) return false;
    const char magic[8] = {'L','I','B','B','O','R','1','\0'};
    uint32_t count = static_cast<uint32_t>(records.size());
    out.write(magic, sizeof(magic));
    out.write(reinterpret_cast<const char*>(&count), sizeof(count));
    for (size_t i = 0; i < records.size() && out.good(); ++i) {
        const BorrowRecord& r = records[i];
        int borrowId = r.getBorrowId(), bookId = r.getBookId(), readerId = r.getReaderId();
        uint8_t returned = r.isReturned() ? 1 : 0;
        int64_t fine = static_cast<int64_t>(r.getFineAmount());
        out.write(reinterpret_cast<const char*>(&borrowId), sizeof(borrowId));
        out.write(reinterpret_cast<const char*>(&bookId), sizeof(bookId));
        out.write(reinterpret_cast<const char*>(&readerId), sizeof(readerId));
        out.write(reinterpret_cast<const char*>(&returned), sizeof(returned));
        out.write(reinterpret_cast<const char*>(&fine), sizeof(fine));
        if (!writeString(out, r.getBookISBN()) || !writeString(out, r.getReaderCMND()) ||
            !writeString(out, r.getBorrowDate()) || !writeString(out, r.getDueDate()) ||
            !writeString(out, r.getReturnDate())) return false;
    }
    return out.good();
}

bool FileManager::loadBorrowsBinary(const string& filePath, vector<BorrowRecord>& records) const {
    ifstream in(filePath.c_str(), ios::binary);
    if (!in.is_open()) return false;
    char magic[8]; uint32_t count = 0;
    in.read(magic, sizeof(magic));
    in.read(reinterpret_cast<char*>(&count), sizeof(count));
    const char expected[8] = {'L','I','B','B','O','R','1','\0'};
    if (!in.good() || memcmp(magic, expected, sizeof(magic)) != 0 || count > MAX_RECORDS) return false;
    vector<BorrowRecord> loaded; loaded.reserve(count);
    for (uint32_t i = 0; i < count; ++i) {
        int borrowId = 0, bookId = 0, readerId = 0;
        uint8_t returned = 0; int64_t fine = 0;
        string isbn, cmnd, borrowDate, dueDate, returnDate;
        in.read(reinterpret_cast<char*>(&borrowId), sizeof(borrowId));
        in.read(reinterpret_cast<char*>(&bookId), sizeof(bookId));
        in.read(reinterpret_cast<char*>(&readerId), sizeof(readerId));
        in.read(reinterpret_cast<char*>(&returned), sizeof(returned));
        in.read(reinterpret_cast<char*>(&fine), sizeof(fine));
        if (!in.good() || returned > 1 || fine < 0 ||
            !readString(in, isbn) || !readString(in, cmnd) ||
            !readString(in, borrowDate) || !readString(in, dueDate) ||
            !readString(in, returnDate)) return false;
        BorrowRecord record = isbn.empty() || cmnd.empty()
            ? BorrowRecord(borrowId, bookId, readerId, borrowDate, dueDate)
            : BorrowRecord(borrowId, isbn, cmnd, borrowDate, dueDate);
        if (returned) record.markReturned(returnDate, static_cast<long long>(fine));
        loaded.push_back(record);
    }
    if (in.peek() != char_traits<char>::eof()) return false;
    records.swap(loaded);
    return true;
}

bool FileManager::saveTransactionsBinary(const string& filePath, const vector<Transaction>& transactions) const {
    if (transactions.size() > MAX_RECORDS || !backupFile(filePath)) return false;
    ofstream out(filePath.c_str(), ios::binary | ios::trunc);
    if (!out.is_open()) return false;
    const char magic[8] = {'L','I','B','T','R','N','1','\0'};
    uint32_t count = static_cast<uint32_t>(transactions.size());
    out.write(magic, sizeof(magic));
    out.write(reinterpret_cast<const char*>(&count), sizeof(count));
    for (size_t i = 0; i < transactions.size() && out.good(); ++i) {
        out.write(reinterpret_cast<const char*>(&transactions[i].id), sizeof(transactions[i].id));
        if (!writeString(out, transactions[i].type) ||
            !writeString(out, transactions[i].description) ||
            !writeString(out, transactions[i].timestamp)) return false;
    }
    return out.good();
}

bool FileManager::loadTransactionsBinary(const string& filePath, vector<Transaction>& transactions) const {
    ifstream in(filePath.c_str(), ios::binary);
    if (!in.is_open()) return false;
    char magic[8]; uint32_t count = 0;
    in.read(magic, sizeof(magic));
    in.read(reinterpret_cast<char*>(&count), sizeof(count));
    const char expected[8] = {'L','I','B','T','R','N','1','\0'};
    if (!in.good() || memcmp(magic, expected, sizeof(magic)) != 0 || count > MAX_RECORDS) return false;
    vector<Transaction> loaded; loaded.reserve(count);
    for (uint32_t i = 0; i < count; ++i) {
        Transaction transaction;
        in.read(reinterpret_cast<char*>(&transaction.id), sizeof(transaction.id));
        if (!in.good() || transaction.id <= 0 ||
            !readString(in, transaction.type) || !readString(in, transaction.description) ||
            !readString(in, transaction.timestamp)) return false;
        loaded.push_back(transaction);
    }
    if (in.peek() != char_traits<char>::eof()) return false;
    transactions.swap(loaded);
    return true;
}

string FileManager::trim(const string& value) const {
    const string whitespace = " \t\n\r";
    size_t start = value.find_first_not_of(whitespace);
    if (start == string::npos) return "";
    size_t end = value.find_last_not_of(whitespace);
    return value.substr(start, end - start + 1);
}

bool FileManager::saveBooks(const string& filePath, const vector<string>& records) {
    ofstream out(filePath);
    if (!out.is_open()) return false;
    for (const auto& record : records) {
        out << record << '\n';
    }
    return true;
}

bool FileManager::loadBooks(const string& filePath, vector<string>& records) {
    ifstream in(filePath);
    if (!in.is_open()) return false;
    string line;
    while (getline(in, line)) {
        if (!line.empty()) {
            records.push_back(trim(line));
        }
    }
    return true;
}

bool FileManager::saveReaders(const string& filePath, const vector<string>& records) {
    ofstream out(filePath);
    if (!out.is_open()) return false;
    for (const auto& record : records) {
        out << record << '\n';
    }
    return true;
}

bool FileManager::loadReaders(const string& filePath, vector<string>& records) {
    ifstream in(filePath);
    if (!in.is_open()) return false;
    string line;
    while (getline(in, line)) {
        if (!line.empty()) {
            records.push_back(trim(line));
        }
    }
    return true;
}

bool FileManager::saveBorrows(const string& filePath, const vector<string>& records) {
    ofstream out(filePath);
    if (!out.is_open()) return false;
    for (const auto& record : records) {
        out << record << '\n';
    }
    return true;
}

bool FileManager::loadBorrows(const string& filePath, vector<string>& records) {
    ifstream in(filePath);
    if (!in.is_open()) return false;
    string line;
    while (getline(in, line)) {
        if (!line.empty()) {
            records.push_back(trim(line));
        }
    }
    return true;
}

bool FileManager::saveSnapshot(const string& filePath, const vector<string>& records) {
    // Keep the current file as .bak before writing the new version.
    ifstream current(filePath.c_str(), ios::binary);
    if (current.is_open()) {
        ofstream backup((filePath + ".bak").c_str(), ios::binary | ios::trunc);
        if (!backup.is_open()) return false;
        backup << current.rdbuf();
        if (!backup.good()) return false;
    }

    ofstream out(filePath.c_str(), ios::trunc);
    if (!out.is_open()) return false;
    for (size_t i = 0; i < records.size(); ++i) out << records[i] << '\n';
    return out.good();
}

bool FileManager::loadSnapshot(const string& filePath, vector<string>& records) const {
    ifstream in(filePath.c_str());
    if (!in.is_open()) return false;
    string line;
    while (getline(in, line)) if (!line.empty()) records.push_back(line);
    return in.eof();
}

bool FileManager::restoreBackup(const string& filePath) const {
    ifstream backup((filePath + ".bak").c_str(), ios::binary);
    if (!backup.is_open()) return false;
    ostringstream oldVersion;
    oldVersion << backup.rdbuf();
    if (!backup.good() && !backup.eof()) return false;

    ifstream current(filePath.c_str(), ios::binary);
    ostringstream newVersion;
    if (current.is_open()) newVersion << current.rdbuf();

    ofstream out(filePath.c_str(), ios::binary | ios::trunc);
    if (!out.is_open()) return false;
    out << oldVersion.str();
    if (!out.good()) return false;
    out.close();

    // Swap snapshots so the version replaced by restore can be recovered too.
    ofstream backupOut((filePath + ".bak").c_str(), ios::binary | ios::trunc);
    if (!backupOut.is_open()) return false;
    backupOut << newVersion.str();
    return backupOut.good();
}
