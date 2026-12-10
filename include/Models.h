// Models.h - Cac struct du lieu.
// LUU Y: de ghi file nhi phan bang write/read truc tiep, struct KHONG duoc
// chua std::string, con tro hay vector -> dung mang char co dinh.
// Neu struct Book/Reader cua ban (tuan 2) dang dung std::string thi doi sang char[].
#ifndef MODELS_H
#define MODELS_H

#include "Date.h"

const int ISBN_LEN   = 20;
const int TEXT_LEN   = 100;
const int CMND_LEN   = 16;
const int PHONE_LEN  = 16;
const int LOANID_LEN = 16;

struct Book {
    char isbn[ISBN_LEN];
    char title[TEXT_LEN];
    char author[TEXT_LEN];
    char category[TEXT_LEN];
    int  publishYear;
    int  quantity;      // tong so cuon thu vien co
    int  available;     // so cuon con trong kho (chua cho muon)
    int  borrowCount;   // so luot da muon (dung cho thong ke top 10 tuan 7)
};

// Loai the: quyet dinh so sach toi da va so ngay muon
enum CardType { CARD_NORMAL = 0, CARD_STUDENT = 1, CARD_VIP = 2 };

struct Reader {
    char cmnd[CMND_LEN];
    char fullName[TEXT_LEN];
    char email[TEXT_LEN];
    char phone[PHONE_LEN];
    int  cardType;        // CardType
    int  currentLoans;    // so sach dang muon
    int  totalLoans;      // tong luot muon (top 10 doc gia)
};

enum LoanStatus { LOAN_BORROWING = 0, LOAN_RETURNED = 1 };

// Phieu muon - luu trong Danh sach lien ket don
struct LoanSlip {
    char loanId[LOANID_LEN];   // VD: PM00001
    char cmnd[CMND_LEN];
    char isbn[ISBN_LEN];
    Date borrowDate;
    Date dueDate;
    Date returnDate;           // chi co nghia khi status = LOAN_RETURNED
    int  status;               // LoanStatus
    long fine;                 // tien phat (VND)
};

enum TransType { TRANS_BORROW = 0, TRANS_RETURN = 1 };

// Giao dich - luu trong Danh sach dac (mang dong)
struct Transaction {
    char loanId[LOANID_LEN];
    char cmnd[CMND_LEN];
    char isbn[ISBN_LEN];
    Date date;
    int  type;                 // TransType
    long fine;
};

#endif
