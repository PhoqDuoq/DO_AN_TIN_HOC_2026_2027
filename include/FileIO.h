// FileIO.h - Doc/ghi file nhi phan (.dat) va ghi log van ban (.txt)
//
// Dinh dang file .dat:
//   [magic: 4 byte][version: 4 byte][count: 4 byte][record 1][record 2]...
// magic giup phat hien file sai loai / file hong.
#ifndef FILE_IO_H
#define FILE_IO_H

#include <fstream>
#include <string>
#include <cstdint>
#include <cstdio>
#include "DynamicArray.h"

const uint32_t FILE_MAGIC   = 0x4C494252;  // "LIBR"
const uint32_t FILE_VERSION = 1;

enum FileResult {
    FILE_OK = 0,
    FILE_NOT_FOUND,     // chua co file (lan chay dau tien) -> khong phai loi nghiem trong
    FILE_BAD_FORMAT,    // sai magic / version / kich thuoc record
    FILE_READ_ERROR,
    FILE_WRITE_ERROR
};

const char* fileResultToString(FileResult r);

// Ghi toan bo mang ra file nhi phan.
// Ghi ra file tam truoc roi moi doi ten -> neu mat dien giua chung file cu khong bi hong.
template <typename T>
FileResult saveBinary(const std::string& path, const DynamicArray<T>& items) {
    std::string tmpPath = path + ".tmp";
    {
        std::ofstream out(tmpPath, std::ios::binary | std::ios::trunc);
        if (!out) return FILE_WRITE_ERROR;
        uint32_t header[4] = {FILE_MAGIC, FILE_VERSION, (uint32_t)items.size(), (uint32_t)sizeof(T)};
        out.write(reinterpret_cast<const char*>(header), sizeof(header));
        if (!items.empty())
            out.write(reinterpret_cast<const char*>(items.raw()), sizeof(T) * items.size());
        if (!out) return FILE_WRITE_ERROR;
    }
    std::remove(path.c_str());
    if (std::rename(tmpPath.c_str(), path.c_str()) != 0) return FILE_WRITE_ERROR;
    return FILE_OK;
}

// Doc file nhi phan vao mang. Mang cu bi xoa truoc khi doc.
template <typename T>
FileResult loadBinary(const std::string& path, DynamicArray<T>& items) {
    items.clear();
    std::ifstream in(path, std::ios::binary);
    if (!in) return FILE_NOT_FOUND;

    uint32_t header[4];
    if (!in.read(reinterpret_cast<char*>(header), sizeof(header))) return FILE_BAD_FORMAT;
    if (header[0] != FILE_MAGIC || header[1] != FILE_VERSION || header[3] != sizeof(T))
        return FILE_BAD_FORMAT;

    uint32_t n = header[2];
    items.reserve(n);
    T rec;
    for (uint32_t i = 0; i < n; ++i) {
        if (!in.read(reinterpret_cast<char*>(&rec), sizeof(T))) return FILE_READ_ERROR;
        items.pushBack(rec);
    }
    return FILE_OK;
}

// Ghi 1 dong log (them vao cuoi file .txt), co kem thoi gian
bool appendLog(const std::string& path, const std::string& message);

// Sao luu 1 file sang thu muc backup, ten file co kem ngay: books_2026-11-28.dat
bool backupFile(const std::string& srcPath, const std::string& backupDir);

#endif
