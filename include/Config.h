// Config.h - Cac hang so cau hinh dung chung cho toan chuong trinh.
#ifndef CONFIG_H
#define CONFIG_H

namespace Config {

const char* const DATA_DIR    = "data";   // thu muc chua file du lieu
const char* const BACKUP_DIR  = "backup"; // thu muc con trong DATA_DIR
const char* const LOG_FILE    = "log.txt";

const int DEFAULT_LOAN_DAYS = 14;         // so ngay muon mac dinh

}  // namespace Config

#endif
