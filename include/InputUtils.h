// InputUtils.h - Cac ham nhap lieu tu ban phim, co kiem tra hop le.
// Moi ham deu lap lai cho den khi nguoi dung nhap dung.
#ifndef INPUT_UTILS_H
#define INPUT_UTILS_H

#include <string>
#include "Date.h"

std::string readLine(const std::string& prompt);                      // bo khoang trang 2 dau
std::string readNonEmpty(const std::string& prompt, size_t capacity); // khong rong, vua mang char
int         readInt(const std::string& prompt, int minValue, int maxValue);
Date        readDate(const std::string& prompt);                      // Enter = hom nay
std::string readEmail(const std::string& prompt, size_t capacity);
std::string readPhone(const std::string& prompt, size_t capacity);
bool        confirm(const std::string& prompt);                       // y/n
void        waitForEnter();

bool isValidEmail(const std::string& email);
bool isValidPhone(const std::string& phone);

#endif
