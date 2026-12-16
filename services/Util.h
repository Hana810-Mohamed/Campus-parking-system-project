#pragma once
#include <string>
#include <vector>
#include <cctype>
#include <ctime>
#include <cstdio>
#include "../model/Types.h"

namespace util {
inline std::string trim(const std::string& s) {
    size_t a = s.find_first_not_of(" \t\r\n"); if (a == std::string::npos) return "";
    size_t b = s.find_last_not_of(" \t\r\n"); return s.substr(a, b - a + 1);
}
inline std::string normalizePlate(const std::string& p) {      // remove spaces, upper-case
    std::string r;
    for (char c : p) if (!std::isspace((unsigned char)c)) r.push_back((char)std::toupper((unsigned char)c));
    return r;
}
inline std::vector<std::string> split(const std::string& s, char d) {
    std::vector<std::string> out; std::string cur;
    for (char c : s) { if (c == d) { out.push_back(cur); cur.clear(); } else cur.push_back(c); }
    out.push_back(cur); return out;
}
inline std::string clean(std::string s) {                       // keep CSV lines intact
    for (auto& c : s) if (c == ',' || c == '\n' || c == '\r') c = ' ';
    return s;
}

// Civil-date algorithms (H. Hinnant): days since 1970-01-01.
inline long daysFromCivil(int y, unsigned m, unsigned d) {
    y -= m <= 2;
    const long era = (y >= 0 ? y : y - 399) / 400;
    const unsigned yoe = (unsigned)(y - era * 400);
    const unsigned doy = (153 * (m > 2 ? m - 3 : m + 9) + 2) / 5 + d - 1;
    const unsigned doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
    return era * 146097 + (long)doe - 719468;
}
inline void civilFromDays(long z, int& y, unsigned& m, unsigned& d) {
    z += 719468;
    const long era = (z >= 0 ? z : z - 146096) / 146097;
    const unsigned doe = (unsigned)(z - era * 146097);
    const unsigned yoe = (doe - doe / 1460 + doe / 36524 - doe / 146096) / 365;
    const unsigned doy = doe - (365 * yoe + yoe / 4 - yoe / 100);
    const unsigned mp = (5 * doy + 2) / 153;
    d = doy - (153 * mp + 2) / 5 + 1;
    m = mp < 10 ? mp + 3 : mp - 9;
    y = (int)(yoe + era * 400) + (m <= 2 ? 1 : 0);
}
inline Date formatDate(long days) {
    int y; unsigned m, d; civilFromDays(days, y, m, d);
    char buf[64]; std::snprintf(buf, sizeof buf, "%04d-%02u-%02u", y, m, d); return buf;
}
inline bool parseDate(const Date& s, long& days) {
    int y, m, d; char extra;
    if (std::sscanf(s.c_str(), "%d-%d-%d%c", &y, &m, &d, &extra) != 3) return false;
    if (m < 1 || m > 12 || d < 1 || d > 31) return false;
    days = daysFromCivil(y, (unsigned)m, (unsigned)d);
    return formatDate(days) == s;                               // rejects 2026-02-31 etc.
}
inline bool isValidDate(const Date& s) { long d; return parseDate(s, d); }
inline Date addDays(const Date& s, int n) { long d = 0; parseDate(s, d); return formatDate(d + n); }
inline int daysBetween(const Date& a, const Date& b) {          // b - a
    long x = 0, y = 0; parseDate(a, x); parseDate(b, y); return (int)(y - x);
}
inline Date today() {
    std::time_t t = std::time(nullptr); std::tm* lt = std::localtime(&t);
    char buf[64]; std::snprintf(buf, sizeof buf, "%04d-%02d-%02d", lt->tm_year + 1900, lt->tm_mon + 1, lt->tm_mday);
    return buf;
}
} // namespace util
