// StringUtils.h - Ham xu ly chuoi nho, dung chung (header-only).
#ifndef STRING_UTILS_H
#define STRING_UTILS_H

#include <cstring>
#include <string>

// Chep std::string vao mang char co dinh, luon ket thuc bang '\0'.
inline void copyField(char* dst, size_t capacity, const std::string& src) {
    std::strncpy(dst, src.c_str(), capacity - 1);
    dst[capacity - 1] = '\0';
}

// Cat chuoi cho vua cot bang (de bang khong bi lech).
inline std::string fitWidth(const char* text, size_t width) {
    std::string s(text);
    return s.size() <= width ? s : s.substr(0, width - 2) + "..";
}

// Tao mot struct POD voi moi byte = 0 (chuoi rong, so = 0) truoc khi dien du lieu.
template <typename T>
inline T makeEmpty() {
    T value;
    std::memset(&value, 0, sizeof(T));
    return value;
}

#endif
