#include "LibraryManager.h"
#include <iostream>
#include <limits>
#include <sstream>
#include <chrono>
#include <cstdio>
#include <iomanip>
#include <fstream>
#include <ctime>
#include <algorithm>
#include <map>

using namespace std;

namespace {
vector<string> splitRecord(const string& line) {
    vector<string> fields;
    string field;
    stringstream stream(line);
    while (getline(stream, field, '|')) fields.push_back(field);
    if (!line.empty() && line[line.size() - 1] == '|') fields.push_back("");
    return fields;
}

bool dateToDays(const string& value, long long& days) {
    if (value.size() != 10 || value[4] != '-' || value[7] != '-') return false;
    for (size_t i = 0; i < value.size(); ++i)
        if (i != 4 && i != 7 && (value[i] < '0' || value[i] > '9')) return false;
    int year = stoi(value.substr(0, 4));
    int month = stoi(value.substr(5, 2));
    int day = stoi(value.substr(8, 2));
    if (year < 1 || month < 1 || month > 12) return false;
    static const int monthDays[] = {31,28,31,30,31,30,31,31,30,31,30,31};
    int maxDay = monthDays[month - 1];
    bool leap = year % 4 == 0 && (year % 100 != 0 || year % 400 == 0);
    if (month == 2 && leap) ++maxDay;
    if (day < 1 || day > maxDay) return false;
    int adjustedYear = year - (month <= 2);
    int era = (adjustedYear >= 0 ? adjustedYear : adjustedYear - 399) / 400;
    unsigned yearOfEra = static_cast<unsigned>(adjustedYear - era * 400);
    unsigned adjustedMonth = static_cast<unsigned>(month + (month > 2 ? -3 : 9));
    unsigned dayOfYear = (153 * adjustedMonth + 2) / 5 + static_cast<unsigned>(day - 1);
    unsigned dayOfEra = yearOfEra * 365 + yearOfEra / 4 - yearOfEra / 100 + dayOfYear;
    days = static_cast<long long>(era) * 146097 + dayOfEra;
    return true;
}

string todayString() {
    time_t now = time(nullptr);
    tm* local = localtime(&now);
    char value[16] = {0};
    if (local) strftime(value, sizeof(value), "%Y-%m-%d", local);
    return value;
}

// ================= (Tuan 8) Ho tro do hieu nang Trie =================

// Bo sinh so gia ngau nhien co dinh (cung seed -> cung du lieu) de do lai duoc
struct SimpleRandom {
    unsigned long long state;
    explicit SimpleRandom(unsigned long long seed) : state(seed) {}
    unsigned next(unsigned bound) {
        state = state * 6364136223846793005ULL + 1442695040888963407ULL;
        return static_cast<unsigned>((state >> 33) % bound);
    }
};

// Ten sach gia lap: 2-4 tu ghep tu cac am tiet + so tap, vd "lap trinh du lieu 123"
string randomBookTitle(SimpleRandom& rng) {
    static const char* const SYLLABLES[] = {"lap", "trinh", "cau", "truc", "du", "lieu", "giai", "thuat",
                                            "mang", "may", "tinh", "kinh", "te", "van", "hoc", "khoa",
                                            "ly", "hoa", "sinh", "toan", "anh", "nhat", "han", "co",
                                            "ban", "nang", "cao", "quan", "tri", "he", "thong", "so"};
    const unsigned count = sizeof(SYLLABLES) / sizeof(SYLLABLES[0]);
    string title;
    unsigned words = 2 + rng.next(3);
    for (unsigned w = 0; w < words; ++w) {
        if (w) title += ' ';
        title += SYLLABLES[rng.next(count)];
    }
    return title + " " + to_string(rng.next(1000));
}

bool startsWith(const string& text, const string& prefix) {
    return text.size() >= prefix.size() && text.compare(0, prefix.size(), prefix) == 0;
}

template <typename Work>
double elapsedMicros(Work work) {
    chrono::steady_clock::time_point start = chrono::steady_clock::now();
    work();
    return chrono::duration<double, micro>(chrono::steady_clock::now() - start).count();
}

const size_t SUGGESTION_LIMIT = 10;   // so goi y autocomplete hien thi

// ---- Trie vs tim tuan tu tren du lieu gia lap (dung chung cho menu 18 va 19) ----
struct TrieBenchRow {
    size_t n;
    double avgMatches;
    double trieSuggest, scanSuggest;   // autocomplete: dem + lay SUGGESTION_LIMIT goi y (micro giay / lan)
    double trieCollect, scanCollect;   // lay het ket qua khop (micro giay / lan)
    size_t nodes, memoryMB;
    bool consistent;                   // 2 cach cho cung so ket qua
};

TrieBenchRow measureTrie(size_t n, size_t queries) {
    SimpleRandom rng(20261209ULL);
    vector<string> titles;
    titles.reserve(n);
    for (size_t i = 0; i < n; ++i) titles.push_back(BookTrie::normalize(randomBookTitle(rng)));
    vector<string> prefixes;
    for (size_t q = 0; q < queries; ++q)
        prefixes.push_back(titles[rng.next(static_cast<unsigned>(n))].substr(0, 2 + rng.next(5)));

    BookTrie trie;
    for (size_t i = 0; i < n; ++i) trie.insert(titles[i], to_string(i));

    size_t trieTotal = 0, scanTotal = 0, trieAll = 0, scanAll = 0;
    double trieSuggest = elapsedMicros([&] {
        for (size_t q = 0; q < queries; ++q) {
            trieTotal += trie.countPrefix(prefixes[q]);
            trie.searchPrefix(prefixes[q], SUGGESTION_LIMIT);
        }
    });
    double scanSuggest = elapsedMicros([&] {
        for (size_t q = 0; q < queries; ++q) {
            vector<size_t> top;
            for (size_t i = 0; i < n; ++i) {
                if (!startsWith(titles[i], prefixes[q])) continue;
                ++scanTotal;   // phai duyet het n ten moi dem duoc tong
                if (top.size() < SUGGESTION_LIMIT) top.push_back(i);
            }
        }
    });
    double trieCollect = elapsedMicros([&] {
        for (size_t q = 0; q < queries; ++q) trieAll += trie.searchPrefix(prefixes[q]).size();
    });
    double scanCollect = elapsedMicros([&] {
        for (size_t q = 0; q < queries; ++q) {
            vector<string> all;
            for (size_t i = 0; i < n; ++i)
                if (startsWith(titles[i], prefixes[q])) all.push_back(to_string(i));
            scanAll += all.size();
        }
    });

    TrieBenchRow row;
    row.n = n;
    row.avgMatches = static_cast<double>(trieTotal) / queries;
    row.trieSuggest = trieSuggest / queries;
    row.scanSuggest = scanSuggest / queries;
    row.trieCollect = trieCollect / queries;
    row.scanCollect = scanCollect / queries;
    row.nodes = trie.nodeCount();
    row.memoryMB = trie.memoryBytes() / (1024 * 1024);
    row.consistent = trieTotal == scanTotal && trieAll == scanAll;
    return row;
}

// ---- (Tuan 9) AVL vs BST: them va tim sach theo khoa ----
struct TreeBenchRow {
    size_t n;
    bool sortedInput;              // true: them theo thu tu tang dan (truong hop xau cua BST)
    double avlInsert, bstInsert;   // micro giay / lan them
    double avlSearch, bstSearch;   // micro giay / lan tim
    int avlHeight;
    bool allFound;
};

TreeBenchRow measureTrees(size_t n, bool sortedInput) {
    // Khoa "K000001"...: dung lam ca ISBN (khoa AVL) va ten sach (khoa BST) de so sanh cong bang
    vector<Book> books;
    books.reserve(n);
    for (size_t i = 0; i < n; ++i) {
        char key[16];
        snprintf(key, sizeof(key), "K%06u", static_cast<unsigned>(i));
        books.push_back(Book(key, key, "Tac gia", "The loai", 2020, 1));
    }
    SimpleRandom rng(20270101ULL);
    if (!sortedInput)   // tron ngau nhien (Fisher-Yates)
        for (size_t i = n - 1; i > 0; --i) swap(books[i], books[rng.next(static_cast<unsigned>(i + 1))]);

    vector<size_t> order(n);   // thu tu tim: ngau nhien, giong nhau cho ca 2 cay
    for (size_t i = 0; i < n; ++i) order[i] = i;
    for (size_t i = n - 1; i > 0; --i) swap(order[i], order[rng.next(static_cast<unsigned>(i + 1))]);

    AVLTree avl;
    BSTree bst;
    double avlInsert = elapsedMicros([&] { for (size_t i = 0; i < n; ++i) avl.insert(books[i]); });
    double bstInsert = elapsedMicros([&] { for (size_t i = 0; i < n; ++i) bst.insert(books[i]); });

    size_t avlFound = 0, bstFound = 0;
    double avlSearch = elapsedMicros([&] {
        for (size_t i = 0; i < n; ++i) if (avl.search(books[order[i]].ISBN)) ++avlFound;
    });
    double bstSearch = elapsedMicros([&] {
        for (size_t i = 0; i < n; ++i) {
            const Book& b = books[order[i]];
            if (bst.search(b.title, b.ISBN)) ++bstFound;
        }
    });

    TreeBenchRow row;
    row.n = n;
    row.sortedInput = sortedInput;
    row.avlInsert = avlInsert / n;
    row.bstInsert = bstInsert / n;
    row.avlSearch = avlSearch / n;
    row.bstSearch = bstSearch / n;
    row.avlHeight = avl.getHeight();
    row.allFound = avlFound == n && bstFound == n;
    return row;
}

// ---- (Tuan 9) Hash Table vs tim tuan tu: tim doc gia theo CMND ----
struct HashBenchRow {
    size_t n, buckets;
    double hashSearch, scanSearch;   // micro giay / lan tim
    bool consistent;
};

size_t nextPrime(size_t value) {
    if (value < 2) return 2;
    for (size_t p = value;; ++p) {
        bool prime = true;
        for (size_t d = 2; d * d <= p; ++d)
            if (p % d == 0) { prime = false; break; }
        if (prime) return p;
    }
}

HashBenchRow measureHash(size_t n, size_t buckets, size_t queries) {
    vector<Reader> readers(n);
    for (size_t i = 0; i < n; ++i) {
        char cmnd[20];
        snprintf(cmnd, sizeof(cmnd), "0792%08u", static_cast<unsigned>(i));
        readers[i].CMND = cmnd;
        readers[i].fullName = "Doc gia " + to_string(i);
    }
    ReaderHashTable table(buckets);
    for (size_t i = 0; i < n; ++i) table.insert(readers[i]);

    // 80% CMND co that, 20% CMND khong ton tai (truong hop phai duyet het)
    SimpleRandom rng(20270102ULL);
    vector<string> keys;
    for (size_t q = 0; q < queries; ++q)
        keys.push_back(q % 5 == 4 ? "X" + to_string(q) : readers[rng.next(static_cast<unsigned>(n))].CMND);

    size_t hashHits = 0, scanHits = 0;
    double hashUs = elapsedMicros([&] {
        for (size_t q = 0; q < queries; ++q) if (table.find(keys[q])) ++hashHits;
    });
    double scanUs = elapsedMicros([&] {
        for (size_t q = 0; q < queries; ++q)
            for (size_t i = 0; i < n; ++i)
                if (readers[i].CMND == keys[q]) { ++scanHits; break; }
    });

    HashBenchRow row;
    row.n = n;
    row.buckets = table.bucketCount();
    row.hashSearch = hashUs / queries;
    row.scanSearch = scanUs / queries;
    row.consistent = hashHits == scanHits;
    return row;
}
}

LibraryManager::LibraryManager()
    : bookDataPath("LibraryManagement/data/books.dat"),
      authorDataPath("LibraryManagement/data/readers.dat"),
      borrowDataPath("LibraryManagement/data/borrows.dat"),
      transactionsDataPath("LibraryManagement/data/transactions.dat"),
      nextTransactionId(1) {
    ifstream rootData(bookDataPath.c_str());
    if (!rootData.good()) {
        ifstream rootLegacy("LibraryManagement/data/book_data.txt");
        ifstream rootReadersLegacy("LibraryManagement/data/author_data.txt");
        if (rootLegacy.good() || rootReadersLegacy.good()) {
            // Keep the project-root data location when only the legacy text files exist.
        } else {
        bookDataPath = "data/books.dat";
        authorDataPath = "data/readers.dat";
        ifstream localData(bookDataPath.c_str());
        if (!localData.good()) {
            ifstream localLegacy("data/book_data.txt");
            ifstream localReadersLegacy("data/author_data.txt");
            if (!localLegacy.good() && !localReadersLegacy.good()) {
            bookDataPath = "LibraryManagement/data/books.dat";
            authorDataPath = "LibraryManagement/data/readers.dat";
            }
        }
        }
    }
    borrowDataPath = bookDataPath.substr(0, bookDataPath.find_last_of("/\\") + 1) + "borrows.dat";
    transactionsDataPath = bookDataPath.substr(0, bookDataPath.find_last_of("/\\") + 1) + "transactions.dat";
    loadData();
}

LibraryManager::~LibraryManager() {
    clear();
}

void LibraryManager::clear() {
    avlTree.clear();
    bstTree.clear();
    titleTrie.clear();
    readerTable.clear();
    borrowRecords.clear();
    transactionHistory.clear();
    nextTransactionId = 1;
}

void LibraryManager::loadData() {
    clear();
    vector<Book> books;
    vector<Reader> readers;
    bool migrated = false;
    if (!fileManager.loadBooksBinary(bookDataPath, books)) {
        vector<string> rows;
        string legacyPath = bookDataPath.substr(0, bookDataPath.find_last_of("/\\") + 1) + "book_data.txt";
        if (fileManager.loadSnapshot(legacyPath, rows)) {
            for (size_t i = 0; i < rows.size(); ++i) {
                vector<string> f = splitRecord(rows[i]);
                try {
                    if (f.size() == 7 && f[0] == "BOOK")
                        books.push_back(Book(f[1], f[2], f[3], f[4], stoi(f[5]), stoi(f[6])));
                } catch (...) {}
            }
            migrated = !rows.empty();
        }
    }
    if (!fileManager.loadReadersBinary(authorDataPath, readers)) {
        vector<string> rows;
        string legacyPath = authorDataPath.substr(0, authorDataPath.find_last_of("/\\") + 1) + "author_data.txt";
        if (fileManager.loadSnapshot(legacyPath, rows)) {
            for (size_t i = 0; i < rows.size(); ++i) {
                vector<string> f = splitRecord(rows[i]);
                if (f.size() == 6 && f[0] == "READER") {
                    Reader reader; reader.CMND = f[1]; reader.fullName = f[2];
                    reader.email = f[3]; reader.phone = f[4]; reader.cardType = f[5];
                    readers.push_back(reader);
                }
            }
            migrated = migrated || !rows.empty();
        }
    }
    for (size_t i = 0; i < books.size(); ++i) {
        string error;
        if (books[i].isValid(&error) && avlTree.insert(books[i])) {
            bstTree.insert(books[i]);
            titleTrie.insert(books[i].title, books[i].ISBN);   // Tuan 8: chi muc Trie
        }
    }
    for (size_t i = 0; i < readers.size(); ++i) readerTable.insert(readers[i]);
    vector<BorrowRecord> savedBorrows;
    if (fileManager.loadBorrowsBinary(borrowDataPath, savedBorrows)) {
        for (size_t i = 0; i < savedBorrows.size(); ++i) {
            const BorrowRecord& record = savedBorrows[i];
            if (record.getBorrowId() <= 0 || borrowRecords.find(record.getBorrowId())) continue;
            if (!record.getBookISBN().empty() && !avlTree.search(record.getBookISBN())) continue;
            if (!record.getReaderCMND().empty() && !readerTable.find(record.getReaderCMND())) continue;
            borrowRecords.pushBack(new BorrowRecord(record));
        }
    }
    vector<Transaction> savedTransactions;
    if (fileManager.loadTransactionsBinary(transactionsDataPath, savedTransactions)) {
        for (size_t i = 0; i < savedTransactions.size(); ++i) {
            transactionHistory.addTransaction(savedTransactions[i]);
            if (savedTransactions[i].id >= nextTransactionId)
                nextTransactionId = savedTransactions[i].id + 1;
        }
    }
    if (books.empty() && readers.empty() && !migrated)
        cout << "[!] Khong doc duoc du lieu sach/doc gia tu cac file .dat hoac .txt cu.\n";
    if (migrated && !saveData()) cout << "[!] Khong the chuyen du lieu cu sang file nhi phan.\n";
}

bool LibraryManager::saveData() {
    vector<Book> books = avlTree.toVector();
    vector<Reader> readers = readerTable.toVector();
    bool booksSaved = fileManager.saveBooksBinary(bookDataPath, books);
    bool readersSaved = fileManager.saveReadersBinary(authorDataPath, readers);
    return booksSaved && readersSaved;
}

void LibraryManager::recordTransaction(const string& type, const string& description) {
    Transaction transaction;
    transaction.id = nextTransactionId++;
    transaction.type = type;
    transaction.description = description;
    time_t now = time(nullptr);
    tm* local = localtime(&now);
    char stamp[32] = {0};
    if (local) strftime(stamp, sizeof(stamp), "%Y-%m-%d %H:%M:%S", local);
    transaction.timestamp = stamp;
    transactionHistory.addTransaction(transaction);
    if (!fileManager.saveTransactionsBinary(transactionsDataPath, transactionHistory.getTransactions()))
        cout << "[!] Khong ghi duoc file lich su giao dich.\n";
}

bool LibraryManager::addBorrowRecord(const BorrowRecord& record) {
    if (record.getBorrowId() <= 0 || borrowRecords.find(record.getBorrowId())) return false;
    if (!record.getBookISBN().empty() && !avlTree.search(record.getBookISBN())) return false;
    if (!record.getReaderCMND().empty() && !readerTable.find(record.getReaderCMND())) return false;
    borrowRecords.pushBack(new BorrowRecord(record));
    if (!saveBorrowRecords()) {
        borrowRecords.remove(record.getBorrowId());
        return false;
    }
    recordTransaction("BORROW", "Tao phieu muon #" + to_string(record.getBorrowId()));
    return true;
}

bool LibraryManager::removeBorrowRecord(int borrowId) {
    BorrowRecord* record = borrowRecords.find(borrowId);
    if (!record || !record->isReturned()) return false;
    BorrowRecord backup = *record;
    borrowRecords.remove(borrowId);
    if (!saveBorrowRecords()) {
        borrowRecords.pushBack(new BorrowRecord(backup));
        return false;
    }
    recordTransaction("BORROW_REMOVE", "Xoa phieu muon #" + to_string(borrowId));
    return true;
}

bool LibraryManager::saveBorrowRecords() {
    return fileManager.saveBorrowsBinary(borrowDataPath, borrowRecords.toVector());
}

bool LibraryManager::setBookQuantity(const string& isbn, int quantity) {
    Book* current = avlTree.search(isbn);
    if (!current || quantity < 0) return false;
    Book oldBook = *current;
    Book updated = oldBook;
    updated.quantity = quantity;
    if (!avlTree.update(isbn, updated)) return false;
    if (!bstTree.update(oldBook.title, isbn, updated)) {
        avlTree.update(isbn, oldBook);
        return false;
    }
    if (!saveData()) {
        avlTree.update(isbn, oldBook);
        bstTree.update(oldBook.title, isbn, oldBook);
        return false;
    }
    return true;
}

bool LibraryManager::borrowBook(int borrowId, const string& isbn, const string& cmnd,
                                const string& borrowDate, const string& dueDate, string& errorMsg) {
    if (borrowId <= 0 || borrowRecords.find(borrowId)) {
        errorMsg = "Ma phieu muon phai la so duong va chua duoc su dung.";
        return false;
    }
    Book* book = avlTree.search(isbn);
    if (!book) { errorMsg = "Khong tim thay sach theo ISBN."; return false; }
    if (book->quantity <= 0) { errorMsg = "Sach da het trong kho, khong the lap phieu muon."; return false; }
    if (!readerTable.find(cmnd)) { errorMsg = "Khong tim thay doc gia theo CMND."; return false; }
    vector<BorrowRecord> existingRecords = borrowRecords.toVector();
    for (size_t i = 0; i < existingRecords.size(); ++i) {
        if (!existingRecords[i].isReturned() && existingRecords[i].getBookISBN() == isbn &&
            existingRecords[i].getReaderCMND() == cmnd) {
            errorMsg = "Doc gia dang co phieu muon chua tra cho sach nay.";
            return false;
        }
    }
    long long borrowDay = 0, dueDay = 0;
    if (!dateToDays(borrowDate, borrowDay) || !dateToDays(dueDate, dueDay)) {
        errorMsg = "Ngay phai dung dinh dang YYYY-MM-DD va la ngay hop le.";
        return false;
    }
    if (dueDay < borrowDay) { errorMsg = "Han tra khong duoc truoc ngay muon."; return false; }
    if (!setBookQuantity(isbn, book->quantity - 1)) {
        errorMsg = "Khong cap nhat duoc so luong sach.";
        return false;
    }
    BorrowRecord record(borrowId, isbn, cmnd, borrowDate, dueDate);
    if (!addBorrowRecord(record)) {
        setBookQuantity(isbn, book->quantity + 1);
        errorMsg = "Khong ghi duoc phieu muon vao file.";
        return false;
    }
    errorMsg.clear();
    return true;
}

bool LibraryManager::returnBook(int borrowId, const string& returnDate,
                                long long& fineAmount, string& errorMsg) {
    BorrowRecord* record = borrowRecords.find(borrowId);
    if (!record) { errorMsg = "Khong tim thay ma phieu muon."; return false; }
    if (record->isReturned()) { errorMsg = "Phieu nay da duoc tra truoc do."; return false; }
    long long returnDay = 0, borrowDay = 0, dueDay = 0;
    if (!dateToDays(returnDate, returnDay) || !dateToDays(record->getBorrowDate(), borrowDay) ||
        !dateToDays(record->getDueDate(), dueDay)) {
        errorMsg = "Ngay phai dung dinh dang YYYY-MM-DD va la ngay hop le.";
        return false;
    }
    if (returnDay < borrowDay) { errorMsg = "Ngay tra khong duoc truoc ngay muon."; return false; }
    long long daysLate = returnDay > dueDay ? returnDay - dueDay : 0;
    fineAmount = daysLate * 1000;
    const string isbn = record->getBookISBN();
    Book* book = avlTree.search(isbn);
    if (!book) { errorMsg = "Sach cua phieu muon khong con trong he thong."; return false; }
    Book oldBook = *book;
    BorrowRecord oldRecord = *record;
    if (!setBookQuantity(isbn, oldBook.quantity + 1)) {
        errorMsg = "Khong cap nhat duoc so luong sach khi tra.";
        return false;
    }
    record->markReturned(returnDate, fineAmount);
    if (!saveBorrowRecords()) {
        *record = oldRecord;
        setBookQuantity(isbn, oldBook.quantity);
        errorMsg = "Khong ghi duoc trang thai tra sach vao file.";
        return false;
    }
    recordTransaction("RETURN", "Tra phieu #" + to_string(borrowId) +
                      ", phat " + to_string(fineAmount) + " VND");
    errorMsg.clear();
    return true;
}

bool LibraryManager::restorePreviousData() {
    if (!fileManager.restoreBackup(bookDataPath)) return false;
    if (!fileManager.restoreBackup(authorDataPath)) {
        fileManager.restoreBackup(bookDataPath); // Roll back the first swap.
        return false;
    }
    loadData();
    return true;
}

size_t LibraryManager::getTotalBooks() const {
    return avlTree.getSize();
}

bool LibraryManager::addBook(const Book& book, string& errorMsg) {
    // 1. Kiểm tra tính hợp lệ của dữ liệu đầu vào
    if (!book.isValid(&errorMsg)) {
        return false;
    }

    // 2. Kiểm tra ISBN trùng lặp trên cây AVL
    if (avlTree.search(book.ISBN) != nullptr) {
        errorMsg = "Ma ISBN [" + book.ISBN + "] da ton tai trong he thong. Khong the them trung!";
        return false;
    }

    // 3. Thêm vào cây AVL (cấu trúc quản lý chính)
    if (!avlTree.insert(book)) {
        errorMsg = "Loi he thong: Khong the them vao cay AVL.";
        return false;
    }

    // 4. Thêm vào cây BST (cấu trúc chỉ mục sắp xếp theo tên)
    if (!bstTree.insert(book)) {
        // Rollback hoàn tác cây AVL nếu BST thất bại để tránh mâu thuẫn dữ liệu
        avlTree.remove(book.ISBN);
        errorMsg = "Loi he thong: Khong the dong bo vao cay BST. Da hoan tac thao tac them.";
        return false;
    }

    // 5. (Tuan 8) Cap nhat chi muc Trie theo ten sach
    titleTrie.insert(book.title, book.ISBN);

    recordTransaction("BOOK_ADD", "Them sach " + book.ISBN);
    if (!saveData()) cout << "[!] Sach da them nhung khong ghi duoc file du lieu.\n";
    return true;
}

bool LibraryManager::updateBook(const string& isbn, const Book& newInfo, string& errorMsg) {
    // 1. Kiểm tra dữ liệu mới hợp lệ
    if (!newInfo.isValid(&errorMsg)) {
        return false;
    }

    // 2. Không cho phép thay đổi khóa chính ISBN
    if (newInfo.ISBN != isbn) {
        errorMsg = "Khong duoc thay doi ma ISBN dinh danh cua sach.";
        return false;
    }

    // 3. Tìm sách hiện tại trong cây AVL
    Book* existing = avlTree.search(isbn);
    if (!existing) {
        errorMsg = "Khong tim thay sach co ma ISBN [" + isbn + "] de cap nhat.";
        return false;
    }

    string oldTitle = existing->title;
    Book oldBook = *existing;

    // 4. Kiểm tra xem tên sách có thay đổi không
    if (oldTitle != newInfo.title) {
        // Tên sách thay đổi: vị trí trong BST phải thay đổi
        // Xóa nút cũ trong BST theo (oldTitle, isbn)
        if (!bstTree.remove(oldTitle, isbn)) {
            errorMsg = "Loi dong bo: Khong the xoa chi muc cu trong BST.";
            return false;
        }

        // Cập nhật thông tin trong cây AVL
        if (!avlTree.update(isbn, newInfo)) {
            // Hoàn tác: chèn lại vào BST
            bstTree.insert(oldBook);
            errorMsg = "Loi cap nhat cay AVL. Da hoan tac.";
            return false;
        }

        // Thêm nút mới vào cây BST với tên mới
        if (!bstTree.insert(newInfo)) {
            // Hoàn tác cả AVL và BST
            avlTree.update(isbn, oldBook);
            bstTree.insert(oldBook);
            errorMsg = "Loi dong bo BST voi ten moi. Da hoan tac toan bo.";
            return false;
        }
    } else {
        // Tên sách không đổi: chỉ cần cập nhật các trường thuộc tính
        if (!avlTree.update(isbn, newInfo)) {
            errorMsg = "Loi cap nhat tren cay AVL.";
            return false;
        }
        if (!bstTree.update(oldTitle, isbn, newInfo)) {
            // Hoàn tác lại AVL
            avlTree.update(isbn, oldBook);
            errorMsg = "Loi cap nhat thuoc tinh tren cay BST. Da hoan tac.";
            return false;
        }
    }

    // (Tuan 8) Doi ten sach -> go ten cu khoi Trie, them ten moi
    if (oldTitle != newInfo.title) {
        titleTrie.remove(oldTitle, isbn);
        titleTrie.insert(newInfo.title, isbn);
    }

    recordTransaction("BOOK_UPDATE", "Cap nhat sach " + isbn);
    if (!saveData()) cout << "[!] Sach da cap nhat nhung khong ghi duoc file du lieu.\n";
    return true;
}

bool LibraryManager::removeBook(const string& isbn, string& errorMsg) {
    if (isbn.empty()) {
        errorMsg = "Ma ISBN khong duoc de trong.";
        return false;
    }

    // 1. Tìm sách trong AVL để lấy tên sách tương ứng
    Book* found = avlTree.search(isbn);
    if (!found) {
        errorMsg = "Khong tim thay sach co ma ISBN [" + isbn + "] de xoa.";
        return false;
    }

    vector<BorrowRecord> loans = borrowRecords.toVector();
    for (size_t i = 0; i < loans.size(); ++i) {
        if (!loans[i].isReturned() && loans[i].getBookISBN() == isbn) {
            errorMsg = "Khong the xoa sach dang co phieu muon chua tra.";
            return false;
        }
    }

    string title = found->title;
    Book backupBook = *found;

    // 2. Xóa khỏi cây AVL
    if (!avlTree.remove(isbn)) {
        errorMsg = "Loi khi xoa sach khoi cay AVL.";
        return false;
    }

    // 3. Xóa khỏi cây BST
    if (!bstTree.remove(title, isbn)) {
        // Hoàn tác lại trên cây AVL để bảo đảm tính toàn vẹn
        avlTree.insert(backupBook);
        errorMsg = "Loi khi xoa sach khoi cay BST. Da hoan tac thao tac xoa tren AVL.";
        return false;
    }

    // 4. (Tuan 8) Go khoi chi muc Trie
    titleTrie.remove(title, isbn);

    recordTransaction("BOOK_REMOVE", "Xoa sach " + isbn);
    if (!saveData()) cout << "[!] Sach da xoa nhung khong ghi duoc file du lieu.\n";
    return true;
}

Book* LibraryManager::searchByISBN(const string& isbn) {
    return avlTree.search(isbn);
}

const Book* LibraryManager::searchByISBN(const string& isbn) const {
    return avlTree.search(isbn);
}

vector<Book> LibraryManager::searchByTitle(const string& title) const {
    return bstTree.searchByTitle(title);
}

vector<Book> LibraryManager::searchByTitlePrefix(const string& prefix, size_t limit,
                                                 size_t* totalMatches) const {
    if (totalMatches) *totalMatches = titleTrie.countPrefix(prefix);   // O(m) nho passCount

    vector<Book> result;
    vector<string> isbns = titleTrie.searchPrefix(prefix, limit);       // da sap theo ten
    for (size_t i = 0; i < isbns.size(); ++i) {
        const Book* book = avlTree.search(isbns[i]);                    // O(log n) tren AVL
        if (book) result.push_back(*book);
    }
    return result;
}

void LibraryManager::displayBooksByISBN() const {
    avlTree.display();
}

void LibraryManager::displayBooksByTitle() const {
    bstTree.display();
}

bool LibraryManager::checkAVLBalance(int& height, bool& balanced) const {
    height = avlTree.getHeight();
    balanced = avlTree.isBalanced();
    return balanced;
}

bool LibraryManager::addReader(const Reader& reader) {
    if (!readerTable.insert(reader)) return false;
    recordTransaction("READER_ADD", "Them doc gia " + reader.CMND);
    if (!saveData()) cout << "[!] Khong ghi duoc file du lieu.\n";
    return true;
}

bool LibraryManager::updateReader(const Reader& reader) {
    if (!readerTable.update(reader)) return false;
    recordTransaction("READER_UPDATE", "Cap nhat doc gia " + reader.CMND);
    if (!saveData()) cout << "[!] Khong ghi duoc file du lieu.\n";
    return true;
}

bool LibraryManager::removeReader(const string& cmnd) {
    vector<BorrowRecord> loans = borrowRecords.toVector();
    for (size_t i = 0; i < loans.size(); ++i)
        if (!loans[i].isReturned() && loans[i].getReaderCMND() == cmnd) return false;
    if (!readerTable.remove(cmnd)) return false;
    recordTransaction("READER_REMOVE", "Xoa doc gia " + cmnd);
    if (!saveData()) cout << "[!] Khong ghi duoc file du lieu.\n";
    return true;
}

const Reader* LibraryManager::searchReader(const string& cmnd) const {
    return readerTable.find(cmnd);
}

void LibraryManager::compareReaderSearch(const string& cmnd) const {
    const vector<Reader> readers = readerTable.toVector();
    size_t sequentialSteps = 0;
    const Reader* sequentialResult = nullptr;
    chrono::steady_clock::time_point sequentialStart = chrono::steady_clock::now();
    for (size_t i = 0; i < readers.size(); ++i) {
        ++sequentialSteps;
        if (readers[i].CMND == cmnd) {
            sequentialResult = &readers[i];
            break;
        }
    }
    chrono::steady_clock::time_point sequentialEnd = chrono::steady_clock::now();
    chrono::steady_clock::time_point hashStart = chrono::steady_clock::now();
    const Reader* hashResult = readerTable.find(cmnd);
    chrono::steady_clock::time_point hashEnd = chrono::steady_clock::now();
    cout << "Hash table:" << (hashResult ? "tim thay" : "khong tim thay")
         << ", bucket " << readerTable.bucketIndex(cmnd) << ", thoi gian "
         << chrono::duration_cast<chrono::nanoseconds>(hashEnd - hashStart).count() << " ns\n";
    cout << "Tim tuan tu: " << (sequentialResult ? "tim thay" : "khong tim thay")
         << ", so buoc " << sequentialSteps << ", thoi gian "
         << chrono::duration_cast<chrono::nanoseconds>(sequentialEnd - sequentialStart).count() << " ns\n";
}

vector<Book> LibraryManager::recommendBooksBFS(const string& isbn, size_t limit) const {
    const vector<Book> books = avlTree.toVector();
    size_t start = books.size();
    for (size_t i = 0; i < books.size(); ++i)
        if (books[i].ISBN == isbn) { start = i; break; }
    if (start == books.size() || limit == 0) return vector<Book>();

    BookGraph graph;
    for (size_t i = 0; i < books.size(); ++i) graph.addBook(static_cast<int>(i));
    for (size_t i = 0; i < books.size(); ++i) {
        if (books[i].category.empty()) continue;
        for (size_t j = i + 1; j < books.size(); ++j) {
            if (books[i].category == books[j].category) {
                graph.addEdge(static_cast<int>(i), static_cast<int>(j));
                graph.addEdge(static_cast<int>(j), static_cast<int>(i));
            }
        }
    }
    vector<int> order = graph.breadthFirst(static_cast<int>(start), books.size());
    vector<Book> result;
    for (size_t i = 0; i < order.size() && result.size() < limit; ++i)
        if (static_cast<size_t>(order[i]) != start) result.push_back(books[order[i]]);
    return result;
}

vector<Book> LibraryManager::recommendBooksDFS(const string& isbn, size_t limit) const {
    const vector<Book> books = avlTree.toVector();
    size_t start = books.size();
    for (size_t i = 0; i < books.size(); ++i)
        if (books[i].ISBN == isbn) { start = i; break; }
    if (start == books.size() || limit == 0) return vector<Book>();

    BookGraph graph;
    for (size_t i = 0; i < books.size(); ++i) graph.addBook(static_cast<int>(i));
    for (size_t i = 0; i < books.size(); ++i) {
        if (books[i].category.empty()) continue;
        for (size_t j = i + 1; j < books.size(); ++j) {
            if (books[i].category == books[j].category) {
                graph.addEdge(static_cast<int>(i), static_cast<int>(j));
                graph.addEdge(static_cast<int>(j), static_cast<int>(i));
            }
        }
    }
    vector<int> order = graph.depthFirst(static_cast<int>(start), books.size());
    vector<Book> result;
    for (size_t i = 0; i < order.size() && result.size() < limit; ++i)
        if (static_cast<size_t>(order[i]) != start) result.push_back(books[order[i]]);
    return result;
}

void LibraryManager::displayTop10Statistics() const {
    const vector<Book> books = avlTree.toVector();
    const vector<Reader> readers = readerTable.toVector();
    const vector<BorrowRecord> loans = borrowRecords.toVector();
    map<string, size_t> bookCounts;
    map<string, size_t> readerCounts;
    for (size_t i = 0; i < loans.size(); ++i) {
        if (!loans[i].getBookISBN().empty()) ++bookCounts[loans[i].getBookISBN()];
        if (!loans[i].getReaderCMND().empty()) ++readerCounts[loans[i].getReaderCMND()];
    }

    vector<pair<Book, size_t> > bookRanking;
    for (size_t i = 0; i < books.size(); ++i)
        bookRanking.push_back(make_pair(books[i], bookCounts[books[i].ISBN]));
    sort(bookRanking.begin(), bookRanking.end(), [](const pair<Book, size_t>& a, const pair<Book, size_t>& b) {
        if (a.second != b.second) return a.second > b.second;
        if (a.first.title != b.first.title) return a.first.title < b.first.title;
        return a.first.ISBN < b.first.ISBN;
    });

    vector<pair<Reader, size_t> > readerRanking;
    for (size_t i = 0; i < readers.size(); ++i)
        readerRanking.push_back(make_pair(readers[i], readerCounts[readers[i].CMND]));
    sort(readerRanking.begin(), readerRanking.end(), [](const pair<Reader, size_t>& a, const pair<Reader, size_t>& b) {
        if (a.second != b.second) return a.second > b.second;
        if (a.first.fullName != b.first.fullName) return a.first.fullName < b.first.fullName;
        return a.first.CMND < b.first.CMND;
    });

    cout << "\n========== TOP 10 SACH DUOC MUON NHIEU ==========" << endl;
    size_t bookLimit = min(static_cast<size_t>(10), bookRanking.size());
    if (bookLimit == 0) cout << "Chua co sach.\n";
    for (size_t i = 0; i < bookLimit; ++i)
        cout << i + 1 << ". " << bookRanking[i].first.title << " | ISBN: "
             << bookRanking[i].first.ISBN << " | Luot muon: " << bookRanking[i].second << "\n";

    cout << "\n========== TOP 10 DOC GIA MUON NHIEU ==========" << endl;
    size_t readerLimit = min(static_cast<size_t>(10), readerRanking.size());
    if (readerLimit == 0) cout << "Chua co doc gia.\n";
    for (size_t i = 0; i < readerLimit; ++i)
        cout << i + 1 << ". " << readerRanking[i].first.fullName << " | CMND: "
             << readerRanking[i].first.CMND << " | Luot muon: " << readerRanking[i].second << "\n";
}

// ================= GIAO DIỆN CONSOLE MENU =================

// ================= (Tuan 8) TRIE: TIM THEO TIEN TO & SO SANH =================

void LibraryManager::handlePrefixSearch() {
    cout << "\n===== TIM SACH THEO TIEN TO TEN (TRIE - AUTOCOMPLETE) =====\n";
    string prefix = inputString("Nhap tien to ten sach (vd: lap trinh, kinh te): ");
    if (BookTrie::normalize(prefix).empty()) {
        cout << "[!] Tien to khong co ky tu hop le (chu, so, dau cach, - + .).\n";
        return;
    }

    size_t total = 0;
    vector<Book> found;
    double micros = elapsedMicros([&] { found = searchByTitlePrefix(prefix, SUGGESTION_LIMIT, &total); });

    cout << "Co " << total << " sach co ten bat dau bang \"" << prefix << "\" (tim trong "
         << micros << " micro giay)";
    if (total > found.size()) cout << ", hien " << found.size() << " goi y dau";
    cout << ":\n";
    for (size_t i = 0; i < found.size(); ++i) {
        cout << "  " << (i + 1) << ". " << found[i].title << "  [ISBN " << found[i].ISBN << " | "
             << found[i].author << " | " << found[i].category << " | con " << found[i].quantity << "]\n";
    }

    string answer = inputString("In cau truc cay Trie cua tien to nay? (y/n): ", true);
    if (answer == "y" || answer == "Y") titleTrie.printTree(cout, prefix, 60);
}

void LibraryManager::handleTrieBenchmark() {
    cout << "\n===== SO SANH TRIE VA TIM TUAN TU (TIM THEO TIEN TO TEN) =====\n";

    // ---- Phan 1: du lieu that dang co trong chuong trinh ----
    vector<Book> books = avlTree.toVector();
    if (!books.empty()) {
        vector<string> titles;
        vector<string> prefixes;
        for (size_t i = 0; i < books.size(); ++i) {
            titles.push_back(BookTrie::normalize(books[i].title));
            for (size_t len = 1; len <= 5 && len <= titles.back().size(); ++len)
                prefixes.push_back(titles.back().substr(0, len));
        }
        const int REPEAT = 200;   // lap lai de thoi gian du lon de do
        size_t trieCount = 0, scanCount = 0;
        double trieUs = elapsedMicros([&] {
            for (int k = 0; k < REPEAT; ++k)
                for (size_t q = 0; q < prefixes.size(); ++q) {
                    trieCount += titleTrie.countPrefix(prefixes[q]);
                    titleTrie.searchPrefix(prefixes[q], SUGGESTION_LIMIT);
                }
        });
        double scanUs = elapsedMicros([&] {
            for (int k = 0; k < REPEAT; ++k)
                for (size_t q = 0; q < prefixes.size(); ++q)
                    for (size_t i = 0; i < titles.size(); ++i)
                        if (startsWith(titles[i], prefixes[q])) ++scanCount;
        });
        double queries = static_cast<double>(REPEAT) * prefixes.size();
        cout << "1) Du lieu hien co: " << books.size() << " sach, " << prefixes.size()
             << " tien to (dai 1-5 ky tu), moi tien to tim " << REPEAT << " lan\n"
             << "   Trie     : " << trieUs / queries << " micro giay / lan tim\n"
             << "   Tuan tu  : " << scanUs / queries << " micro giay / lan tim\n"
             << "   Ket qua 2 cach " << (trieCount == scanCount ? "KHOP NHAU" : "KHAC NHAU (loi!)") << "\n"
             << "   (Voi vai chuc sach, tim tuan tu co the nhanh hon vi Trie ton them buoc lay goi y;\n"
             << "    loi the cua Trie chi ro khi so sach lon - xem phan 2.)\n";
    }

    // ---- Phan 2: du lieu gia lap nhieu kich co ----
    const size_t SIZES[] = {1000, 10000, 100000};
    const size_t QUERIES = 500;
    cout << "\n2) Du lieu gia lap (" << QUERIES << " tien to dai 2-6 ky tu moi co), thoi gian = micro giay / lan tim\n"
         << "   Autocomplete = dem so ket qua + lay " << SUGGESTION_LIMIT << " goi y; Lay het = lay moi ket qua khop\n\n";
    cout << "   " << setw(8) << "So sach" << setw(10) << "KQ TB" << " |" << setw(10) << "Trie" << setw(10)
         << "Tuan tu" << " |" << setw(10) << "Trie" << setw(10) << "Tuan tu" << " |" << setw(9) << "So nut"
         << setw(9) << "Bo nho" << "\n"
         << "   " << setw(18) << "" << " |    Autocomplete    |      Lay het       |\n"
         << "   " << string(78, '-') << "\n";

    for (size_t s = 0; s < sizeof(SIZES) / sizeof(SIZES[0]); ++s) {
        TrieBenchRow r = measureTrie(SIZES[s], QUERIES);
        cout << fixed << setprecision(1) << "   " << setw(8) << r.n << setw(10) << r.avgMatches << " |"
             << setw(10) << r.trieSuggest << setw(10) << r.scanSuggest << " |" << setw(10) << r.trieCollect
             << setw(10) << r.scanCollect << " |" << setw(9) << r.nodes << setw(6) << r.memoryMB << " MB"
             << (r.consistent ? "" : "  (KET QUA KHAC NHAU!)") << "\n";
        cout.unsetf(ios::fixed);
        cout << setprecision(6);
    }
    cout << "\nKQ TB = so sach khop trung binh moi lan tim. Autocomplete: Trie gan nhu khong doi khi so sach tang,\n"
         << "tuan tu tang theo so sach. Lay het hang nghin ket qua: Trie co the cham hon vi nut nam rai rac trong bo nho.\n";
}

// ================= (Tuan 9) BANG SO SANH HIEU NANG CAC CTDL =================

void LibraryManager::handlePerformanceReport() {
    cout << "\n================ BANG SO SANH HIEU NANG CAC CTDL (TUAN 9) ================\n"
         << "Du lieu gia lap, sinh co dinh (lan nao chay cung ra cung du lieu).\n"
         << "Thoi gian = micro giay (us) trung binh cho 1 thao tac. Dang do, vui long cho 10-30 giay...\n";
    cout << fixed << setprecision(2);

    // ---------- A) AVL vs BST ----------
    cout << "\nA) CAY AVL vs CAY BST - them va tim sach theo khoa\n"
         << "   " << left << setw(12) << "Thu tu them" << right << setw(9) << "So sach" << setw(9) << "Cao AVL"
         << setw(10) << "Them AVL" << setw(10) << "Them BST" << setw(10) << "Tim AVL" << setw(10) << "Tim BST"
         << setw(12) << "BST/AVL tim" << "\n   " << string(82, '-') << "\n";
    const size_t TREE_SIZES[] = {1000, 2000, 5000};   // du lieu tang dan lam BST suy bien: de qua lon se tran stack
    for (int sortedInput = 0; sortedInput <= 1; ++sortedInput) {
        for (size_t k = 0; k < sizeof(TREE_SIZES) / sizeof(TREE_SIZES[0]); ++k) {
            TreeBenchRow r = measureTrees(TREE_SIZES[k], sortedInput == 1);
            cout << "   " << left << setw(12) << (r.sortedInput ? "Tang dan" : "Ngau nhien") << right
                 << setw(9) << r.n << setw(9) << r.avlHeight << setw(10) << r.avlInsert << setw(10)
                 << r.bstInsert << setw(10) << r.avlSearch << setw(10) << r.bstSearch << setw(11)
                 << r.bstSearch / r.avlSearch << "x" << (r.allFound ? "" : "  (THIEU KET QUA!)") << "\n";
        }
    }
    cout << "   -> Du lieu ngau nhien: 2 cay tuong duong. Du lieu tang dan: BST suy bien thanh danh sach\n"
         << "      (cao = n, tim O(n)), AVL tu can bang nen van cao ~log2(n), tim O(log n).\n";

    // ---------- B) Hash Table vs tim tuan tu ----------
    cout << "\nB) HASH TABLE vs TIM TUAN TU - tim doc gia theo CMND (80% co, 20% khong co)\n"
         << "   " << setw(10) << "So doc gia" << setw(10) << "So bucket" << setw(11) << "He so tai"
         << setw(12) << "Hash" << setw(12) << "Tuan tu" << setw(12) << "Nhanh hon" << "\n   "
         << string(67, '-') << "\n";
    const size_t HASH_SIZES[] = {1000, 10000, 100000};
    const size_t HASH_QUERIES = 500;
    for (size_t k = 0; k < sizeof(HASH_SIZES) / sizeof(HASH_SIZES[0]); ++k) {
        size_t n = HASH_SIZES[k];
        size_t bucketOptions[] = {readerTable.bucketCount(), nextPrime(n)};   // hien tai va du lon
        for (int v = 0; v < 2; ++v) {
            HashBenchRow r = measureHash(n, bucketOptions[v], HASH_QUERIES);
            cout << "   " << setw(10) << r.n << setw(10) << r.buckets << setw(11)
                 << static_cast<double>(r.n) / r.buckets << setw(12) << r.hashSearch << setw(12) << r.scanSearch
                 << setw(11) << r.scanSearch / r.hashSearch << "x" << (r.consistent ? "" : "  (KHAC KET QUA!)")
                 << "\n";
        }
    }
    cout << "   -> Hash tim O(1 + he so tai). Chuong trinh dang dung " << readerTable.bucketCount()
         << " bucket co dinh: khi doc gia\n"
         << "      tang, moi bucket dai ra va Hash cham dan. Tang so bucket theo so doc gia (rehash) giu Hash ~O(1).\n";

    // ---------- C) Trie vs tim tuan tu ----------
    cout << "\nC) TRIE vs TIM TUAN TU - goi y sach theo tien to ten (dem + " << SUGGESTION_LIMIT << " goi y)\n"
         << "   " << setw(8) << "So sach" << setw(10) << "KQ TB" << setw(12) << "Trie" << setw(12) << "Tuan tu"
         << setw(12) << "Nhanh hon" << setw(10) << "Bo nho" << "\n   " << string(64, '-') << "\n";
    const size_t TRIE_SIZES[] = {1000, 10000, 100000};
    for (size_t k = 0; k < sizeof(TRIE_SIZES) / sizeof(TRIE_SIZES[0]); ++k) {
        TrieBenchRow r = measureTrie(TRIE_SIZES[k], 500);
        cout << "   " << setw(8) << r.n << setw(10) << r.avgMatches << setw(12) << r.trieSuggest << setw(12)
             << r.scanSuggest << setw(11) << r.scanSuggest / r.trieSuggest << "x" << setw(7) << r.memoryMB
             << " MB" << (r.consistent ? "" : "  (KHAC KET QUA!)") << "\n";
    }
    cout << "   -> Trie tim theo tien to O(m) (m = do dai tien to), gan nhu khong doi khi so sach tang;\n"
         << "      doi lai ton bo nho (40 con tro moi nut). Chi tiet hon: menu 18.\n";

    cout.unsetf(ios::fixed);
    cout << setprecision(6) << "\n==========================================================================\n";
}

void LibraryManager::showMenu() const {
    cout << "\n========== QUAN LY SACH ==========\n";
    cout << "1. Them sach\n";
    cout << "2. Cap nhat thong tin sach\n";
    cout << "3. Xoa sach theo ISBN\n";
    cout << "4. Tim kiem sach theo ISBN\n";
    cout << "5. Hien thi sach theo ISBN (AVL)\n";
    cout << "6. Hien thi sach theo ten (BST)\n";
    cout << "7. Kiem tra tinh can bang AVL\n";
    cout << "8. Khoi phuc du lieu\n";
    cout << "9. Quan li doc gia\n";
    cout << "10. Xem lich su giao dich\n";
    cout << "11. Xem danh sach phieu muon\n";
    cout << "12. Lap phieu muon\n";
    cout << "13. Tra sach\n";
    cout << "14. Goi y sach cung the loai (BFS)\n";
    cout << "15. Goi y sach cung the loai (DFS)\n";
    cout << "16. Thong ke top 10 sach/doc gia\n";
    cout << "17. Tim sach theo tien to ten (Trie - autocomplete)\n";
    cout << "18. So sanh Trie va tim tuan tu\n";
    cout << "19. Bang so sanh hieu nang cac CTDL (AVL/BST, Hash, Trie)\n";
    cout << "0. Thoat\n";
    cout << "==================================\n";
    cout << "Nhap lua chon: ";
}

string LibraryManager::inputString(const string& prompt, bool allowEmpty) {
    string result;
    while (true) {
        cout << prompt;
        getline(cin, result);

        size_t start = result.find_first_not_of(" \t\r\n");
        size_t end = result.find_last_not_of(" \t\r\n");
        if (start == string::npos) {
            result = "";
        } else {
            result = result.substr(start, end - start + 1);
        }

        if (allowEmpty || !result.empty()) {
            return result;
        }
        cout << "[!] Du lieu khong duoc de trong, vui long nhap lai.\n";
    }
}

int LibraryManager::inputInt(const string& prompt, int minVal, int maxVal) {
    int value;
    string line;
    while (true) {
        cout << prompt;
        if (!getline(cin, line)) {
            cin.clear();
            continue;
        }

        stringstream ss(line);
        if ((ss >> value) && (ss >> ws).eof()) {
            if (value >= minVal && value <= maxVal) {
                return value;
            }
            cout << "[!] Gia tri phai nam trong khoang [" << minVal << " .. " << maxVal << "]. Vui long nhap lai.\n";
        } else {
            cout << "[!] Dinh dang so khong hop le, vui long nhap lai.\n";
        }
    }
}

void LibraryManager::handleAddBook() {
    cout << "\n--- THEM SACH MOI ---\n";
    string isbn = inputString("Nhap ISBN: ");

    if (searchByISBN(isbn)) {
        cout << "[!] Loi: Ma ISBN [" << isbn << "] da ton tai trong he thong!\n";
        return;
    }

    string title = inputString("Nhap ten sach: ");
    string author = inputString("Nhap tac gia: ");
    string category = inputString("Nhap the loai: ");
    int year = inputInt("Nhap nam xuat ban (1000 - 2027): ", 1000, 2027);
    int qty = inputInt("Nhap so luong (>= 0): ", 0, 1000000);

    Book newBook(isbn, title, author, category, year, qty);
    string errorMsg;
    if (addBook(newBook, errorMsg)) {
        cout << "[+] Them sach thanh cong!\n";
    } else {
        cout << "[!] Them sach that bai: " << errorMsg << "\n";
    }
}

void LibraryManager::handleUpdateBook() {
    cout << "\n--- CAP NHAT THONG TIN SACH ---\n";
    string isbn = inputString("Nhap ma ISBN cua sach can cap nhat: ");
    Book* existing = searchByISBN(isbn);
    if (!existing) {
        cout << "[!] Khong tim thay sach voi ISBN: " << isbn << "\n";
        return;
    }

    cout << "\nThong tin hien tai cua sach:\n";
    existing->printDetails();

    cout << "\nNhap thong tin moi:\n";
    string newTitle = inputString("Ten sach moi: ", true);
    if (newTitle.empty()) newTitle = existing->title;

    string newAuthor = inputString("Tac gia moi: ", true);
    if (newAuthor.empty()) newAuthor = existing->author;

    string newCategory = inputString("The loai moi: ", true);
    if (newCategory.empty()) newCategory = existing->category;

    cout << "Nam xuat ban hien tai: " << existing->publicationYear << "\n";
    string yearStr = inputString("Nam xuat ban moi: ", true);
    int newYear = existing->publicationYear;
    if (!yearStr.empty()) {
        try {
            int y = stoi(yearStr);
            if (y >= 1000 && y <= 2027) newYear = y;
            else cout << "[!] Nam khong hop le, giu nguyen gia tri cu.\n";
        } catch (...) {
            cout << "[!] Dinh dang so khong hop le, giu nguyen gia tri cu.\n";
        }
    }

    cout << "So luong hien tai: " << existing->quantity << "\n";
    string qtyStr = inputString("So luong moi: ", true);
    int newQty = existing->quantity;
    if (!qtyStr.empty()) {
        try {
            int q = stoi(qtyStr);
            if (q >= 0) newQty = q;
            else cout << "[!] So luong phai >= 0, giu nguyen gia tri cu.\n";
        } catch (...) {
            cout << "[!] Dinh dang so khong hop le, giu nguyen gia tri cu.\n";
        }
    }

    Book updated(isbn, newTitle, newAuthor, newCategory, newYear, newQty);
    string errorMsg;
    if (updateBook(isbn, updated, errorMsg)) {
        cout << "[+] Cap nhat thong tin sach thanh cong!\n";
    } else {
        cout << "[!] Cap nhat that bai: " << errorMsg << "\n";
    }
}

void LibraryManager::handleRemoveBook() {
    cout << "\n--- XOA SACH THEO ISBN ---\n";
    string isbn = inputString("Nhap ma ISBN can xoa: ");
    Book* found = searchByISBN(isbn);
    if (!found) {
        cout << "[!] Khong tim thay sach voi ISBN: " << isbn << "\n";
        return;
    }

    cout << "Thong tin sach can xoa:\n";
    found->printDetails();
    string confirm = inputString("Ban co chac chan muon xoa sach nay? (y/n): ");
    if (confirm == "y" || confirm == "Y") {
        string errorMsg;
        if (removeBook(isbn, errorMsg)) {
            cout << "[+] Xoa sach thanh cong khoi ca AVL va BST!\n";
        } else {
            cout << "[!] Xoa that bai: " << errorMsg << "\n";
        }
    } else {
        cout << "[-] Da huy thao tac xoa.\n";
    }
}

void LibraryManager::handleSearchByISBN() {
    cout << "\n--- TIM KIEM SACH THEO ISBN ---\n";
    string isbn = inputString("Nhap ma ISBN can tim: ");
    Book* found = searchByISBN(isbn);
    if (found) {
        cout << "[+] Tim thay sach trong cay AVL:\n";
        found->printDetails();
    } else {
        cout << "[!] Khong tim thay sach nao co ma ISBN: " << isbn << "\n";
    }
}

void LibraryManager::handleDisplayByISBN() {
    cout << "\n--- DANH SACH SACH THEO MA ISBN (DUYET AVL IN-ORDER) ---\n";
    displayBooksByISBN();
}

void LibraryManager::handleDisplayByTitle() {
    cout << "\n--- DANH MUC SACH THEO TEN (DUYET BST IN-ORDER) ---\n";
    displayBooksByTitle();
}

void LibraryManager::handleCheckAVLBalance() {
    cout << "\n--- KIEM TRA TINH CAN BANG CAY AVL ---\n";
    int height = 0;
    bool balanced = false;
    checkAVLBalance(height, balanced);

    cout << "Chieu cao cay AVL : " << height << "\n";
    cout << "He so can bang goc: " << avlTree.getBalance() << "\n";
    cout << "So luong nut      : " << avlTree.getSize() << "\n";
    if (balanced) {
        cout << "[OK] Cay AVL dang CAN BANG hoan hao (moi nut co |BF| <= 1).\n";
    } else {
        cout << "[CANH BAO] Cay AVL KHONG can bang!\n";
    }
}

void LibraryManager::handleReaderMenu() {
    int choice = -1;
    while (choice != 0) {
        cout << "\n========== QUAN LY DOC GIA ==========" << endl
             << "1. Them doc gia\n2. Tim doc gia theo CMND\n3. Hien thi danh sach\n"
             << "4. Cap nhat doc gia\n5. Xoa doc gia\n6. Tim kiem\n0. Quay lai\n";
        choice = inputInt("Nhap lua chon: ", 0, 6);
        if (choice == 1) {
            Reader reader;
            reader.CMND = inputString("CMND: ");
            reader.fullName = inputString("Ho ten: ");
            reader.email = inputString("Email (co the de trong): ", true);
            reader.phone = inputString("Dien thoai (co the de trong): ", true);
            reader.cardType = inputString("Loai the (co the de trong): ", true);
            cout << (addReader(reader) ? "[+] Them doc gia thanh cong.\n" : "[!] Ma CMND bi trung hoac thong tin khong hop le.\n");
        } else if (choice == 2) {
            string cmnd = inputString("Nhap CMND can tim: ");
            const Reader* reader = searchReader(cmnd);
            if (reader) cout << reader->CMND << " | " << reader->fullName << " | " << reader->email << " | " << reader->phone << " | " << reader->cardType << "\n";
            else cout << "Khong tim thay doc gia.\n";
        } else if (choice == 3) {
            displayReaders();
        } else if (choice == 4) {
            string cmnd = inputString("CMND doc gia can cap nhat: ");
            const Reader* existing = searchReader(cmnd);
            if (!existing) { cout << "Khong tim thay doc gia.\n"; continue; }
            Reader reader = *existing;
            string value = inputString("Ho ten moi (Enter giu nguyen): ", true); if (!value.empty()) reader.fullName = value;
            value = inputString("Email moi (Enter giu nguyen): ", true); if (!value.empty()) reader.email = value;
            value = inputString("Dien thoai moi (Enter giu nguyen): ", true); if (!value.empty()) reader.phone = value;
            value = inputString("Loai the moi (Enter giu nguyen): ", true); if (!value.empty()) reader.cardType = value;
            cout << (updateReader(reader) ? "[+] Cap nhat thanh cong.\n" : "[!] Cap nhat that bai.\n");
        } else if (choice == 5) {
            string cmnd = inputString("CMND doc gia can xoa: ");
            bool hasActiveLoan = false;
            vector<BorrowRecord> loans = borrowRecords.toVector();
            for (size_t i = 0; i < loans.size(); ++i)
                if (!loans[i].isReturned() && loans[i].getReaderCMND() == cmnd) hasActiveLoan = true;
            if (hasActiveLoan) cout << "Khong the xoa doc gia dang co phieu muon chua tra.\n";
            else cout << (removeReader(cmnd) ? "[+] Da xoa doc gia.\n" : "Khong tim thay doc gia.\n");
        } else if (choice == 6) {
            compareReaderSearch(inputString("Nhap CMND can tim/so sanh: "));
        }
    }
}

void LibraryManager::displayBorrowRecords(bool activeOnly) const {
    vector<BorrowRecord> records = borrowRecords.toVector();
    bool shown = false;
    cout << "\n========== PHIEU MUON - TRA ==========\n";
    for (size_t i = 0; i < records.size(); ++i) {
        if (activeOnly && records[i].isReturned()) continue;
        shown = true;
        cout << "Ma phieu: " << records[i].getBorrowId()
             << " | ISBN: " << records[i].getBookISBN()
             << " | CMND: " << records[i].getReaderCMND()
             << " | Ngay muon: " << records[i].getBorrowDate()
             << " | Han tra: " << records[i].getDueDate();
        if (records[i].isReturned()) {
            cout << " | Da tra: " << records[i].getReturnDate()
                 << " | Tien phat: " << records[i].getFineAmount() << " VND";
        } else {
            cout << " | Dang muon";
        }
        cout << "\n";
    }
    if (!shown) cout << (activeOnly ? "Khong co phieu muon dang mo.\n" : "Chua co phieu muon nao.\n");
}

void LibraryManager::handleBorrowBook() {
    cout << "\n========== LAP PHIEU MUON SACH ==========\n";
    cout << "Sach trong thu vien (chi muon duoc sach con ton):\n";
    displayBooksByISBN();
    cout << "Doc gia da dang ky:\n";
    displayReaders();

    int borrowId = inputInt("Ma phieu muon: ", 1, 2147483647);
    string isbn = inputString("ISBN sach muon: ");
    string cmnd = inputString("CMND doc gia: ");
    string borrowDate = inputString("Ngay muon (YYYY-MM-DD): ");
    string dueDate = inputString("Han tra (YYYY-MM-DD): ");
    string errorMsg;
    if (borrowBook(borrowId, isbn, cmnd, borrowDate, dueDate, errorMsg)) {
        cout << "[+] Lap phieu muon thanh cong va da luu vao borrows.dat.\n";
        displayBorrowRecords(true);
    } else {
        cout << "[!] Khong lap duoc phieu: " << errorMsg << "\n";
    }
}

void LibraryManager::handleReturnBook() {
    cout << "\n========== TRA SACH ==========\n";
    displayBorrowRecords(true);
    int borrowId = inputInt("Nhap ma phieu can tra (0 de huy): ", 0, 2147483647);
    if (borrowId == 0) return;
    string returnDate = inputString("Ngay tra (YYYY-MM-DD, Enter = hom nay): ", true);
    if (returnDate.empty()) returnDate = todayString();
    long long fineAmount = 0;
    string errorMsg;
    if (!returnBook(borrowId, returnDate, fineAmount, errorMsg)) {
        cout << "[!] Khong tra duoc sach: " << errorMsg << "\n";
        return;
    }
    cout << "[+] Tra sach thanh cong.\n";
    if (fineAmount > 0)
        cout << "Qua han " << fineAmount / 1000 << " ngay - tien phat: "
             << fineAmount << " VND (1.000 VND/ngay).\n";
    else cout << "Khong phat sinh tien phat.\n";
}

void LibraryManager::handleBookRecommendations(bool useDFS) {
    cout << "\n========== GOI Y SACH CUNG THE LOAI ==========" << endl;
    displayBooksByISBN();
    string isbn = inputString("Nhap ISBN sach ban quan tam: ");
    const Book* source = searchByISBN(isbn);
    if (!source) {
        cout << "Khong tim thay sach theo ISBN.\n";
        return;
    }
    vector<Book> suggestions = useDFS ? recommendBooksDFS(isbn, 10) : recommendBooksBFS(isbn, 10);
    cout << "Sach goc: " << source->title << " | The loai: " << source->category << "\n";
    cout << (useDFS ? "Goi y theo DFS:\n" : "Goi y theo BFS:\n");
    if (suggestions.empty()) {
        cout << "Chua co sach nao cung the loai de goi y.\n";
        return;
    }
    Book::printTableHeader();
    for (size_t i = 0; i < suggestions.size(); ++i) suggestions[i].printTableRow();
    cout << "So sach goi y: " << suggestions.size() << "\n";
}

void LibraryManager::run() {
    int choice = -1;
    while (choice != 0) {
        showMenu();
        choice = inputInt("", 0, 19);

        switch (choice) {
            case 1:
                handleAddBook();
                break;
            case 2:
                handleUpdateBook();
                break;
            case 3:
                handleRemoveBook();
                break;
            case 4:
                handleSearchByISBN();
                break;
            case 5:
                handleDisplayByISBN();
                break;
            case 6:
                handleDisplayByTitle();
                break;
            case 7:
                handleCheckAVLBalance();
                break;
            case 8:
                if (restorePreviousData()) cout << "[+] Da khoi phuc du lieu.\n";
                else cout << "[!] Chua co ban sao .bak de khoi phuc.\n";
                break;
            case 9:
                handleReaderMenu();
                break;
            case 10: {
                const vector<Transaction>& history = transactionHistory.getTransactions();
                if (history.empty()) cout << "Chua co giao dich nao.\n";
                for (size_t i = 0; i < history.size(); ++i)
                    cout << history[i].id << " | " << history[i].timestamp << " | "
                         << history[i].type << " | " << history[i].description << "\n";
                break;
            }
            case 11: {
                displayBorrowRecords(false);
                break;
            }
            case 12:
                handleBorrowBook();
                break;
            case 13:
                handleReturnBook();
                break;
            case 14:
                handleBookRecommendations(false);
                break;
            case 15:
                handleBookRecommendations(true);
                break;
            case 16:
                displayTop10Statistics();
                break;
            case 17:
                handlePrefixSearch();
                break;
            case 18:
                handleTrieBenchmark();
                break;
            case 19:
                handlePerformanceReport();
                break;
            case 0:
                cout << "\nCam on ban da su dung chuong trinh Quan ly Thu vien. Tam biet!\n";
                break;
            default:
                cout << "[!] Lua chon khong hop le. Vui long chon lai!\n";
                break;
        }
    }
}
