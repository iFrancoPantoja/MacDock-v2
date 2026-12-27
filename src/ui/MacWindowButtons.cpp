#include "pch.h"
#include "ui/MacWindowButtons.h"

#if defined(MACDOCK_INTERNAL_VERIFY) || defined(MACDOCK_TEST_SOURCE_ROOT)

struct MacWindowButtons::Impl {};
MacWindowButtons::MacWindowButtons() = default;
MacWindowButtons::~MacWindowButtons() = default;
void MacWindowButtons::Initialize(HINSTANCE, GraphicsDevice&) {}
void MacWindowButtons::SetEnabled(bool) {}
void MacWindowButtons::SetPaused(bool) {}
void MacWindowButtons::SetTheme(const Theme&) {}
void MacWindowButtons::Shutdown() {}

#else

#include <dwmapi.h>
#include <wincodec.h>

#include <algorithm>
#include <cmath>
#include <string>
#include <unordered_map>
#include <vector>

#include "render/GraphicsDevice.h"

#ifndef DWMWA_USE_IMMERSIVE_DARK_MODE_BEFORE_20H1
#define DWMWA_USE_IMMERSIVE_DARK_MODE_BEFORE_20H1 19
#endif
#ifndef DWMWA_USE_IMMERSIVE_DARK_MODE
#define DWMWA_USE_IMMERSIVE_DARK_MODE 20
#endif
#ifndef DWMWA_CAPTION_COLOR
#define DWMWA_CAPTION_COLOR 35
#endif
#ifndef DWMWA_CAPTION_BUTTON_BOUNDS
#define DWMWA_CAPTION_BUTTON_BOUNDS 5
#endif
#ifndef DWMWA_EXTENDED_FRAME_BOUNDS
#define DWMWA_EXTENDED_FRAME_BOUNDS 9
#endif
#ifndef DWMWA_CLOAKED
#define DWMWA_CLOAKED 14
#endif

namespace {

constexpr wchar_t kHostClass[] = L"MacDockMacBtnHost";
constexpr wchar_t kOverlayClass[] = L"MacDockMacBtnOverlay";
constexpr UINT_PTR kTimerSync = 1;
constexpr UINT kIdleIntervalMs = 500;

constexpr float kCircleDiam = 12.0f;
constexpr float kCircleGap = 8.0f;
constexpr float kTotalLightsW = kCircleDiam * 3.0f + kCircleGap * 2.0f;

std::wstring ToLowerW(std::wstring s) {
    for (wchar_t& c : s) {
        if (c >= L'A' && c <= L'Z') c = static_cast<wchar_t>(c - L'A' + L'a');
    }
    return s;
}

std::wstring QueryProcessBaseNameLower(DWORD pid) {
    if (pid == 0) return {};
    HANDLE h = OpenProcess(PROCESS_QUERY_LIMITED_INFORMATION, FALSE, pid);
    if (!h) return {};
    wchar_t path[MAX_PATH * 2]{};
    DWORD len = ARRAYSIZE(path);
    std::wstring out;
    if (QueryFullProcessImageNameW(h, 0, path, &len) && len > 0) {
        std::wstring full(path, len);
        const size_t slash = full.find_last_of(L"\\/");
        std::wstring file = (slash != std::wstring::npos) ? full.substr(slash + 1) : full;
        const size_t dot = file.find_last_of(L'.');
        if (dot != std::wstring::npos) file = file.substr(0, dot);
        out = ToLowerW(file);
    }
    CloseHandle(h);
    return out;
}

bool IsIgnoredShellClass(HWND hwnd) {
    wchar_t cls[128]{};
    if (GetClassNameW(hwnd, cls, ARRAYSIZE(cls)) <= 0) return true;
    return wcscmp(cls, L"Progman") == 0 ||
           wcscmp(cls, L"WorkerW") == 0 ||
           wcscmp(cls, L"Shell_TrayWnd") == 0 ||
           wcscmp(cls, L"Shell_SecondaryTrayWnd") == 0 ||
           wcscmp(cls, L"Windows.UI.Core.CoreWindow") == 0 ||
           wcscmp(cls, L"XamlExplorerHostIslandWindow") == 0 ||
           wcscmp(cls, L"#32770") == 0 ||
           wcscmp(cls, kHostClass) == 0 ||
           wcscmp(cls, kOverlayClass) == 0;
}

bool GetWindowFrameRect(HWND hwnd, RECT& outRc) {
    if (SUCCEEDED(DwmGetWindowAttribute(hwnd, DWMWA_EXTENDED_FRAME_BOUNDS, &outRc, sizeof(outRc)))) {
        return true;
    }
    return GetWindowRect(hwnd, &outRc) != FALSE;
}

float QueryDpiScaleForWindow(HWND hwnd) {
    if (hwnd && IsWindow(hwnd)) {
        const UINT dpi = GetDpiForWindow(hwnd);
        if (dpi >= 72 && dpi <= 480) return static_cast<float>(dpi) / 96.0f;
    }
    return 1.0f;
}

bool IsWindowEligible(HWND h, DWORD myPid) {
    if (!h || !IsWindow(h) || !IsWindowVisible(h)) return false;
    if (GetAncestor(h, GA_ROOT) != h) return false;
    DWORD pid = 0;
    GetWindowThreadProcessId(h, &pid);
    if (pid == 0 || pid == myPid) return false;

    const LONG_PTR st = GetWindowLongPtrW(h, GWL_STYLE);
    const LONG_PTR ex = GetWindowLongPtrW(h, GWL_EXSTYLE);
    if ((st & WS_MINIMIZEBOX) == 0 && (st & WS_MAXIMIZEBOX) == 0) return false;
    if ((ex & WS_EX_TOOLWINDOW) != 0) return false;

    int cloaked = 0;
    if (SUCCEEDED(DwmGetWindowAttribute(h, DWMWA_CLOAKED, &cloaked, sizeof(cloaked))) && cloaked != 0) {
        return false;
    }
    if (IsIgnoredShellClass(h)) return false;

    // Omitir apps/juegos borderless fullscreen sin WS_CAPTION (protege MPO/DirectFlip).
    if ((st & WS_CAPTION) != WS_CAPTION) {
        RECT fr{};
        if (GetWindowFrameRect(h, fr)) {
            HMONITOR mon = MonitorFromWindow(h, MONITOR_DEFAULTTONEAREST);
            MONITORINFO mi{sizeof(mi)};
            if (mon && GetMonitorInfoW(mon, &mi)) {
                if (fr.left <= mi.rcMonitor.left + 2 && fr.top <= mi.rcMonitor.top + 2 &&
                    fr.right >= mi.rcMonitor.right - 2 && fr.bottom >= mi.rcMonitor.bottom - 2) {
                    return false;
                }
            }
        }
    }
    return true;
}

struct WinZRect {
    HWND hwnd = nullptr;
    RECT rect{};
    bool topmost = false;
};

struct EnumZCtx {
    DWORD myPid = 0;
    std::vector<WinZRect>* out = nullptr;
};

BOOL CALLBACK EnumZProc(HWND h, LPARAM lp) {
    auto* ctx = reinterpret_cast<EnumZCtx*>(lp);
    if (!IsWindowVisible(h) || IsIconic(h)) return TRUE;
    DWORD pid = 0;
    GetWindowThreadProcessId(h, &pid);
    if (pid == 0 || pid == ctx->myPid) return TRUE;
    const LONG_PTR ex = GetWindowLongPtrW(h, GWL_EXSTYLE);
    if ((ex & WS_EX_TRANSPARENT) != 0) return TRUE;
    int cloaked = 0;
    if (SUCCEEDED(DwmGetWindowAttribute(h, DWMWA_CLOAKED, &cloaked, sizeof(cloaked))) && cloaked != 0) {
        return TRUE;
    }
    if (IsIgnoredShellClass(h)) return TRUE;
    RECT r{};
    if (!GetWindowFrameRect(h, r)) return TRUE;
    if ((r.right - r.left) > 40 && (r.bottom - r.top) > 20) {
        ctx->out->push_back({h, r, (ex & WS_EX_TOPMOST) != 0});
    }
    return TRUE;
}

bool RectsIntersect(const RECT& a, const RECT& b) {
    return a.left < b.right && a.right > b.left && a.top < b.bottom && a.bottom > b.top;
}

bool IsOccludedByWindowAbove(HWND target, const RECT& btnRect, const std::vector<WinZRect>& zOrder, bool onlyTopmost) {
    const RECT check{btnRect.left - 2, btnRect.top - 1, btnRect.right + 2, btnRect.bottom + 1};
    for (const auto& item : zOrder) {
        if (item.hwnd == target) return false;
        if (onlyTopmost && !item.topmost) continue;
        if (RectsIntersect(item.rect, check)) return true;
    }
    return false;
}

float ColorLuma(COLORREF c) {
    return (0.299f * GetRValue(c) + 0.587f * GetGValue(c) + 0.114f * GetBValue(c)) / 255.0f;
}

COLORREF GuessDefaultTitleColor(HWND target, bool defaultDark) {
    int dark = 0;
    if (FAILED(DwmGetWindowAttribute(target, DWMWA_USE_IMMERSIVE_DARK_MODE, &dark, sizeof(dark)))) {
        DwmGetWindowAttribute(target, DWMWA_USE_IMMERSIVE_DARK_MODE_BEFORE_20H1, &dark, sizeof(dark));
    }
    if (dark != 0) return RGB(31, 31, 35);
    return defaultDark ? RGB(31, 31, 35) : RGB(240, 240, 244);
}

int HitTestLights(float lx, float ly, const RECT& area, float s) {
    const float w = static_cast<float>(area.right - area.left);
    const float h = static_cast<float>(area.bottom - area.top);
    const float d = kCircleDiam * s;
    const float gap = kCircleGap * s;
    const float ox = (w - (d * 3.0f + gap * 2.0f)) * 0.5f;
    const float oy = (h - d) * 0.5f;
    const float hitR = d * 0.5f + 3.0f * s;
    const float cy = oy + d * 0.5f;
    for (int i = 0; i < 3; ++i) {
        const float cx = ox + static_cast<float>(i) * (d + gap) + d * 0.5f;
        const float dx = lx - cx;
        const float dy = ly - cy;
        if (dx * dx + dy * dy <= hitR * hitR) return i;
    }
    return -1;
}

}  // namespace

struct MacWindowButtons::Impl {
    struct Overlay {
        Impl* owner = nullptr;
        HWND hwnd = nullptr;
        HWND target = nullptr;
        std::wstring exeName;
        bool isElevatedTarget = false;
        RECT area{};
        COLORREF bgColor = RGB(31, 31, 35);
        bool isActive = false;
        bool hover = false;
        bool colorSampled = false;
        bool visibleNow = false;
        float scale = 1.0f;
        ULONGLONG createdMs = 0;
        ULONGLONG resampleAtMs = 0;
        int pendingResamples = 0;
        HDC memDc = nullptr;
        HBITMAP dib = nullptr;
        HGDIOBJ oldBmp = nullptr;
        int bmpW = 0;
        int bmpH = 0;

        void ScheduleResample(ULONGLONG delayMs = 180ULL, int count = 2) {
            const ULONGLONG targetMs = GetTickCount64() + delayMs;
            if (pendingResamples <= 0 || targetMs < resampleAtMs) {
                resampleAtMs = targetMs;
            }
            pendingResamples = std::max(pendingResamples, count);
        }

        void ReleaseDib() {
            if (memDc) {
                if (oldBmp) {
                    SelectObject(memDc, oldBmp);
                    oldBmp = nullptr;
                }
                DeleteDC(memDc);
                memDc = nullptr;
            }
            if (dib) {
                DeleteObject(dib);
                dib = nullptr;
            }
            bmpW = 0;
            bmpH = 0;
        }

        void Hide() {
            if (!visibleNow) return;
            visibleNow = false;
            hover = false;
            if (hwnd && IsWindow(hwnd)) ShowWindow(hwnd, SW_HIDE);
        }

        void Destroy() {
            Hide();
            if (hwnd && IsWindow(hwnd)) {
                DestroyWindow(hwnd);
                hwnd = nullptr;
            }
            ReleaseDib();
        }

        void SampleTitleBarColor(const RECT& a, float dpi) {
            DWORD capCol = 0;
            if (SUCCEEDED(DwmGetWindowAttribute(target, DWMWA_CAPTION_COLOR, &capCol, sizeof(capCol))) &&
                capCol != 0xFFFFFFFFu && capCol != 0xFFFFFFFEu && (capCol & 0x00FFFFFFu) != 0) {
                bgColor = RGB(capCol & 0xFF, (capCol >> 8) & 0xFF, (capCol >> 16) & 0xFF);
                colorSampled = true;
                return;
            }

            const int syTop = a.top + std::max(2, static_cast<int>(4.0f * dpi));
            const int syMid = a.top + (a.bottom - a.top) / 2;
            const int x1 = a.left - std::max(2, static_cast<int>(2.0f * dpi));
            const int x2 = a.left - std::max(4, static_cast<int>(5.0f * dpi));
            const int x3 = a.left - std::max(7, static_cast<int>(9.0f * dpi));
            const int sw = std::max(2, x1 - x3 + 1);
            const int sh = std::max(2, syMid - syTop + 1);
            if (sw > 48 || sh > 48) return;

            HDC screenDc = GetDC(nullptr);
            if (!screenDc) return;
            HDC tmpDc = CreateCompatibleDC(screenDc);
            BITMAPINFO bmi{};
            bmi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
            bmi.bmiHeader.biWidth = sw;
            bmi.bmiHeader.biHeight = -sh;
            bmi.bmiHeader.biPlanes = 1;
            bmi.bmiHeader.biBitCount = 32;
            bmi.bmiHeader.biCompression = BI_RGB;
            void* bits = nullptr;
            HBITMAP bmp = CreateDIBSection(screenDc, &bmi, DIB_RGB_COLORS, &bits, nullptr, 0);
            if (tmpDc && bmp && bits) {
                HGDIOBJ old = SelectObject(tmpDc, bmp);
                BitBlt(tmpDc, 0, 0, sw, sh, screenDc, x3, syTop, SRCCOPY);
                SelectObject(tmpDc, old);

                const auto* px = static_cast<const uint32_t*>(bits);
                const int pts[5][2] = {
                    {x1 - x3, 0}, {x2 - x3, 0}, {0, 0}, {x1 - x3, sh - 1}, {x2 - x3, sh - 1}};
                std::vector<COLORREF> cols;
                cols.reserve(5);
                for (const auto& pt : pts) {
                    const int cx = std::clamp(pt[0], 0, sw - 1);
                    const int cy = std::clamp(pt[1], 0, sh - 1);
                    const uint32_t bgra = px[cy * sw + cx];
                    cols.push_back(RGB((bgra >> 16) & 0xFF, (bgra >> 8) & 0xFF, bgra & 0xFF));
                }
                std::sort(cols.begin(), cols.end(), [](COLORREF c1, COLORREF c2) {
                    return ColorLuma(c1) < ColorLuma(c2);
                });
                bgColor = cols[cols.size() / 2];
                colorSampled = true;
            }
            if (bmp) DeleteObject(bmp);
            if (tmpDc) DeleteDC(tmpDc);
            ReleaseDC(nullptr, screenDc);
        }

        void Render() {
            if (!owner || !owner->gfx || !owner->wicFactory || !hwnd || !IsWindow(hwnd)) return;
            const int w = area.right - area.left;
            const int h = area.bottom - area.top;
            if (w <= 0 || h <= 0) return;

            ID2D1Factory1* d2dFac = owner->gfx->D2DFactory();
            if (!d2dFac) return;

            winrt::com_ptr<IWICBitmap> wicBmp;
            if (FAILED(owner->wicFactory->CreateBitmap(static_cast<UINT>(w), static_cast<UINT>(h),
                                                       GUID_WICPixelFormat32bppPBGRA, WICBitmapCacheOnLoad,
                                                       wicBmp.put())) || !wicBmp) {
                return;
            }

            const D2D1_RENDER_TARGET_PROPERTIES rtProps = D2D1::RenderTargetProperties(
                D2D1_RENDER_TARGET_TYPE_DEFAULT,
                D2D1::PixelFormat(DXGI_FORMAT_B8G8R8A8_UNORM, D2D1_ALPHA_MODE_PREMULTIPLIED), 96.0f, 96.0f);
            winrt::com_ptr<ID2D1RenderTarget> rt;
            if (FAILED(d2dFac->CreateWicBitmapRenderTarget(wicBmp.get(), rtProps, rt.put())) || !rt) {
                return;
            }

            const bool lightBg = ColorLuma(bgColor) > 0.55f;
            const D2D1_COLOR_F bgCol = D2D1::ColorF(
                GetRValue(bgColor) / 255.0f,
                GetGValue(bgColor) / 255.0f,
                GetBValue(bgColor) / 255.0f, 1.0f);

            rt->BeginDraw();
            rt->SetAntialiasMode(D2D1_ANTIALIAS_MODE_PER_PRIMITIVE);
            rt->Clear(bgCol);

            const float d = kCircleDiam * scale;
            const float r = d * 0.5f;
            const float gap = kCircleGap * scale;
            const float ox = (static_cast<float>(w) - (d * 3.0f + gap * 2.0f)) * 0.5f;
            const float oy = (static_cast<float>(h) - d) * 0.5f;

            const D2D1_COLOR_F activeFill[3] = {
                D2D1::ColorF(0xFF5F57, 1.0f),
                D2D1::ColorF(0xFEBC2E, 1.0f),
                D2D1::ColorF(0x28C840, 1.0f),
            };
            const D2D1_COLOR_F activeStroke[3] = {
                D2D1::ColorF(0xE0443E, 0.90f),
                D2D1::ColorF(0xDEA123, 0.90f),
                D2D1::ColorF(0x1AAB29, 0.90f),
            };
            const D2D1_COLOR_F inactiveFill = lightBg
                ? D2D1::ColorF(0xC8C8CC, 1.0f)
                : D2D1::ColorF(0x5A5A60, 1.0f);
            const D2D1_COLOR_F inactiveStroke = lightBg
                ? D2D1::ColorF(0x000000, 0.14f)
                : D2D1::ColorF(0xFFFFFF, 0.10f);

            ID2D1StrokeStyle* roundStyle = owner->roundStroke.get();

            for (int i = 0; i < 3; ++i) {
                const float cx = ox + static_cast<float>(i) * (d + gap) + r;
                const float cy = oy + r;
                const bool showColor = isActive || hover;
                winrt::com_ptr<ID2D1SolidColorBrush> fillB, strokeB;
                rt->CreateSolidColorBrush(showColor ? activeFill[i] : inactiveFill, fillB.put());
                rt->CreateSolidColorBrush(showColor ? activeStroke[i] : inactiveStroke, strokeB.put());
                if (fillB) {
                    rt->FillEllipse(D2D1::Ellipse(D2D1::Point2F(cx, cy), r, r), fillB.get());
                }
                if (strokeB) {
                    rt->DrawEllipse(D2D1::Ellipse(D2D1::Point2F(cx, cy), r - 0.35f * scale, r - 0.35f * scale),
                                    strokeB.get(), std::max(0.65f, 0.75f * scale));
                }
                if (hover) {
                    winrt::com_ptr<ID2D1SolidColorBrush> symB;
                    rt->CreateSolidColorBrush(D2D1::ColorF(0.0f, 0.0f, 0.0f, showColor ? 0.62f : 0.36f), symB.put());
                    if (symB) {
                        const float sw = std::max(1.1f, 1.35f * scale);
                        if (i == 0) {
                            const float o = 2.6f * scale;
                            rt->DrawLine(D2D1::Point2F(cx - o, cy - o), D2D1::Point2F(cx + o, cy + o),
                                         symB.get(), sw, roundStyle);
                            rt->DrawLine(D2D1::Point2F(cx + o, cy - o), D2D1::Point2F(cx - o, cy + o),
                                         symB.get(), sw, roundStyle);
                        } else if (i == 1) {
                            const float o = 3.1f * scale;
                            rt->DrawLine(D2D1::Point2F(cx - o, cy), D2D1::Point2F(cx + o, cy),
                                         symB.get(), sw, roundStyle);
                        } else {
                            const float o = 3.0f * scale;
                            rt->DrawLine(D2D1::Point2F(cx - o, cy), D2D1::Point2F(cx + o, cy),
                                         symB.get(), sw, roundStyle);
                            rt->DrawLine(D2D1::Point2F(cx, cy - o), D2D1::Point2F(cx, cy + o),
                                         symB.get(), sw, roundStyle);
                        }
                    }
                }
            }

            if (FAILED(rt->EndDraw())) return;

            if (bmpW != w || bmpH != h || !memDc || !dib) {
                ReleaseDib();
                HDC screenDc = GetDC(nullptr);
                if (!screenDc) return;
                BITMAPINFO bmi{};
                bmi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
                bmi.bmiHeader.biWidth = w;
                bmi.bmiHeader.biHeight = -h;
                bmi.bmiHeader.biPlanes = 1;
                bmi.bmiHeader.biBitCount = 32;
                bmi.bmiHeader.biCompression = BI_RGB;
                void* bits = nullptr;
                dib = CreateDIBSection(screenDc, &bmi, DIB_RGB_COLORS, &bits, nullptr, 0);
                if (dib && bits) {
                    memDc = CreateCompatibleDC(screenDc);
                    oldBmp = SelectObject(memDc, dib);
                    bmpW = w;
                    bmpH = h;
                }
                ReleaseDC(nullptr, screenDc);
            }
            if (!memDc || !dib) return;

            DIBSECTION ds{};
            if (GetObjectW(dib, sizeof(ds), &ds) != sizeof(ds) || !ds.dsBm.bmBits) return;
            if (FAILED(wicBmp->CopyPixels(nullptr, static_cast<UINT>(w * 4),
                                          static_cast<UINT>(w * h * 4),
                                          static_cast<BYTE*>(ds.dsBm.bmBits)))) {
                return;
            }

            HDC screenDc = GetDC(nullptr);
            POINT dstPt{area.left, area.top};
            SIZE sz{w, h};
            POINT srcPt{0, 0};
            BLENDFUNCTION bf{};
            bf.BlendOp = AC_SRC_OVER;
            bf.SourceConstantAlpha = 255;
            bf.AlphaFormat = AC_SRC_ALPHA;
            UpdateLayeredWindow(hwnd, screenDc, &dstPt, &sz, memDc, &srcPt, 0, &bf, ULW_ALPHA);
            if (screenDc) ReleaseDC(nullptr, screenDc);
        }

        void Place(bool activeWin, const std::vector<WinZRect>& zOrder) {
            if (!owner || !hwnd || !IsWindow(hwnd)) return;
            if (!IsWindowEligible(target, owner->myPid) || IsIconic(target)) {
                Hide();
                return;
            }

            RECT fr{};
            if (!GetWindowFrameRect(target, fr)) {
                Hide();
                return;
            }

            const float dpi = QueryDpiScaleForWindow(target);
            scale = dpi;

            RECT cb{};
            DwmGetWindowAttribute(target, DWMWA_CAPTION_BUTTON_BOUNDS, &cb, sizeof(cb));
            wchar_t cls[128]{};
            GetClassNameW(target, cls, ARRAYSIZE(cls));
            const bool zoomed = IsZoomed(target) != FALSE;
            const bool hasClassicMenuBar = GetMenu(target) != nullptr;
            const bool isChromeWidget = (wcscmp(cls, L"Chrome_WidgetWin_1") == 0);
            const bool isBrowser =
                exeName == L"chrome" || exeName == L"msedge" || exeName == L"brave" ||
                exeName == L"vivaldi" || exeName == L"opera" || exeName == L"firefox";
            const bool isCompactElectron =
                exeName == L"discord" || exeName == L"spotify" || exeName == L"steamwebhelper" ||
                exeName == L"epicgameslauncher" || exeName == L"eadesktop" || exeName == L"battle.net" ||
                exeName == L"riotclientux" || exeName == L"ubisoftconnect";
            const bool isWin11Modern =
                wcscmp(cls, L"WinUIDesktopWin32WindowClass") == 0 ||
                wcscmp(cls, L"ApplicationFrameWindow") == 0 ||
                wcscmp(cls, L"CASCADIA_HOSTING_WINDOW_CLASS") == 0 ||
                wcscmp(cls, L"CabinetWClass") == 0;

            const int rightMargin = zoomed ? 1 : std::max(2, static_cast<int>(3.0f * dpi));
            int w = 0;
            int hh = 0;
            if (hasClassicMenuBar) {
                w = static_cast<int>(122.0f * dpi);
                hh = static_cast<int>(22.0f * dpi);
            } else if (isCompactElectron) {
                w = static_cast<int>(86.0f * dpi);
                hh = static_cast<int>(28.0f * dpi);
            } else if (isChromeWidget && !isBrowser) {
                w = static_cast<int>(106.0f * dpi);
                hh = static_cast<int>(30.0f * dpi);
            } else if (isChromeWidget || isBrowser) {
                w = static_cast<int>(124.0f * dpi);
                hh = static_cast<int>(35.0f * dpi);
            } else if (isWin11Modern) {
                w = static_cast<int>(124.0f * dpi);
                hh = (wcscmp(cls, L"CabinetWClass") == 0)
                         ? static_cast<int>(31.0f * dpi)
                         : static_cast<int>(33.0f * dpi);
            } else {
                const int dwmW = (cb.right > cb.left) ? (cb.right - cb.left) : 0;
                const int dwmH = (cb.bottom > cb.top) ? (cb.bottom - cb.top) : 0;
                w = dwmW > static_cast<int>(75.0f * dpi)
                        ? std::min(static_cast<int>(130.0f * dpi), dwmW + static_cast<int>(2.0f * dpi))
                        : static_cast<int>(120.0f * dpi);
                hh = std::clamp(dwmH, static_cast<int>(28.0f * dpi), static_cast<int>(34.0f * dpi));
            }

            const int left = std::max(static_cast<int>(fr.left + 40), static_cast<int>(fr.right - w - rightMargin));
            const RECT a{left, fr.top + 1, std::max(left + 40, static_cast<int>(fr.right - rightMargin)), fr.top + 1 + hh};

            if ((a.right - a.left) < 40 || (a.bottom - a.top) < 14 || (fr.right - fr.left) < 260) {
                Hide();
                return;
            }
            if (IsOccludedByWindowAbove(target, a, zOrder, activeWin)) {
                Hide();
                return;
            }

            if (hover) {
                POINT mp{};
                GetCursorPos(&mp);
                if (!PtInRect(&a, mp)) hover = false;
            }

            const ULONGLONG now = GetTickCount64();
            const bool readyToSample = (now - createdMs) >= 120ULL;
            const bool sizeChanged = visibleNow &&
                ((a.right - a.left) != (area.right - area.left) || (a.bottom - a.top) != (area.bottom - area.top));
            const bool needResample = (!colorSampled && readyToSample) || sizeChanged;
            const bool dueDeferredResample = visibleNow && pendingResamples > 0 && now >= resampleAtMs;
            const bool same = visibleNow &&
                a.left == area.left && a.top == area.top && a.right == area.right && a.bottom == area.bottom &&
                activeWin == isActive && !needResample && !dueDeferredResample;
            if (same) return;

            const bool onlyMoved = visibleNow && !sizeChanged && activeWin == isActive && !needResample && !dueDeferredResample;
            const bool firstSample = (!colorSampled && readyToSample);
            area = a;
            isActive = activeWin;

            bool bgChanged = false;
            if (needResample && readyToSample) {
                const COLORREF prevBg = bgColor;
                SampleTitleBarColor(a, dpi);
                bgChanged = (bgColor != prevBg);
                if (firstSample) {
                    ScheduleResample(220ULL, 1);
                }
            } else if (dueDeferredResample) {
                const COLORREF prevBg = bgColor;
                SampleTitleBarColor(a, dpi);
                bgChanged = (bgColor != prevBg);
                --pendingResamples;
                if (pendingResamples > 0) {
                    resampleAtMs = now + 260ULL;
                }
            }

            if (!visibleNow) {
                Render();
                visibleNow = true;
                ShowWindow(hwnd, SW_SHOWNOACTIVATE);
                SetWindowPos(hwnd, HWND_TOPMOST, a.left, a.top, a.right - a.left, a.bottom - a.top,
                             SWP_NOACTIVATE | SWP_NOOWNERZORDER);
            } else {
                SetWindowPos(hwnd, HWND_TOPMOST, a.left, a.top, a.right - a.left, a.bottom - a.top,
                             SWP_NOACTIVATE | SWP_NOOWNERZORDER);
                if (!onlyMoved || bgChanged) Render();
            }
        }
    };

    HINSTANCE hInst = nullptr;
    GraphicsDevice* gfx = nullptr;
    winrt::com_ptr<IWICImagingFactory> wicFactory;
    winrt::com_ptr<ID2D1StrokeStyle> roundStroke;
    HWND hostHwnd = nullptr;
    DWORD myPid = GetCurrentProcessId();
    bool enabled = false;
    bool paused = false;
    bool defaultDark = true;
    bool closing = false;
    bool movingWindow = false;
    HWND active = nullptr;
    HWND movingHwnd = nullptr;
    HWINEVENTHOOK hookSys = nullptr;
    HWINEVENTHOOK hookObj = nullptr;
    HWINEVENTHOOK hookLoc = nullptr;
    ULONGLONG burstUntilMs = 0;
    ULONGLONG moveStartedMs = 0;
    UINT currentIntervalMs = kIdleIntervalMs;
    int tickCount = 0;
    std::vector<WinZRect> cachedZ;
    std::unordered_map<HWND, std::unique_ptr<Overlay>> overlays;

    static Impl* s_activeInstance;

    void SetTimerInterval(UINT ms) {
        if (!hostHwnd || !IsWindow(hostHwnd)) return;
        if (currentIntervalMs != ms) {
            currentIntervalMs = ms;
            SetTimer(hostHwnd, kTimerSync, ms, nullptr);
        }
    }

    void Burst(ULONGLONG ms = 700ULL) {
        burstUntilMs = GetTickCount64() + ms;
        if (enabled && !paused && !closing && !movingWindow) {
            SetTimerInterval(40);
        }
    }

    void StopMoveHook() {
        if (hookLoc) {
            UnhookWinEvent(hookLoc);
            hookLoc = nullptr;
        }
    }

    void StartMoveHook(HWND hwnd) {
        StopMoveHook();
        DWORD pid = 0;
        GetWindowThreadProcessId(hwnd, &pid);
        if (pid == 0 || pid == myPid) return;
        hookLoc = SetWinEventHook(EVENT_OBJECT_LOCATIONCHANGE, EVENT_OBJECT_LOCATIONCHANGE,
                                  nullptr, &Impl::WinEventProc, pid, 0, WINEVENT_OUTOFCONTEXT);
    }

    void InstallHooks() {
        if (!hookSys) {
            hookSys = SetWinEventHook(EVENT_SYSTEM_FOREGROUND, EVENT_SYSTEM_MINIMIZEEND,
                                      nullptr, &Impl::WinEventProc, 0, 0, WINEVENT_OUTOFCONTEXT);
        }
        if (!hookObj) {
            hookObj = SetWinEventHook(EVENT_OBJECT_CREATE, EVENT_OBJECT_HIDE,
                                      nullptr, &Impl::WinEventProc, 0, 0, WINEVENT_OUTOFCONTEXT);
        }
    }

    void RemoveHooks() {
        if (hookSys) {
            UnhookWinEvent(hookSys);
            hookSys = nullptr;
        }
        if (hookObj) {
            UnhookWinEvent(hookObj);
            hookObj = nullptr;
        }
        StopMoveHook();
    }

    void RefreshZOrder() {
        cachedZ.clear();
        EnumZCtx ctx{myPid, &cachedZ};
        EnumWindows(&EnumZProc, reinterpret_cast<LPARAM>(&ctx));
    }

    void ClearOverlays() {
        movingWindow = false;
        movingHwnd = nullptr;
        StopMoveHook();
        for (auto& kv : overlays) {
            if (kv.second) kv.second->Destroy();
        }
        overlays.clear();
    }

    void EnsureOverlay(HWND h) {
        if (!enabled || paused || closing) return;
        if (overlays.count(h) > 0 || !IsWindowEligible(h, myPid)) return;

        DWORD pid = 0;
        GetWindowThreadProcessId(h, &pid);
        auto ov = std::make_unique<Overlay>();
        ov->owner = this;
        ov->target = h;
        ov->exeName = QueryProcessBaseNameLower(pid);
        ov->createdMs = GetTickCount64();
        ov->bgColor = GuessDefaultTitleColor(h, defaultDark);
        SetLastError(ERROR_SUCCESS);
        ov->isElevatedTarget = (!PostMessageW(h, WM_NULL, 0, 0) && GetLastError() == ERROR_ACCESS_DENIED);

        DWORD exStyle = WS_EX_LAYERED | WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE | WS_EX_TOPMOST;
        if (ov->isElevatedTarget) exStyle |= WS_EX_TRANSPARENT;
        ov->hwnd = CreateWindowExW(exStyle, kOverlayClass, L"MacDockMacBtn", WS_POPUP,
                                   -30000, -30000, 1, 1, nullptr, nullptr, hInst, ov.get());
        if (!ov->hwnd) return;
        Overlay* raw = ov.get();
        overlays[h] = std::move(ov);
        raw->Place(h == active, cachedZ);
    }

    void RemoveOverlay(HWND h) {
        if (h == movingHwnd) {
            movingWindow = false;
            movingHwnd = nullptr;
            StopMoveHook();
        }
        auto it = overlays.find(h);
        if (it == overlays.end()) return;
        if (it->second) it->second->Destroy();
        overlays.erase(it);
    }

    void ScanAllWindows() {
        std::vector<HWND> wins;
        EnumWindows([](HWND h, LPARAM lp) -> BOOL {
            if (IsWindowVisible(h)) {
                reinterpret_cast<std::vector<HWND>*>(lp)->push_back(h);
            }
            return TRUE;
        }, reinterpret_cast<LPARAM>(&wins));
        for (HWND h : wins) {
            if (overlays.count(h) == 0 && IsWindowEligible(h, myPid)) {
                EnsureOverlay(h);
            }
        }
    }

    void UpdateForeground(HWND fg) {
        if (fg) {
            DWORD pid = 0;
            GetWindowThreadProcessId(fg, &pid);
            if (pid == myPid) return;
            wchar_t cls[96]{};
            if (GetClassNameW(fg, cls, ARRAYSIZE(cls)) > 0) {
                if (wcscmp(cls, L"MultitaskingViewFrame") == 0 ||
                    wcscmp(cls, L"TaskSwitcherWnd") == 0 ||
                    wcscmp(cls, L"XamlExplorerHostIslandWindow") == 0) {
                    return;
                }
            }
        }
        if (fg == active) return;
        HWND old = active;
        active = fg;
        RefreshZOrder();
        if (old) {
            if (auto it = overlays.find(old); it != overlays.end() && it->second) {
                it->second->ScheduleResample(180ULL, 2);
                it->second->Place(false, cachedZ);
            }
        }
        if (fg) {
            if (overlays.count(fg) == 0) EnsureOverlay(fg);
            if (auto it = overlays.find(fg); it != overlays.end() && it->second) {
                it->second->ScheduleResample(180ULL, 2);
                it->second->Place(true, cachedZ);
            }
        }
        Burst(850ULL);
    }

    void SyncRunningState() {
        if (!hostHwnd || !IsWindow(hostHwnd)) return;
        if (!enabled || paused || closing) {
            KillTimer(hostHwnd, kTimerSync);
            RemoveHooks();
            if (!enabled || closing) {
                ClearOverlays();
            } else {
                movingWindow = false;
                movingHwnd = nullptr;
                StopMoveHook();
                for (auto& kv : overlays) {
                    if (kv.second) kv.second->Hide();
                }
            }
            return;
        }

        InstallHooks();
        HWND fg = GetForegroundWindow();
        if (fg) {
            DWORD pid = 0;
            GetWindowThreadProcessId(fg, &pid);
            if (pid != myPid) active = fg;
        }
        ScanAllWindows();
        RefreshZOrder();
        for (auto& kv : overlays) {
            if (kv.second) kv.second->Place(kv.first == active, cachedZ);
        }
        currentIntervalMs = kIdleIntervalMs;
        SetTimer(hostHwnd, kTimerSync, currentIntervalMs, nullptr);
    }

    void OnSyncTick() {
        if (!enabled || paused || closing) return;
        ++tickCount;
        const ULONGLONG now = GetTickCount64();

        if (movingWindow) {
            const bool dead = !movingHwnd || !IsWindow(movingHwnd) || !IsWindowVisible(movingHwnd);
            const bool released = (now - moveStartedMs) > 1500ULL &&
                                  (GetAsyncKeyState(VK_LBUTTON) & 0x8000) == 0 &&
                                  (GetAsyncKeyState(VK_LEFT) & 0x8000) == 0 &&
                                  (GetAsyncKeyState(VK_UP) & 0x8000) == 0 &&
                                  (GetAsyncKeyState(VK_RIGHT) & 0x8000) == 0 &&
                                  (GetAsyncKeyState(VK_DOWN) & 0x8000) == 0;
            if (dead || released) {
                movingWindow = false;
                movingHwnd = nullptr;
                StopMoveHook();
            }
        }
        if (!movingWindow && currentIntervalMs != kIdleIntervalMs && now > burstUntilMs) {
            SetTimerInterval(kIdleIntervalMs);
        }

        bool fgChanged = false;
        if (HWND fg = GetForegroundWindow()) {
            DWORD pid = 0;
            GetWindowThreadProcessId(fg, &pid);
            if (pid != myPid && fg != active) {
                UpdateForeground(fg);
                fgChanged = true;
            }
        }
        if (!movingWindow && currentIntervalMs == kIdleIntervalMs && (tickCount % 4) == 0) {
            ScanAllWindows();
        }
        if (!fgChanged && ((tickCount % 2) == 0 || cachedZ.empty())) {
            RefreshZOrder();
        }

        std::vector<HWND> toRemove;
        for (auto& kv : overlays) {
            if (!kv.second || !IsWindow(kv.first) || !IsWindowVisible(kv.first)) {
                toRemove.push_back(kv.first);
            } else {
                kv.second->Place(kv.first == active, cachedZ);
            }
        }
        for (HWND h : toRemove) RemoveOverlay(h);
    }

    static void CALLBACK WinEventProc(HWINEVENTHOOK, DWORD ev, HWND hwnd, LONG idObj, LONG idChild, DWORD, DWORD) {
        Impl* self = s_activeInstance;
        if (!self || idObj != OBJID_WINDOW || idChild != CHILDID_SELF || !hwnd || self->closing || self->paused || !self->enabled) {
            return;
        }
        if (ev == EVENT_OBJECT_LOCATIONCHANGE) {
            if (auto it = self->overlays.find(hwnd); it != self->overlays.end() && it->second) {
                it->second->Place(hwnd == self->active, self->cachedZ);
            }
            return;
        }
        switch (ev) {
            case EVENT_SYSTEM_FOREGROUND:
                self->UpdateForeground(hwnd);
                break;
            case EVENT_SYSTEM_MOVESIZESTART:
                self->movingWindow = true;
                self->movingHwnd = hwnd;
                self->moveStartedMs = GetTickCount64();
                self->StartMoveHook(hwnd);
                self->SetTimerInterval(30);
                if (auto it = self->overlays.find(hwnd); it != self->overlays.end() && it->second) {
                    it->second->Place(hwnd == self->active, self->cachedZ);
                }
                break;
            case EVENT_SYSTEM_MOVESIZEEND:
                self->movingWindow = false;
                self->movingHwnd = nullptr;
                self->StopMoveHook();
                self->RefreshZOrder();
                if (auto it = self->overlays.find(hwnd); it != self->overlays.end() && it->second) {
                    it->second->ScheduleResample(180ULL, 2);
                    it->second->Place(hwnd == self->active, self->cachedZ);
                }
                self->Burst(750ULL);
                break;
            case EVENT_SYSTEM_MINIMIZESTART:
            case EVENT_SYSTEM_MINIMIZEEND:
                if (auto it = self->overlays.find(hwnd); it != self->overlays.end() && it->second) {
                    it->second->ScheduleResample(180ULL, 2);
                    it->second->Place(hwnd == self->active, self->cachedZ);
                }
                self->Burst(750ULL);
                break;
            case EVENT_OBJECT_CREATE:
            case EVENT_OBJECT_SHOW:
                self->EnsureOverlay(hwnd);
                break;
            case EVENT_OBJECT_DESTROY:
            case EVENT_OBJECT_HIDE:
                self->RemoveOverlay(hwnd);
                break;
        }
    }

    static LRESULT CALLBACK HostWndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
        if (msg == WM_NCCREATE) {
            auto* cs = reinterpret_cast<CREATESTRUCTW*>(lParam);
            SetWindowLongPtrW(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(cs->lpCreateParams));
            return TRUE;
        }
        if (auto* self = reinterpret_cast<Impl*>(GetWindowLongPtrW(hwnd, GWLP_USERDATA))) {
            if (msg == WM_TIMER && wParam == kTimerSync) {
                self->OnSyncTick();
                return 0;
            }
        }
        return DefWindowProcW(hwnd, msg, wParam, lParam);
    }

    static LRESULT CALLBACK OverlayWndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
        if (msg == WM_NCCREATE) {
            auto* cs = reinterpret_cast<CREATESTRUCTW*>(lParam);
            SetWindowLongPtrW(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(cs->lpCreateParams));
            return TRUE;
        }
        auto* ov = reinterpret_cast<Overlay*>(GetWindowLongPtrW(hwnd, GWLP_USERDATA));
        if (!ov || !ov->owner) return DefWindowProcW(hwnd, msg, wParam, lParam);

        switch (msg) {
            case WM_MOUSEACTIVATE:
                return MA_NOACTIVATE;
            case WM_MOUSEMOVE: {
                TRACKMOUSEEVENT tme{sizeof(tme), TME_LEAVE, hwnd, 0};
                TrackMouseEvent(&tme);
                if (!ov->hover) {
                    ov->hover = true;
                    ov->Render();
                }
                return 0;
            }
            case WM_MOUSELEAVE:
                if (ov->hover) {
                    ov->hover = false;
                    ov->Render();
                }
                return 0;
            case WM_LBUTTONUP: {
                const float lx = static_cast<float>(GET_X_LPARAM(lParam));
                const float ly = static_cast<float>(GET_Y_LPARAM(lParam));
                const int hit = HitTestLights(lx, ly, ov->area, ov->scale);
                if (hit == 0) {
                    PostMessageW(ov->target, WM_SYSCOMMAND, SC_CLOSE, 0);
                } else if (hit == 1) {
                    PostMessageW(ov->target, WM_SYSCOMMAND, SC_MINIMIZE, 0);
                } else if (hit == 2) {
                    RECT fr{};
                    bool isMax = IsZoomed(ov->target) != FALSE;
                    if (!isMax && GetWindowFrameRect(ov->target, fr)) {
                        HMONITOR mon = MonitorFromWindow(ov->target, MONITOR_DEFAULTTONEAREST);
                        MONITORINFO mi{sizeof(mi)};
                        if (mon && GetMonitorInfoW(mon, &mi)) {
                            isMax = (fr.left <= mi.rcWork.left + 2 && fr.top <= mi.rcWork.top + 2 &&
                                     fr.right >= mi.rcWork.right - 2 && fr.bottom >= mi.rcWork.bottom - 2);
                        }
                    }
                    PostMessageW(ov->target, WM_SYSCOMMAND, isMax ? SC_RESTORE : SC_MAXIMIZE, 0);
                }
                if (hit >= 0) ov->owner->Burst();
                return 0;
            }
            default:
                break;
        }
        return DefWindowProcW(hwnd, msg, wParam, lParam);
    }
};

MacWindowButtons::Impl* MacWindowButtons::Impl::s_activeInstance = nullptr;

MacWindowButtons::MacWindowButtons() = default;
MacWindowButtons::~MacWindowButtons() { Shutdown(); }

void MacWindowButtons::Initialize(HINSTANCE hInst, GraphicsDevice& gfx) {
    Shutdown();
    m_impl = std::make_unique<Impl>();
    m_impl->hInst = hInst;
    m_impl->gfx = &gfx;
    CoCreateInstance(CLSID_WICImagingFactory, nullptr, CLSCTX_INPROC_SERVER,
                     IID_PPV_ARGS(m_impl->wicFactory.put()));
    if (ID2D1Factory1* d2dFac = gfx.D2DFactory()) {
        d2dFac->CreateStrokeStyle(
            D2D1::StrokeStyleProperties(D2D1_CAP_STYLE_ROUND, D2D1_CAP_STYLE_ROUND,
                                        D2D1_CAP_STYLE_ROUND, D2D1_LINE_JOIN_ROUND),
            nullptr, 0, m_impl->roundStroke.put());
    }
    Impl::s_activeInstance = m_impl.get();

    WNDCLASSEXW wcHost{};
    wcHost.cbSize = sizeof(wcHost);
    wcHost.hInstance = hInst;
    wcHost.lpfnWndProc = &Impl::HostWndProc;
    wcHost.lpszClassName = kHostClass;
    RegisterClassExW(&wcHost);

    WNDCLASSEXW wcOv{};
    wcOv.cbSize = sizeof(wcOv);
    wcOv.hInstance = hInst;
    wcOv.lpfnWndProc = &Impl::OverlayWndProc;
    wcOv.hCursor = LoadCursorW(nullptr, IDC_ARROW);
    wcOv.lpszClassName = kOverlayClass;
    RegisterClassExW(&wcOv);

    m_impl->hostHwnd = CreateWindowExW(WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE, kHostClass,
                                       L"MacDockMacBtnHost", WS_POPUP, -30000, -30000, 1, 1,
                                       nullptr, nullptr, hInst, m_impl.get());
}

void MacWindowButtons::SetEnabled(bool enabled) {
    if (!m_impl) return;
    if (m_impl->enabled == enabled) return;
    m_impl->enabled = enabled;
    m_impl->SyncRunningState();
}

void MacWindowButtons::SetPaused(bool paused) {
    if (!m_impl) return;
    if (m_impl->paused == paused) return;
    m_impl->paused = paused;
    m_impl->SyncRunningState();
}

void MacWindowButtons::SetTheme(const Theme& theme) {
    if (!m_impl) return;
    m_impl->defaultDark = theme.dark;
    for (auto& kv : m_impl->overlays) {
        if (kv.second) {
            kv.second->ScheduleResample(180ULL, 2);
            if (kv.second->visibleNow) kv.second->Place(kv.first == m_impl->active, m_impl->cachedZ);
        }
    }
    m_impl->Burst(750ULL);
}

void MacWindowButtons::Shutdown() {
    if (!m_impl) return;
    m_impl->closing = true;
    m_impl->SyncRunningState();
    if (m_impl->hostHwnd && IsWindow(m_impl->hostHwnd)) {
        DestroyWindow(m_impl->hostHwnd);
        m_impl->hostHwnd = nullptr;
    }
    if (Impl::s_activeInstance == m_impl.get()) Impl::s_activeInstance = nullptr;
    m_impl.reset();
}

#endif
