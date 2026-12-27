#pragma once

#include <algorithm>
#include <string>
#include <tuple>
#include <vector>

namespace colombia_holidays {

struct DateKey {
    int year = 0;
    int month = 0;
    int day = 0;
    bool operator==(const DateKey& o) const {
        return year == o.year && month == o.month && day == o.day;
    }
    bool operator<(const DateKey& o) const {
        return std::tie(year, month, day) < std::tie(o.year, o.month, o.day);
    }
};

struct HolidayEntry {
    DateKey date;
    const wchar_t* name = L"";
};

inline bool IsLeap(int y) {
    return (y % 4 == 0 && y % 100 != 0) || (y % 400 == 0);
}

inline int DaysInMonth(int y, int m) {
    static constexpr int kDays[12] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    if (m < 1 || m > 12) return 30;
    if (m == 2 && IsLeap(y)) return 29;
    return kDays[m - 1];
}

// 0=Sunday, 1=Monday, ..., 6=Saturday
inline int DayOfWeek(int y, int m, int d) {
    static constexpr int t[12] = {0, 3, 2, 5, 0, 3, 5, 1, 4, 6, 2, 4};
    if (m < 3) y -= 1;
    return (y + y / 4 - y / 100 + y / 400 + t[m - 1] + d) % 7;
}

inline DateKey AddDays(DateKey dt, int delta) {
    int y = dt.year, m = dt.month, d = dt.day + delta;
    while (d > DaysInMonth(y, m)) {
        d -= DaysInMonth(y, m);
        m++;
        if (m > 12) { m = 1; y++; }
    }
    while (d < 1) {
        m--;
        if (m < 1) { m = 12; y--; }
        d += DaysInMonth(y, m);
    }
    return {y, m, d};
}

// Meeus/Jones/Butcher algorithm for Gregorian Easter Sunday
inline DateKey EasterSunday(int year) {
    const int a = year % 19;
    const int b = year / 100;
    const int c = year % 100;
    const int d = b / 4;
    const int e = b % 4;
    const int f = (b + 8) / 25;
    const int g = (b - f + 1) / 3;
    const int h = (19 * a + b - d - g + 15) % 30;
    const int i = c / 4;
    const int k = c % 4;
    const int l = (32 + 2 * e + 2 * i - h - k) % 7;
    const int m = (a + 11 * h + 22 * l) / 451;
    const int month = (h + l - 7 * m + 114) / 31;
    const int day = ((h + l - 7 * m + 114) % 31) + 1;
    return {year, month, day};
}

// Ley 51 de 1983 (Ley Emiliani): move holiday to the following Monday if not already Monday
inline DateKey NextOrSameMonday(DateKey dt) {
    const int dow = DayOfWeek(dt.year, dt.month, dt.day);
    if (dow == 1) return dt;
    const int add = (1 - dow + 7) % 7;
    return AddDays(dt, add);
}

inline std::vector<HolidayEntry> GetForYear(int year) {
    std::vector<HolidayEntry> out;
    out.reserve(18);
    // 1) Fixed dates (6)
    out.push_back({{year, 1, 1}, L"Año Nuevo"});
    out.push_back({{year, 5, 1}, L"Día del Trabajo"});
    out.push_back({{year, 7, 20}, L"Independencia de Colombia"});
    out.push_back({{year, 8, 7}, L"Batalla de Boyacá"});
    out.push_back({{year, 12, 8}, L"Inmaculada Concepción"});
    out.push_back({{year, 12, 25}, L"Navidad"});

    // 2) Easter week (2)
    const DateKey easter = EasterSunday(year);
    out.push_back({AddDays(easter, -3), L"Jueves Santo"});
    out.push_back({AddDays(easter, -2), L"Viernes Santo"});

    // 3) Ley Emiliani fixed -> Monday (7)
    out.push_back({NextOrSameMonday({year, 1, 6}), L"Reyes Magos"});
    out.push_back({NextOrSameMonday({year, 3, 19}), L"Día de San José"});
    out.push_back({NextOrSameMonday({year, 6, 29}), L"San Pedro y San Pablo"});
    out.push_back({NextOrSameMonday({year, 8, 15}), L"Asunción de la Virgen"});
    out.push_back({NextOrSameMonday({year, 10, 12}), L"Día de la Raza"});
    out.push_back({NextOrSameMonday({year, 11, 1}), L"Todos los Santos"});
    out.push_back({NextOrSameMonday({year, 11, 11}), L"Independencia de Cartagena"});

    // 4) Ley Emiliani Easter-relative -> Monday (3)
    out.push_back({NextOrSameMonday(AddDays(easter, 39)), L"Ascensión del Señor"});
    out.push_back({NextOrSameMonday(AddDays(easter, 60)), L"Corpus Christi"});
    out.push_back({NextOrSameMonday(AddDays(easter, 68)), L"Sagrado Corazón de Jesús"});

    std::sort(out.begin(), out.end(), [](const HolidayEntry& a, const HolidayEntry& b) {
        return a.date < b.date;
    });
    return out;
}

inline const wchar_t* GetHolidayName(int year, int month, int day) {
    const DateKey target{year, month, day};
    const auto list = GetForYear(year);
    for (const auto& h : list) {
        if (h.date == target) return h.name;
    }
    return nullptr;
}

inline HolidayEntry GetNextHoliday(int year, int month, int day) {
    const DateKey from{year, month, day};
    for (int y = year; y <= year + 1; ++y) {
        const auto list = GetForYear(y);
        for (const auto& h : list) {
            if (!(h.date < from)) return h;
        }
    }
    return {{year, 1, 1}, L""};
}

inline const wchar_t* ShortMonthEs(int month) {
    static constexpr const wchar_t* kMonths[12] = {
        L"ene", L"feb", L"mar", L"abr", L"may", L"jun",
        L"jul", L"ago", L"sep", L"oct", L"nov", L"dic"
    };
    return kMonths[(month >= 1 && month <= 12) ? (month - 1) : 0];
}

inline const wchar_t* MonthNameEs(int month) {
    static constexpr const wchar_t* kMonths[12] = {
        L"Enero", L"Febrero", L"Marzo", L"Abril", L"Mayo", L"Junio",
        L"Julio", L"Agosto", L"Septiembre", L"Octubre", L"Noviembre", L"Diciembre"
    };
    return kMonths[(month >= 1 && month <= 12) ? (month - 1) : 0];
}

}  // namespace colombia_holidays
