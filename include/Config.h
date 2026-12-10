// Config.h - Cac hang so cau hinh dung chung cho toan chuong trinh.
#ifndef CONFIG_H
#define CONFIG_H

#include "Models.h"

namespace Config {

const char* const DATA_DIR    = "data";   // thu muc chua file du lieu
const char* const BACKUP_DIR  = "backup"; // thu muc con trong DATA_DIR
const char* const LOG_FILE    = "log.txt";

// ----- Quy dinh muon sach (sua cho khop voi SRS) -----
const long FINE_PER_DAY = 5000;    // tien phat moi ngay qua han (VND)
const long FINE_MAX     = 200000;  // tran tien phat cho 1 phieu (VND)

}  // namespace Config

// Quy dinh theo loai the doc gia
struct CardPolicy {
    int maxBooks;   // so sach duoc muon cung luc
    int loanDays;   // so ngay duoc muon
};

inline CardPolicy cardPolicy(int cardType) {
    switch (cardType) {
        case CARD_STUDENT: return {3, 14};
        case CARD_VIP:     return {10, 30};
        default:           return {5, 21};   // CARD_NORMAL
    }
}

#endif
