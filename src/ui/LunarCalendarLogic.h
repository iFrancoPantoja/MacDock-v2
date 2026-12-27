#pragma once

#include <cstdint>
#include <string>

namespace lunar_calendar {

struct LunarDateInfo {
    int year = 2026;
    int month = 1;
    int day = 1;
    bool isLeap = false;
    std::wstring ganZhiYear;
    std::wstring zodiac;
    std::wstring monthName;
    std::wstring dayName;
    std::wstring festival;   // Nombre oficial del festivo de Colombia
    std::wstring cellLabel;  // Etiqueta corta bajo el numero del dia
};

inline bool IsGregorianLeap(int y) {
    return (y % 4 == 0 && y % 100 != 0) || (y % 400 == 0);
}

inline int GregorianDaysInMonth(int y, int m) {
    static constexpr int kDays[12] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    if (m < 1 || m > 12) return 30;
    if (m == 2 && IsGregorianLeap(y)) return 29;
    return kDays[m - 1];
}

inline int64_t JdnOf(int yr, int mo, int da) {
    const int a = (14 - mo) / 12;
    const int yy = yr + 4800 - a;
    const int mm = mo + 12 * a - 3;
    return static_cast<int64_t>(da) + (153 * mm + 2) / 5 + 365LL * yy + yy / 4 - yy / 100 + yy / 400 - 32045;
}

inline int64_t DaysSince1900Jan31(int y, int m, int d) {
    return JdnOf(y, m, d) - JdnOf(1900, 1, 31);
}

// Algoritmo de Meeus/Jones/Butcher para Domingo de Pascua (JDN exacto)
inline int64_t EasterJdn(int year) {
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
    return JdnOf(year, month, day);
}

// Ley Emiliani (Ley 51 de 1983): si cae lunes se mantiene; si no, se traslada al siguiente lunes.
// En JDN: (jdn % 7) == 0 es Lunes, 1=Martes, ..., 6=Domingo.
inline int64_t NextOrSameMondayJdn(int64_t jdn) {
    const int rem = static_cast<int>(jdn % 7);
    if (rem == 0) return jdn;
    return jdn + (7 - rem);
}

inline std::wstring QuerySolarTerm(int, int, int) { return {}; }

inline LunarDateInfo SolarToLunar(int gYear, int gMonth, int gDay) {
    LunarDateInfo out;
    out.year = gYear;
    out.month = gMonth;
    out.day = gDay;
    out.ganZhiYear = L"Colombia";
    out.zodiac = L"CO";

    static constexpr const wchar_t* kMonthsEs[12] = {
        L"Enero", L"Febrero", L"Marzo", L"Abril", L"Mayo", L"Junio",
        L"Julio", L"Agosto", L"Septiembre", L"Octubre", L"Noviembre", L"Diciembre"
    };
    if (gMonth >= 1 && gMonth <= 12) out.monthName = kMonthsEs[gMonth - 1];

    const int64_t j = JdnOf(gYear, gMonth, gDay);
    const int64_t easter = EasterJdn(gYear);

    const wchar_t* full = nullptr;
    const wchar_t* shortLbl = nullptr;

    // 1) Fijos (6)
    if (gMonth == 1 && gDay == 1) { full = L"Año Nuevo"; shortLbl = L"Año Nuevo"; }
    else if (gMonth == 5 && gDay == 1) { full = L"Día del Trabajo"; shortLbl = L"Trabajo"; }
    else if (gMonth == 7 && gDay == 20) { full = L"Día de la Independencia"; shortLbl = L"20 Julio"; }
    else if (gMonth == 8 && gDay == 7) { full = L"Batalla de Boyacá"; shortLbl = L"Boyacá"; }
    else if (gMonth == 12 && gDay == 8) { full = L"Inmaculada Concepción"; shortLbl = L"Velitas"; }
    else if (gMonth == 12 && gDay == 25) { full = L"Navidad"; shortLbl = L"Navidad"; }
    // 2) Semana Santa (2)
    else if (j == easter - 3) { full = L"Jueves Santo"; shortLbl = L"Jue Santo"; }
    else if (j == easter - 2) { full = L"Viernes Santo"; shortLbl = L"Vie Santo"; }
    // 3) Ley Emiliani fijos trasladados a lunes (7)
    else if (j == NextOrSameMondayJdn(JdnOf(gYear, 1, 6))) { full = L"Día de los Reyes Magos"; shortLbl = L"Reyes"; }
    else if (j == NextOrSameMondayJdn(JdnOf(gYear, 3, 19))) { full = L"Día de San José"; shortLbl = L"San José"; }
    else if (j == NextOrSameMondayJdn(JdnOf(gYear, 6, 29))) { full = L"San Pedro y San Pablo"; shortLbl = L"San Pedro"; }
    else if (j == NextOrSameMondayJdn(JdnOf(gYear, 8, 15))) { full = L"Asunción de la Virgen"; shortLbl = L"Asunción"; }
    else if (j == NextOrSameMondayJdn(JdnOf(gYear, 10, 12))) { full = L"Día de la Raza"; shortLbl = L"Raza"; }
    else if (j == NextOrSameMondayJdn(JdnOf(gYear, 11, 1))) { full = L"Todos los Santos"; shortLbl = L"Santos"; }
    else if (j == NextOrSameMondayJdn(JdnOf(gYear, 11, 11))) { full = L"Independencia de Cartagena"; shortLbl = L"Cartagena"; }
    // 4) Ley Emiliani relativos a Pascua trasladados a lunes (3)
    else if (j == NextOrSameMondayJdn(easter + 39)) { full = L"Ascensión del Señor"; shortLbl = L"Ascensión"; }
    else if (j == NextOrSameMondayJdn(easter + 60)) { full = L"Corpus Christi"; shortLbl = L"Corpus"; }
    else if (j == NextOrSameMondayJdn(easter + 68)) { full = L"Sagrado Corazón de Jesús"; shortLbl = L"S. Corazón"; }

    if (full) {
        out.festival = full;
        out.cellLabel = shortLbl ? shortLbl : L"Festivo";
        out.dayName = full;
    } else {
        out.dayName = L"";
        out.cellLabel = L"";
    }
    return out;
}

}  // namespace lunar_calendar
