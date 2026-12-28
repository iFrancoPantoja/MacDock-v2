#pragma once

#include <algorithm>
#include <cwctype>
#include <mutex>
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

inline std::wstring NormalizeCountryCode(const std::wstring& raw) {
    std::wstring s;
    for (wchar_t ch : raw) {
        if (!iswspace(ch)) s.push_back(static_cast<wchar_t>(towupper(ch)));
    }
    if (s.empty() || s == L"AUTO") return L"auto";
    if (s == L"OFF" || s == L"NONE") return L"NONE";
    static constexpr const wchar_t* kSupported[] = {
        L"CO", L"MX", L"US", L"ES", L"AR", L"CL", L"PE", L"EC"
    };
    for (const wchar_t* code : kSupported) {
        if (s == code) return code;
    }
    return L"auto";
}

inline std::wstring DetectWindowsCountryCode() {
#if defined(_WIN32) && !defined(MACDOCK_TEST_SOURCE_ROOT)
    wchar_t buf[16]{};
    const GEOID geo = GetUserGeoID(GEOCLASS_NATION);
    if (geo != GEOID_NOT_AVAILABLE && GetGeoInfoW(geo, GEO_ISO2, buf, 16, 0) > 0) {
        std::wstring code;
        for (size_t i = 0; buf[i] != L'\0' && i < 2; ++i) {
            code.push_back(static_cast<wchar_t>(towupper(buf[i])));
        }
        if (code.size() == 2) return code;
    }
    wchar_t locBuf[16]{};
    if (GetLocaleInfoEx(LOCALE_NAME_USER_DEFAULT, LOCALE_SISO3166CTRYNAME, locBuf, 16) > 0) {
        std::wstring code;
        for (size_t i = 0; locBuf[i] != L'\0' && i < 2; ++i) {
            code.push_back(static_cast<wchar_t>(towupper(locBuf[i])));
        }
        if (code.size() == 2) return code;
    }
#endif
    return L"CO";
}

inline std::mutex& CountryStateMutex() {
    static std::mutex s_mtx;
    return s_mtx;
}

inline std::wstring& ConfiguredCountryStorage() {
    static std::wstring s_code = L"auto";
    return s_code;
}

inline void SetCountryCode(const std::wstring& code) {
    const std::wstring norm = NormalizeCountryCode(code);
    std::lock_guard<std::mutex> lk(CountryStateMutex());
    ConfiguredCountryStorage() = norm;
}

inline std::wstring ConfiguredCountryCode() {
    std::lock_guard<std::mutex> lk(CountryStateMutex());
    return ConfiguredCountryStorage();
}

inline std::wstring ResolvedCountryCode() {
    std::wstring cfg;
    {
        std::lock_guard<std::mutex> lk(CountryStateMutex());
        cfg = ConfiguredCountryStorage();
    }
    if (cfg == L"auto") return DetectWindowsCountryCode();
    return cfg;
}

inline std::wstring CountryDisplayName(const std::wstring& code) {
    if (code == L"CO") return L"Colombia";
    if (code == L"MX") return L"México";
    if (code == L"US") return L"Estados Unidos";
    if (code == L"ES") return L"España";
    if (code == L"AR") return L"Argentina";
    if (code == L"CL") return L"Chile";
    if (code == L"PE") return L"Perú";
    if (code == L"EC") return L"Ecuador";
    if (code == L"NONE") return L"Desactivado";
    if (code == L"auto") return L"Automático";
    return code;
}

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

// nth >= 1, weekday: 0=Sun..6=Sat
inline DateKey NthWeekdayOfMonth(int year, int month, int weekday, int nth) {
    const int firstDow = DayOfWeek(year, month, 1);
    const int firstMatchDay = 1 + ((weekday - firstDow + 7) % 7);
    const int targetDay = firstMatchDay + (nth - 1) * 7;
    return {year, month, targetDay};
}

inline DateKey LastWeekdayOfMonth(int year, int month, int weekday) {
    const int lastDay = DaysInMonth(year, month);
    const int lastDow = DayOfWeek(year, month, lastDay);
    const int diff = (lastDow - weekday + 7) % 7;
    return {year, month, lastDay - diff};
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

inline std::vector<HolidayEntry> GetForYear(int year, const std::wstring& countryCode) {
    std::vector<HolidayEntry> out;
    if (countryCode == L"NONE") return out;

    const DateKey easter = EasterSunday(year);
    if (countryCode == L"CO") {
        out.reserve(18);
        out.push_back({{year, 1, 1}, L"Año Nuevo"});
        out.push_back({{year, 5, 1}, L"Día del Trabajo"});
        out.push_back({{year, 7, 20}, L"Independencia de Colombia"});
        out.push_back({{year, 8, 7}, L"Batalla de Boyacá"});
        out.push_back({{year, 12, 8}, L"Inmaculada Concepción"});
        out.push_back({{year, 12, 25}, L"Navidad"});
        out.push_back({AddDays(easter, -3), L"Jueves Santo"});
        out.push_back({AddDays(easter, -2), L"Viernes Santo"});
        out.push_back({NextOrSameMonday({year, 1, 6}), L"Reyes Magos"});
        out.push_back({NextOrSameMonday({year, 3, 19}), L"Día de San José"});
        out.push_back({NextOrSameMonday({year, 6, 29}), L"San Pedro y San Pablo"});
        out.push_back({NextOrSameMonday({year, 8, 15}), L"Asunción de la Virgen"});
        out.push_back({NextOrSameMonday({year, 10, 12}), L"Día de la Raza"});
        out.push_back({NextOrSameMonday({year, 11, 1}), L"Todos los Santos"});
        out.push_back({NextOrSameMonday({year, 11, 11}), L"Independencia de Cartagena"});
        out.push_back({NextOrSameMonday(AddDays(easter, 39)), L"Ascensión del Señor"});
        out.push_back({NextOrSameMonday(AddDays(easter, 60)), L"Corpus Christi"});
        out.push_back({NextOrSameMonday(AddDays(easter, 68)), L"Sagrado Corazón de Jesús"});
    } else if (countryCode == L"MX") {
        out.push_back({{year, 1, 1}, L"Año Nuevo"});
        out.push_back({NthWeekdayOfMonth(year, 2, 1, 1), L"Día de la Constitución"});
        out.push_back({NthWeekdayOfMonth(year, 3, 1, 3), L"Natalicio de Benito Juárez"});
        out.push_back({AddDays(easter, -3), L"Jueves Santo"});
        out.push_back({AddDays(easter, -2), L"Viernes Santo"});
        out.push_back({{year, 5, 1}, L"Día del Trabajo"});
        out.push_back({{year, 9, 16}, L"Independencia de México"});
        if (year >= 2024 && ((year - 2024) % 6 == 0)) {
            out.push_back({{year, 10, 1}, L"Transmisión del Poder Ejecutivo"});
        }
        out.push_back({NthWeekdayOfMonth(year, 11, 1, 3), L"Revolución Mexicana"});
        out.push_back({{year, 12, 25}, L"Navidad"});
    } else if (countryCode == L"US") {
        out.push_back({{year, 1, 1}, L"Año Nuevo"});
        out.push_back({NthWeekdayOfMonth(year, 1, 1, 3), L"Día de Martin Luther King Jr."});
        out.push_back({NthWeekdayOfMonth(year, 2, 1, 3), L"Día de los Presidentes"});
        out.push_back({LastWeekdayOfMonth(year, 5, 1), L"Memorial Day"});
        out.push_back({{year, 6, 19}, L"Juneteenth"});
        out.push_back({{year, 7, 4}, L"Día de la Independencia"});
        out.push_back({NthWeekdayOfMonth(year, 9, 1, 1), L"Labor Day"});
        out.push_back({NthWeekdayOfMonth(year, 10, 1, 2), L"Columbus Day"});
        out.push_back({{year, 11, 11}, L"Día de los Veteranos"});
        out.push_back({NthWeekdayOfMonth(year, 11, 4, 4), L"Acción de Gracias"});
        out.push_back({{year, 12, 25}, L"Navidad"});
    } else if (countryCode == L"ES") {
        out.push_back({{year, 1, 1}, L"Año Nuevo"});
        out.push_back({{year, 1, 6}, L"Epifanía del Señor (Reyes)"});
        out.push_back({AddDays(easter, -2), L"Viernes Santo"});
        out.push_back({{year, 5, 1}, L"Fiesta del Trabajo"});
        out.push_back({{year, 8, 15}, L"Asunción de la Virgen"});
        out.push_back({{year, 10, 12}, L"Fiesta Nacional de España"});
        out.push_back({{year, 11, 1}, L"Todos los Santos"});
        out.push_back({{year, 12, 6}, L"Día de la Constitución"});
        out.push_back({{year, 12, 8}, L"Inmaculada Concepción"});
        out.push_back({{year, 12, 25}, L"Navidad"});
    } else if (countryCode == L"AR") {
        out.push_back({{year, 1, 1}, L"Año Nuevo"});
        out.push_back({AddDays(easter, -48), L"Carnaval"});
        out.push_back({AddDays(easter, -47), L"Carnaval"});
        out.push_back({{year, 3, 24}, L"Día de la Memoria"});
        out.push_back({{year, 4, 2}, L"Día del Veterano y Malvinas"});
        out.push_back({AddDays(easter, -2), L"Viernes Santo"});
        out.push_back({{year, 5, 1}, L"Día del Trabajador"});
        out.push_back({{year, 5, 25}, L"Revolución de Mayo"});
        out.push_back({{year, 6, 20}, L"Día de la Bandera"});
        out.push_back({{year, 7, 9}, L"Día de la Independencia"});
        out.push_back({{year, 8, 17}, L"Paso a la Inmortalidad de San Martín"});
        out.push_back({{year, 10, 12}, L"Diversidad Cultural"});
        out.push_back({{year, 11, 20}, L"Soberanía Nacional"});
        out.push_back({{year, 12, 8}, L"Inmaculada Concepción"});
        out.push_back({{year, 12, 25}, L"Navidad"});
    } else if (countryCode == L"CL") {
        out.push_back({{year, 1, 1}, L"Año Nuevo"});
        out.push_back({AddDays(easter, -2), L"Viernes Santo"});
        out.push_back({AddDays(easter, -1), L"Sábado Santo"});
        out.push_back({{year, 5, 1}, L"Día del Trabajo"});
        out.push_back({{year, 5, 21}, L"Glorias Navales"});
        out.push_back({{year, 6, 20}, L"Pueblos Indígenas"});
        out.push_back({{year, 6, 29}, L"San Pedro y San Pablo"});
        out.push_back({{year, 7, 16}, L"Virgen del Carmen"});
        out.push_back({{year, 8, 15}, L"Asunción de la Virgen"});
        out.push_back({{year, 9, 18}, L"Independencia Nacional"});
        out.push_back({{year, 9, 19}, L"Glorias del Ejército"});
        out.push_back({{year, 10, 12}, L"Encuentro de Dos Mundos"});
        out.push_back({{year, 10, 31}, L"Iglesias Evangélicas"});
        out.push_back({{year, 11, 1}, L"Todos los Santos"});
        out.push_back({{year, 12, 8}, L"Inmaculada Concepción"});
        out.push_back({{year, 12, 25}, L"Navidad"});
    } else if (countryCode == L"PE") {
        out.push_back({{year, 1, 1}, L"Año Nuevo"});
        out.push_back({AddDays(easter, -3), L"Jueves Santo"});
        out.push_back({AddDays(easter, -2), L"Viernes Santo"});
        out.push_back({{year, 5, 1}, L"Día del Trabajo"});
        out.push_back({{year, 6, 7}, L"Batalla de Arica"});
        out.push_back({{year, 6, 29}, L"San Pedro y San Pablo"});
        out.push_back({{year, 7, 23}, L"Día de la Fuerza Aérea"});
        out.push_back({{year, 7, 28}, L"Fiestas Patrias"});
        out.push_back({{year, 7, 29}, L"Fiestas Patrias"});
        out.push_back({{year, 8, 6}, L"Batalla de Junín"});
        out.push_back({{year, 8, 30}, L"Santa Rosa de Lima"});
        out.push_back({{year, 10, 8}, L"Combate de Angamos"});
        out.push_back({{year, 11, 1}, L"Todos los Santos"});
        out.push_back({{year, 12, 8}, L"Inmaculada Concepción"});
        out.push_back({{year, 12, 9}, L"Batalla de Ayacucho"});
        out.push_back({{year, 12, 25}, L"Navidad"});
    } else if (countryCode == L"EC") {
        out.push_back({{year, 1, 1}, L"Año Nuevo"});
        out.push_back({AddDays(easter, -48), L"Carnaval"});
        out.push_back({AddDays(easter, -47), L"Carnaval"});
        out.push_back({AddDays(easter, -2), L"Viernes Santo"});
        out.push_back({{year, 5, 1}, L"Día del Trabajo"});
        out.push_back({{year, 5, 24}, L"Batalla de Pichincha"});
        out.push_back({{year, 8, 10}, L"Primer Grito de Independencia"});
        out.push_back({{year, 10, 9}, L"Independencia de Guayaquil"});
        out.push_back({{year, 11, 2}, L"Día de los Difuntos"});
        out.push_back({{year, 11, 3}, L"Independencia de Cuenca"});
        out.push_back({{year, 12, 25}, L"Navidad"});
    } else {
        out.push_back({{year, 1, 1}, L"Año Nuevo"});
        out.push_back({{year, 12, 25}, L"Navidad"});
    }

    std::sort(out.begin(), out.end(), [](const HolidayEntry& a, const HolidayEntry& b) {
        return a.date < b.date;
    });
    return out;
}

inline std::vector<HolidayEntry> GetForYear(int year) {
    return GetForYear(year, ResolvedCountryCode());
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
    const std::wstring cc = ResolvedCountryCode();
    if (cc == L"NONE") return {{year, 1, 1}, L""};
    const DateKey from{year, month, day};
    for (int y = year; y <= year + 1; ++y) {
        const auto list = GetForYear(y, cc);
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
