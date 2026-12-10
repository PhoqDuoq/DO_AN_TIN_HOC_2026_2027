// Date.cpp
#include "Date.h"
#include <ctime>
#include <cstdio>

static bool isLeap(int y) { return (y % 4 == 0 && y % 100 != 0) || y % 400 == 0; }

static int daysInMonth(int m, int y) {
    static const int dim[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    if (m == 2 && isLeap(y)) return 29;
    return dim[m - 1];
}

bool isValidDate(int d, int m, int y) {
    if (y < 1900 || y > 2100 || m < 1 || m > 12) return false;
    return d >= 1 && d <= daysInMonth(m, y);
}

bool makeDate(int d, int m, int y, Date& out) {
    if (!isValidDate(d, m, y)) return false;
    out.day = d; out.month = m; out.year = y;
    return true;
}

// Thuat toan doi lich Gregorian -> so ngay (days from civil)
long toDayNumber(const Date& dt) {
    long y = dt.year, m = dt.month, d = dt.day;
    y -= m <= 2;
    long era = (y >= 0 ? y : y - 399) / 400;
    long yoe = y - era * 400;
    long doy = (153 * (m + (m > 2 ? -3 : 9)) + 2) / 5 + d - 1;
    long doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
    return era * 146097 + doe;
}

Date fromDayNumber(long z) {
    long era = (z >= 0 ? z : z - 146096) / 146097;
    long doe = z - era * 146097;
    long yoe = (doe - doe / 1460 + doe / 36524 - doe / 146096) / 365;
    long y = yoe + era * 400;
    long doy = doe - (365 * yoe + yoe / 4 - yoe / 100);
    long mp = (5 * doy + 2) / 153;
    long d = doy - (153 * mp + 2) / 5 + 1;
    long m = mp + (mp < 10 ? 3 : -9);
    Date r;
    r.day = (int)d; r.month = (int)m; r.year = (int)(y + (m <= 2));
    return r;
}

long daysBetween(const Date& a, const Date& b) { return toDayNumber(b) - toDayNumber(a); }
Date addDays(const Date& dt, int n) { return fromDayNumber(toDayNumber(dt) + n); }

int compareDate(const Date& a, const Date& b) {
    long x = toDayNumber(a), y = toDayNumber(b);
    return x < y ? -1 : (x > y ? 1 : 0);
}

Date today() {
    std::time_t t = std::time(nullptr);
    std::tm* lt = std::localtime(&t);
    Date d;
    d.day = lt->tm_mday; d.month = lt->tm_mon + 1; d.year = lt->tm_year + 1900;
    return d;
}

std::string dateToString(const Date& dt) {
    char buf[16];
    std::snprintf(buf, sizeof(buf), "%02d/%02d/%04d", dt.day, dt.month, dt.year);
    return buf;
}

bool parseDate(const std::string& s, Date& out) {
    int d, m, y;
    char c1, c2;
    if (std::sscanf(s.c_str(), "%d%c%d%c%d", &d, &c1, &m, &c2, &y) != 5) return false;
    if (c1 != '/' || c2 != '/') return false;
    return makeDate(d, m, y, out);
}
