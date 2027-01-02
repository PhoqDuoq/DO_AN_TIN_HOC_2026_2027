// SampleData.cpp - Sinh du lieu mau co dinh (lan nao chay cung ra cung ket qua).
#include "SampleData.h"

#include <cstdio>
#include <string>

#include "Config.h"
#include "StringUtils.h"

namespace {

const int CATEGORY_COUNT      = 5;
const int BOOKS_PER_CATEGORY  = 10;
const int READER_COUNT        = 20;
const int LOAN_COUNT          = 30;   // tong so phieu muon mau
const int FIRST_READER_NUMBER = 1001;

const char* const CATEGORIES[CATEGORY_COUNT] = {"CNTT", "Van hoc", "Kinh te", "Khoa hoc", "Ngoai ngu"};

const char* const TITLES[CATEGORY_COUNT][BOOKS_PER_CATEGORY] = {
    {"Lap trinh C++", "Cau truc du lieu", "Giai thuat", "Mang may tinh", "He dieu hanh",
     "Co so du lieu", "Lap trinh Python", "Tri tue nhan tao", "An toan thong tin", "Cong nghe phan mem"},
    {"De men phieu luu ky", "So do", "Tat den", "Chi Pheo", "Truyen Kieu",
     "Nhat ky trong tu", "Lao Hac", "Vo chong A Phu", "Rung xa nu", "Mat biec"},
    {"Kinh te vi mo", "Kinh te vi mo nang cao", "Marketing can ban", "Quan tri hoc", "Tai chinh doanh nghiep",
     "Ke toan dai cuong", "Kinh te luong", "Thuong mai dien tu", "Quan tri nhan su", "Khoi nghiep"},
    {"Vat ly dai cuong", "Hoa hoc huu co", "Sinh hoc te bao", "Thien van hoc", "Toan roi rac",
     "Giai tich 1", "Dai so tuyen tinh", "Xac suat thong ke", "Vat ly luong tu", "Lich su khoa hoc"},
    {"Tieng Anh co ban", "Ngu phap tieng Anh", "IELTS Reading", "TOEIC 900", "Tieng Nhat N5",
     "Tieng Han so cap", "Tieng Trung giao tiep", "Tieng Phap co ban", "Tu vung tieng Anh", "Viet luan tieng Anh"}};

const char* const AUTHORS[] = {"Nguyen Van An", "Tran Thi Binh", "Le Hoang Cuong", "Pham Minh Duc",
                               "Vo Thi Em", "Hoang Gia Huy", "Dang Thu Ha", "Bui Quoc Khanh"};
const int AUTHOR_COUNT = sizeof(AUTHORS) / sizeof(AUTHORS[0]);

const char* const LAST_NAMES[]  = {"Nguyen", "Tran", "Le", "Pham", "Huynh"};
const char* const FIRST_NAMES[] = {"Minh Anh", "Gia Bao", "Thanh Tam", "Ngoc Lan"};

std::string sampleIsbn(int category, int index) {
    char buf[32];
    std::snprintf(buf, sizeof(buf), "978-604-%02d%03d", category + 1, index + 1);
    return buf;
}

std::string sampleCmnd(int index) {
    char buf[32];
    std::snprintf(buf, sizeof(buf), "0792040%05d", FIRST_READER_NUMBER + index);
    return buf;
}

void addSampleBooks(Library& lib) {
    for (int c = 0; c < CATEGORY_COUNT; ++c) {
        for (int i = 0; i < BOOKS_PER_CATEGORY; ++i) {
            int n = c * BOOKS_PER_CATEGORY + i;
            Book b = makeEmpty<Book>();
            copyField(b.isbn, ISBN_LEN, sampleIsbn(c, i));
            copyField(b.title, TEXT_LEN, TITLES[c][i]);
            copyField(b.author, TEXT_LEN, AUTHORS[n % AUTHOR_COUNT]);
            copyField(b.category, TEXT_LEN, CATEGORIES[c]);
            b.publishYear = 2010 + n % 16;
            b.quantity    = 3 + i % 3;   // 3-5 cuon, du cho 30 phieu muon mau
            b.available   = b.quantity;
            lib.addBook(b);
        }
    }
}

void addSampleReaders(Library& lib) {
    for (int i = 0; i < READER_COUNT; ++i) {
        char email[TEXT_LEN], phone[32];
        std::snprintf(email, sizeof(email), "docgia%02d@gmail.com", i + 1);
        std::snprintf(phone, sizeof(phone), "09%08d", 12345600 + i);

        Reader r = makeEmpty<Reader>();
        copyField(r.cmnd, CMND_LEN, sampleCmnd(i));
        copyField(r.fullName, TEXT_LEN, std::string(LAST_NAMES[i % 5]) + " " + FIRST_NAMES[i % 4]);
        copyField(r.email, TEXT_LEN, email);
        copyField(r.phone, PHONE_LEN, phone);
        r.cardType = i % 3;
        lib.addReader(r);
    }
}

// 30 phieu muon, ngay muon cach nhau 2 ngay tu 01/10/2026.
// 20 phieu dau da tra (5 phieu tra tre -> co tien phat), 10 phieu sau con dang muon,
// trong do vai phieu da qua han tinh tu thang 12/2026 -> co du lieu demo "phieu qua han".
void addSampleLoans(Library& lib) {
    const Date firstDay = {1, 10, 2026};
    const int RETURNED_LOANS = 20;
    for (int i = 0; i < LOAN_COUNT; ++i) {
        std::string loanId;
        Date borrowDate = addDays(firstDay, i * 2);
        LoanError error = lib.borrowBook(sampleCmnd((i * 7) % READER_COUNT),
                                         sampleIsbn(i % CATEGORY_COUNT, (i * 3) % BOOKS_PER_CATEGORY),
                                         borrowDate, loanId);
        if (error != LoanError::None || i >= RETURNED_LOANS) continue;

        const LoanSlip* slip = lib.findLoan(loanId);
        bool late = i % 4 == 0;
        Date returnDate = late ? addDays(slip->dueDate, 3) : addDays(borrowDate, 7);
        long fine = 0;
        lib.returnBook(loanId, returnDate, fine);
    }
}

}  // namespace

void generateSampleData(Library& lib) {
    lib.clear();
    addSampleBooks(lib);
    addSampleReaders(lib);
    addSampleLoans(lib);
}
