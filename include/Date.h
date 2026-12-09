// Date.h - Kieu ngay thang don gian (khong dung thu vien ngoai)
#ifndef DATE_H
#define DATE_H

#include <string>

struct Date {
    int day;
    int month;
    int year;
};

// Tao Date, tra ve false neu ngay khong hop le
bool makeDate(int d, int m, int y, Date& out);
bool isValidDate(int d, int m, int y);

// Doi ngay -> so ngay tinh tu moc co dinh (dung de tru 2 ngay)
long toDayNumber(const Date& dt);
Date fromDayNumber(long n);

// So ngay tu a den b (b - a). Am neu b truoc a.
long daysBetween(const Date& a, const Date& b);
Date addDays(const Date& dt, int n);
int  compareDate(const Date& a, const Date& b);   // -1, 0, 1

Date today();                                     // ngay he thong
std::string dateToString(const Date& dt);         // "dd/mm/yyyy"
bool parseDate(const std::string& s, Date& out);  // doc "dd/mm/yyyy"

#endif
