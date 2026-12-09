// FileIO.cpp
#include "FileIO.h"
#include <ctime>
#include <cstdio>

const char* fileResultToString(FileResult r) {
    switch (r) {
        case FILE_OK:         return "OK";
        case FILE_NOT_FOUND:  return "Chua co file (lan chay dau tien)";
        case FILE_BAD_FORMAT: return "File sai dinh dang hoac bi hong";
        case FILE_READ_ERROR: return "Loi khi doc file";
        case FILE_WRITE_ERROR:return "Loi khi ghi file";
    }
    return "Loi khong xac dinh";
}

bool appendLog(const std::string& path, const std::string& message) {
    std::ofstream out(path, std::ios::app);
    if (!out) return false;
    std::time_t t = std::time(nullptr);
    char buf[32];
    std::strftime(buf, sizeof(buf), "%Y-%m-%d %H:%M:%S", std::localtime(&t));
    out << "[" << buf << "] " << message << "\n";
    return (bool)out;
}

bool backupFile(const std::string& srcPath, const std::string& backupDir) {
    std::ifstream in(srcPath, std::ios::binary);
    if (!in) return false;

    // Lay ten file (bo duong dan) va tach phan mo rong
    size_t slash = srcPath.find_last_of("/\\");
    std::string name = (slash == std::string::npos) ? srcPath : srcPath.substr(slash + 1);
    size_t dot = name.find_last_of('.');
    std::string stem = (dot == std::string::npos) ? name : name.substr(0, dot);
    std::string ext  = (dot == std::string::npos) ? "" : name.substr(dot);

    std::time_t t = std::time(nullptr);
    char date[16];
    std::strftime(date, sizeof(date), "%Y-%m-%d", std::localtime(&t));

    std::string dst = backupDir + "/" + stem + "_" + date + ext;
    std::ofstream out(dst, std::ios::binary | std::ios::trunc);
    if (!out) return false;   // thu muc backup chua ton tai
    out << in.rdbuf();
    return (bool)out;
}
