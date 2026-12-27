#pragma once

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <filesystem>
#include <string>
#include <vector>

#ifdef _WIN32
#include <d2d1_1.h>
#include <dwrite.h>
#include <wincodec.h>
#include <windows.h>
#include <winrt/base.h>

#include "app/Theme.h"
#include "render/FontManager.h"
#include "render/GraphicsDevice.h"
#include "render/LiquidGlass.h"
#include "shell/PeripheralBattery.h"
#endif

namespace dock_drop_logic {

inline constexpr const wchar_t* kDragShortcutTipText =
    L"Fija la app directamente desde Launchpad o desde el menú.";

inline std::wstring ToLowerAsciiOrWide(const std::wstring& s) {
    std::wstring out = s;
    for (wchar_t& c : out) {
        if (c >= L'A' && c <= L'Z') c = static_cast<wchar_t>(c - L'A' + L'a');
        else if (c == L'/') c = L'\\';
    }
    return out;
}

inline bool EndsWithExt(const std::wstring& low, const wchar_t* ext) {
    const size_t n = std::char_traits<wchar_t>::length(ext);
    return low.size() >= n && low.compare(low.size() - n, n, ext) == 0;
}

// 判定拖入路径是否为软件可执行文件或快捷图标（触发非模态悬浮引导提示）
inline bool IsSoftwareOrShortcutDropPath(const std::wstring& path) {
    if (path.empty()) return false;
    const std::wstring low = ToLowerAsciiOrWide(path);
    return EndsWithExt(low, L".lnk") || EndsWithExt(low, L".url") ||
           EndsWithExt(low, L".appref-ms") || EndsWithExt(low, L".exe") ||
           EndsWithExt(low, L".msi") || EndsWithExt(low, L".bat") ||
           EndsWithExt(low, L".cmd");
}

// 判定拖入路径是否为快捷方式图标（尤其是桌面快捷图标，避免将易失效的桌面 .lnk 直接钉入程序坞）
inline bool IsShortcutFileDropPath(const std::wstring& path) {
    if (path.empty()) return false;
    const std::wstring low = ToLowerAsciiOrWide(path);
    if (EndsWithExt(low, L".lnk") || EndsWithExt(low, L".url") || EndsWithExt(low, L".appref-ms")) {
        return true;
    }
    if ((low.find(L"\\desktop\\") != std::wstring::npos || low.find(L"\\桌面\\") != std::wstring::npos) &&
        IsSoftwareOrShortcutDropPath(low)) {
        return true;
    }
    return false;
}

inline bool AnySoftwareOrShortcutDrop(const std::vector<std::wstring>& paths) {
    for (const auto& p : paths) {
        if (IsSoftwareOrShortcutDropPath(p)) return true;
    }
    return false;
}

}  // namespace dock_drop_logic

#ifdef _WIN32

// 非模态、鼠标穿透（WS_EX_TRANSPARENT | WS_EX_NOACTIVATE）液态玻璃悬浮提示胶囊：
// • 零弹窗确认、零抢焦点、点击完全穿透，3.8 秒平滑渐隐后自动释放全部位图内存（空闲 0 字节开销）。
class DockFloatingTipWindow {
public:
    DockFloatingTipWindow() = default;
    DockFloatingTipWindow(const DockFloatingTipWindow&) = delete;
    DockFloatingTipWindow& operator=(const DockFloatingTipWindow&) = delete;
    ~DockFloatingTipWindow() { Shutdown(); }

    void Initialize(HINSTANCE hInst, GraphicsDevice& gfx) {
        m_hInst = hInst;
        m_gfx = &gfx;
        WNDCLASSEXW wc{};
        wc.cbSize = sizeof(wc);
        wc.hInstance = hInst;
        wc.lpfnWndProc = &DockFloatingTipWindow::WndProc;
        wc.lpszClassName = kClassName;
        RegisterClassExW(&wc);
    }

    void Shutdown() {
        if (m_hwnd) {
            KillTimer(m_hwnd, kTimerTick);
            DestroyWindow(m_hwnd);
            m_hwnd = nullptr;
        }
        ReleaseDib();
        m_visible = false;
    }

    bool IsVisible() const { return m_visible && m_hwnd && IsWindowVisible(m_hwnd) != FALSE; }
    const std::wstring& CurrentText() const { return m_text; }
    uint32_t ShowCount() const { return m_showCount; }

    void ShowTip(const std::wstring& text, HMONITOR targetMonitor, const std::wstring& dockPos,
                 float dockIconSizeDip, float dockMarginDip, const Theme& theme, bool useAppleFont) {
        if (!m_hInst || !m_gfx || text.empty()) return;
        EnsureHwnd();
        if (!m_hwnd) return;

        HMONITOR mon = targetMonitor ? targetMonitor : MonitorFromPoint(POINT{0, 0}, MONITOR_DEFAULTTOPRIMARY);
        MONITORINFO mi{sizeof(mi)};
        if (!GetMonitorInfoW(mon, &mi)) {
            mi.rcMonitor = {0, 0, 1920, 1080};
            mi.rcWork = mi.rcMonitor;
        }
        UINT dpiX = 96, dpiY = 96;
        if (FAILED(GetDpiForMonitor(mon, MDT_EFFECTIVE_DPI, &dpiX, &dpiY)) || dpiX == 0) {
            dpiX = 96;
        }
        const float s = static_cast<float>(dpiX) / 96.0f;

        m_text = text;
        if (!RenderPillBitmap(text, s, theme, useAppleFont)) return;

        const int monW = mi.rcMonitor.right - mi.rcMonitor.left;
        const int monH = mi.rcMonitor.bottom - mi.rcMonitor.top;
        const int dockSpanPx = static_cast<int>(std::lround((dockIconSizeDip + dockMarginDip + 36.0f) * s));

        int winX = mi.rcMonitor.left + (monW - m_bmpW) / 2;
        int winY = mi.rcMonitor.bottom - dockSpanPx - m_bmpH;
        if (dockPos == L"top") {
            winY = mi.rcMonitor.top + dockSpanPx + static_cast<int>(std::lround(28.0f * s));
        } else if (dockPos == L"left") {
            winX = mi.rcMonitor.left + dockSpanPx;
            winY = mi.rcMonitor.top + (monH - m_bmpH) / 2;
        } else if (dockPos == L"right") {
            winX = mi.rcMonitor.right - dockSpanPx - m_bmpW;
            winY = mi.rcMonitor.top + (monH - m_bmpH) / 2;
        }
        winX = std::clamp<int>(winX, mi.rcMonitor.left + 8, std::max<int>(mi.rcMonitor.left + 8, mi.rcMonitor.right - m_bmpW - 8));
        winY = std::clamp<int>(winY, mi.rcMonitor.top + 36, std::max<int>(mi.rcMonitor.top + 36, mi.rcMonitor.bottom - m_bmpH - 12));

        m_winPt = {winX, winY};
        m_startTickMs = GetTickCount64();
        m_fadeInMs = 0;
        m_holdDurationMs = kHoldDurationMs;
        m_visible = true;
        ++m_showCount;

        CommitLayeredAlpha(245);
        SetWindowPos(m_hwnd, HWND_TOPMOST, winX, winY, m_bmpW, m_bmpH,
                     SWP_NOACTIVATE | SWP_SHOWWINDOW);
        SetTimer(m_hwnd, kTimerTick, 30, nullptr);
    }

    void ShowPeripheralCard(const PeripheralBatteryInfo& info, HMONITOR targetMonitor,
                            const Theme& theme, bool useAppleFont) {
        if (!m_hInst || !m_gfx) return;
        EnsureHwnd();
        if (!m_hwnd) return;

        HMONITOR mon = targetMonitor ? targetMonitor : MonitorFromPoint(POINT{0, 0}, MONITOR_DEFAULTTOPRIMARY);
        MONITORINFO mi{sizeof(mi)};
        if (!GetMonitorInfoW(mon, &mi)) {
            mi.rcMonitor = {0, 0, 1920, 1080};
            mi.rcWork = mi.rcMonitor;
        }
        UINT dpiX = 96, dpiY = 96;
        if (FAILED(GetDpiForMonitor(mon, MDT_EFFECTIVE_DPI, &dpiX, &dpiY)) || dpiX == 0) {
            dpiX = 96;
        }
        const float s = static_cast<float>(dpiX) / 96.0f;

        m_text = info.name;
        if (!RenderPeripheralCardBitmap(info, s, theme, useAppleFont)) return;

        const int monW = mi.rcMonitor.right - mi.rcMonitor.left;
        int winX = mi.rcMonitor.left + (monW - m_bmpW) / 2;
        int winY = mi.rcMonitor.top + static_cast<int>(std::lround(42.0f * s));
        winX = std::clamp<int>(winX, mi.rcMonitor.left + 8,
                               std::max<int>(mi.rcMonitor.left + 8, mi.rcMonitor.right - m_bmpW - 8));
        winY = std::clamp<int>(winY, mi.rcMonitor.top + 8,
                               std::max<int>(mi.rcMonitor.top + 8, mi.rcMonitor.bottom - m_bmpH - 12));

        m_winPt = {winX, winY};
        m_startTickMs = GetTickCount64();
        m_fadeInMs = 180;
        m_holdDurationMs = 4200;
        m_visible = true;
        ++m_showCount;

        CommitLayeredAlpha(20);
        SetWindowPos(m_hwnd, HWND_TOPMOST, winX, winY, m_bmpW, m_bmpH,
                     SWP_NOACTIVATE | SWP_SHOWWINDOW);
        SetTimer(m_hwnd, kTimerTick, 16, nullptr);
    }

    void ShowTopAlert(const std::wstring& text, HMONITOR targetMonitor, const Theme& theme,
                      bool useAppleFont, uint32_t accentRgb = 0x30D158) {
        if (!m_hInst || !m_gfx || text.empty()) return;
        EnsureHwnd();
        if (!m_hwnd) return;

        HMONITOR mon = targetMonitor ? targetMonitor : MonitorFromPoint(POINT{0, 0}, MONITOR_DEFAULTTOPRIMARY);
        MONITORINFO mi{sizeof(mi)};
        if (!GetMonitorInfoW(mon, &mi)) {
            mi.rcMonitor = {0, 0, 1920, 1080};
            mi.rcWork = mi.rcMonitor;
        }
        UINT dpiX = 96, dpiY = 96;
        if (FAILED(GetDpiForMonitor(mon, MDT_EFFECTIVE_DPI, &dpiX, &dpiY)) || dpiX == 0) {
            dpiX = 96;
        }
        const float s = static_cast<float>(dpiX) / 96.0f;

        m_text = text;
        if (!RenderPillBitmap(text, s, theme, useAppleFont, true, accentRgb)) return;

        const int monW = mi.rcMonitor.right - mi.rcMonitor.left;
        int winX = mi.rcMonitor.left + (monW - m_bmpW) / 2;
        int winY = mi.rcMonitor.top + static_cast<int>(std::lround(42.0f * s));
        winX = std::clamp<int>(winX, mi.rcMonitor.left + 8,
                               std::max<int>(mi.rcMonitor.left + 8, mi.rcMonitor.right - m_bmpW - 8));
        winY = std::clamp<int>(winY, mi.rcMonitor.top + 8,
                               std::max<int>(mi.rcMonitor.top + 8, mi.rcMonitor.bottom - m_bmpH - 12));

        m_winPt = {winX, winY};
        m_startTickMs = GetTickCount64();
        m_fadeInMs = 0;
        m_holdDurationMs = kHoldDurationMs;
        m_visible = true;
        ++m_showCount;

        CommitLayeredAlpha(245);
        SetWindowPos(m_hwnd, HWND_TOPMOST, winX, winY, m_bmpW, m_bmpH,
                     SWP_NOACTIVATE | SWP_SHOWWINDOW);
        SetTimer(m_hwnd, kTimerTick, 30, nullptr);
    }

private:
    static constexpr wchar_t kClassName[] = L"MacDockFloatingTipWnd";
    static constexpr UINT_PTR kTimerTick = 1;
    static constexpr uint64_t kHoldDurationMs = 3400;
    static constexpr uint64_t kFadeOutDurationMs = 420;

    void EnsureHwnd() {
        if (m_hwnd && IsWindow(m_hwnd)) return;
        m_hwnd = CreateWindowExW(
            WS_EX_LAYERED | WS_EX_TRANSPARENT | WS_EX_TOPMOST | WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE,
            kClassName, L"MacDockFloatingTip", WS_POPUP, 0, 0, 10, 10, nullptr, nullptr, m_hInst, this);
    }

    void ReleaseDib() {
        if (m_memDc) {
            if (m_oldBmp) {
                SelectObject(m_memDc, m_oldBmp);
                m_oldBmp = nullptr;
            }
            DeleteDC(m_memDc);
            m_memDc = nullptr;
        }
        if (m_dib) {
            DeleteObject(m_dib);
            m_dib = nullptr;
        }
        m_bmpW = 0;
        m_bmpH = 0;
    }

    bool RenderPillBitmap(const std::wstring& text, float s, const Theme& theme, bool useAppleFont,
                          bool useAccentDot = false, uint32_t accentRgb = 0x30D158) {
        IDWriteFactory* dw = m_gfx->DWriteFactory();
        ID2D1Factory1* d2dFac = m_gfx->D2DFactory();
        if (!dw || !d2dFac) return false;

        winrt::com_ptr<IDWriteTextFormat> fmt =
            useAppleFont
                ? FontManager::CreateAppleTextFormat(dw, 13.5f * s, DWRITE_FONT_WEIGHT_SEMI_BOLD,
                                                     DWRITE_TEXT_ALIGNMENT_LEADING, false)
                : FontManager::CreateTextFormat(dw, 13.5f * s, DWRITE_FONT_WEIGHT_SEMI_BOLD);
        if (!fmt) return false;
        fmt->SetWordWrapping(DWRITE_WORD_WRAPPING_NO_WRAP);
        fmt->SetParagraphAlignment(DWRITE_PARAGRAPH_ALIGNMENT_CENTER);

        winrt::com_ptr<IDWriteTextLayout> layout;
        if (FAILED(dw->CreateTextLayout(text.c_str(), static_cast<UINT32>(text.size()), fmt.get(),
                                        1600.0f * s, 48.0f * s, layout.put())) ||
            !layout) {
            return false;
        }
        DWRITE_TEXT_METRICS tm{};
        layout->GetMetrics(&tm);

        const float padShadow = std::ceil(8.0f * s);
        const float pillH = std::round(38.0f * s);
        const float iconAreaW = std::round(28.0f * s);
        const float pillW = std::ceil(tm.width + iconAreaW + 34.0f * s);
        const int totalW = std::max(120, static_cast<int>(pillW + padShadow * 2.0f));
        const int totalH = std::max(44, static_cast<int>(pillH + padShadow * 2.0f));

        winrt::com_ptr<IWICImagingFactory> wic;
        if (FAILED(CoCreateInstance(CLSID_WICImagingFactory, nullptr, CLSCTX_INPROC_SERVER,
                                    IID_PPV_ARGS(wic.put()))) ||
            !wic) {
            return false;
        }
        winrt::com_ptr<IWICBitmap> wicBmp;
        if (FAILED(wic->CreateBitmap(static_cast<UINT>(totalW), static_cast<UINT>(totalH),
                                     GUID_WICPixelFormat32bppPBGRA, WICBitmapCacheOnLoad, wicBmp.put())) ||
            !wicBmp) {
            return false;
        }

        const D2D1_RENDER_TARGET_PROPERTIES rtProps = D2D1::RenderTargetProperties(
            D2D1_RENDER_TARGET_TYPE_DEFAULT,
            D2D1::PixelFormat(DXGI_FORMAT_B8G8R8A8_UNORM, D2D1_ALPHA_MODE_PREMULTIPLIED), 96.0f, 96.0f);
        winrt::com_ptr<ID2D1RenderTarget> rt;
        if (FAILED(d2dFac->CreateWicBitmapRenderTarget(wicBmp.get(), rtProps, rt.put())) || !rt) {
            return false;
        }

        rt->BeginDraw();
        rt->Clear(D2D1::ColorF(0, 0, 0, 0.0f));
        const D2D1_RECT_F pillRc = D2D1::RectF(padShadow, padShadow, padShadow + pillW, padShadow + pillH);
        const float rad = pillH * 0.5f;

        // 柔和悬浮投影
        for (int i = 0; i < 3; ++i) {
            const float exp = (1.5f + i * 2.2f) * s;
            winrt::com_ptr<ID2D1SolidColorBrush> shB;
            rt->CreateSolidColorBrush(D2D1::ColorF(0.02f, 0.04f, 0.10f, 0.14f - i * 0.038f), shB.put());
            if (shB) {
                rt->FillRoundedRectangle(
                    D2D1::RoundedRect(D2D1::RectF(pillRc.left - exp * 0.5f, pillRc.top + exp * 0.55f,
                                                  pillRc.right + exp * 0.5f, pillRc.bottom + exp * 0.85f),
                                      rad + exp * 0.4f, rad + exp * 0.4f),
                    shB.get());
            }
        }

        // 高对比温润液态玻璃胶囊底色 + 棱镜细边
        const bool dark = theme.dark;
        const D2D1_GRADIENT_STOP bgStops[2] = {
            {0.0f, dark ? D2D1::ColorF(0.11f, 0.14f, 0.21f, 0.92f) : D2D1::ColorF(0.97f, 0.98f, 1.0f, 0.94f)},
            {1.0f, dark ? D2D1::ColorF(0.07f, 0.09f, 0.15f, 0.95f) : D2D1::ColorF(0.91f, 0.94f, 0.99f, 0.96f)},
        };
        winrt::com_ptr<ID2D1GradientStopCollection> bgCol;
        winrt::com_ptr<ID2D1LinearGradientBrush> bgBr;
        if (SUCCEEDED(rt->CreateGradientStopCollection(bgStops, 2, bgCol.put())) &&
            SUCCEEDED(rt->CreateLinearGradientBrush(
                D2D1::LinearGradientBrushProperties(D2D1::Point2F(pillRc.left, pillRc.top),
                                                    D2D1::Point2F(pillRc.left, pillRc.bottom)),
                bgCol.get(), bgBr.put()))) {
            rt->FillRoundedRectangle(D2D1::RoundedRect(pillRc, rad, rad), bgBr.get());
        }
        LiquidGlass::DrawLumeLiquidGlassFrame(rt.get(), pillRc, rad, dark, s);

        // 左侧 SF Symbols 风格蓝色圆徽标 "i" 提示图标，或状态指示圆点（充电/满电/低电量）
        winrt::com_ptr<ID2D1SolidColorBrush> badgeB, whiteB, textB;
        if (useAccentDot) {
            rt->CreateSolidColorBrush(D2D1::ColorF(accentRgb, 0.98f), badgeB.put());
        } else {
            rt->CreateSolidColorBrush(D2D1::ColorF(0.10f, 0.54f, 1.0f, 0.98f), badgeB.put());
        }
        rt->CreateSolidColorBrush(D2D1::ColorF(1.0f, 1.0f, 1.0f, 0.99f), whiteB.put());
        rt->CreateSolidColorBrush(dark ? D2D1::ColorF(0.97f, 0.98f, 1.0f, 0.98f)
                                       : D2D1::ColorF(0.08f, 0.10f, 0.15f, 0.96f),
                                  textB.put());
        const float icx = pillRc.left + 21.0f * s;
        const float icy = (pillRc.top + pillRc.bottom) * 0.5f;
        const float ir = 8.8f * s;
        if (badgeB) {
            if (useAccentDot) {
                winrt::com_ptr<ID2D1SolidColorBrush> haloB;
                rt->CreateSolidColorBrush(D2D1::ColorF(accentRgb, 0.28f), haloB.put());
                if (haloB) {
                    rt->FillEllipse(D2D1::Ellipse(D2D1::Point2F(icx, icy), 9.2f * s, 9.2f * s), haloB.get());
                }
                rt->FillEllipse(D2D1::Ellipse(D2D1::Point2F(icx, icy), 5.2f * s, 5.2f * s), badgeB.get());
            } else if (whiteB) {
                rt->FillEllipse(D2D1::Ellipse(D2D1::Point2F(icx, icy), ir, ir), badgeB.get());
                rt->FillEllipse(D2D1::Ellipse(D2D1::Point2F(icx, icy - 3.6f * s), 1.25f * s, 1.25f * s), whiteB.get());
                rt->DrawLine(D2D1::Point2F(icx, icy - 0.8f * s), D2D1::Point2F(icx, icy + 4.4f * s),
                             whiteB.get(), std::max(1.4f, 1.85f * s));
            }
        }
        if (textB) {
            const D2D1_RECT_F txtRc = D2D1::RectF(pillRc.left + 36.0f * s, pillRc.top,
                                                  pillRc.right - 16.0f * s, pillRc.bottom);
            rt->DrawTextW(text.c_str(), static_cast<UINT32>(text.size()), fmt.get(), txtRc, textB.get());
        }
        if (FAILED(rt->EndDraw())) return false;

        ReleaseDib();
        HDC screenDc = GetDC(nullptr);
        if (!screenDc) return false;
        BITMAPINFO bmi{};
        bmi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
        bmi.bmiHeader.biWidth = totalW;
        bmi.bmiHeader.biHeight = -totalH;
        bmi.bmiHeader.biPlanes = 1;
        bmi.bmiHeader.biBitCount = 32;
        bmi.bmiHeader.biCompression = BI_RGB;
        void* bits = nullptr;
        m_dib = CreateDIBSection(screenDc, &bmi, DIB_RGB_COLORS, &bits, nullptr, 0);
        if (!m_dib || !bits) {
            ReleaseDC(nullptr, screenDc);
            ReleaseDib();
            return false;
        }
        if (FAILED(wicBmp->CopyPixels(nullptr, static_cast<UINT>(totalW * 4),
                                      static_cast<UINT>(totalW * totalH * 4),
                                      reinterpret_cast<BYTE*>(bits)))) {
            ReleaseDC(nullptr, screenDc);
            ReleaseDib();
            return false;
        }
        m_memDc = CreateCompatibleDC(screenDc);
        m_oldBmp = SelectObject(m_memDc, m_dib);
        m_bmpW = totalW;
        m_bmpH = totalH;
        ReleaseDC(nullptr, screenDc);
        return true;
    }

    bool RenderPeripheralCardBitmap(const PeripheralBatteryInfo& info, float s,
                                    const Theme& theme, bool useAppleFont) {
        IDWriteFactory* dw = m_gfx->DWriteFactory();
        ID2D1Factory1* d2dFac = m_gfx->D2DFactory();
        if (!dw || !d2dFac) return false;

        const float padShadow = std::ceil(10.0f * s);
        const float cardW = std::round(320.0f * s);
        const float cardH = std::round(82.0f * s);
        const float rad = 22.0f * s;
        const int totalW = static_cast<int>(cardW + padShadow * 2.0f);
        const int totalH = static_cast<int>(cardH + padShadow * 2.0f);

        winrt::com_ptr<IWICImagingFactory> wic;
        if (FAILED(CoCreateInstance(CLSID_WICImagingFactory, nullptr, CLSCTX_INPROC_SERVER,
                                    IID_PPV_ARGS(wic.put()))) || !wic) {
            return false;
        }
        winrt::com_ptr<IWICBitmap> wicBmp;
        if (FAILED(wic->CreateBitmap(static_cast<UINT>(totalW), static_cast<UINT>(totalH),
                                     GUID_WICPixelFormat32bppPBGRA, WICBitmapCacheOnLoad,
                                     wicBmp.put())) || !wicBmp) {
            return false;
        }

        const D2D1_RENDER_TARGET_PROPERTIES rtProps = D2D1::RenderTargetProperties(
            D2D1_RENDER_TARGET_TYPE_DEFAULT,
            D2D1::PixelFormat(DXGI_FORMAT_B8G8R8A8_UNORM, D2D1_ALPHA_MODE_PREMULTIPLIED), 96.0f, 96.0f);
        winrt::com_ptr<ID2D1RenderTarget> rt;
        if (FAILED(d2dFac->CreateWicBitmapRenderTarget(wicBmp.get(), rtProps, rt.put())) || !rt) {
            return false;
        }

        rt->BeginDraw();
        rt->SetAntialiasMode(D2D1_ANTIALIAS_MODE_PER_PRIMITIVE);
        rt->Clear(D2D1::ColorF(0, 0, 0, 0.0f));
        const D2D1_RECT_F cardRc = D2D1::RectF(padShadow, padShadow, padShadow + cardW, padShadow + cardH);

        for (int i = 0; i < 4; ++i) {
            const float exp = (2.0f + i * 2.2f) * s;
            winrt::com_ptr<ID2D1SolidColorBrush> shB;
            rt->CreateSolidColorBrush(D2D1::ColorF(0.01f, 0.02f, 0.06f, 0.16f - i * 0.032f), shB.put());
            if (shB) {
                rt->FillRoundedRectangle(
                    D2D1::RoundedRect(D2D1::RectF(cardRc.left - exp * 0.45f, cardRc.top + exp * 0.55f,
                                                  cardRc.right + exp * 0.45f, cardRc.bottom + exp * 0.90f),
                                      rad + exp * 0.35f, rad + exp * 0.35f),
                    shB.get());
            }
        }

        const bool dark = theme.dark;
        const D2D1_GRADIENT_STOP bgStops[2] = {
            {0.0f, dark ? D2D1::ColorF(0.13f, 0.15f, 0.22f, 0.94f) : D2D1::ColorF(0.98f, 0.98f, 1.0f, 0.96f)},
            {1.0f, dark ? D2D1::ColorF(0.07f, 0.09f, 0.14f, 0.97f) : D2D1::ColorF(0.92f, 0.94f, 0.98f, 0.97f)},
        };
        winrt::com_ptr<ID2D1GradientStopCollection> bgCol;
        winrt::com_ptr<ID2D1LinearGradientBrush> bgBr;
        if (SUCCEEDED(rt->CreateGradientStopCollection(bgStops, 2, bgCol.put())) &&
            SUCCEEDED(rt->CreateLinearGradientBrush(
                D2D1::LinearGradientBrushProperties(D2D1::Point2F(cardRc.left, cardRc.top),
                                                    D2D1::Point2F(cardRc.left, cardRc.bottom)),
                bgCol.get(), bgBr.put()))) {
            rt->FillRoundedRectangle(D2D1::RoundedRect(cardRc, rad, rad), bgBr.get());
        }
        LiquidGlass::DrawLumeLiquidGlassFrame(rt.get(), cardRc, rad, dark, s);

        // 1. Izquierda: círculo suave 48×48 DIP con icono vectorial estilo Apple
        const float midY = (cardRc.top + cardRc.bottom) * 0.5f;
        const float icCx = cardRc.left + 40.0f * s;
        const float icBgR = 24.0f * s;
        winrt::com_ptr<ID2D1SolidColorBrush> iconBgB, fgB, subB;
        rt->CreateSolidColorBrush(dark ? D2D1::ColorF(1.0f, 1.0f, 1.0f, 0.10f)
                                       : D2D1::ColorF(0.0f, 0.0f, 0.0f, 0.06f),
                                  iconBgB.put());
        rt->CreateSolidColorBrush(dark ? D2D1::ColorF(0.97f, 0.98f, 1.0f, 0.98f)
                                       : D2D1::ColorF(0.10f, 0.12f, 0.18f, 0.96f),
                                  fgB.put());
        rt->CreateSolidColorBrush(dark ? D2D1::ColorF(0.75f, 0.79f, 0.87f, 0.86f)
                                       : D2D1::ColorF(0.32f, 0.36f, 0.44f, 0.86f),
                                  subB.put());
        if (iconBgB) {
            rt->FillEllipse(D2D1::Ellipse(D2D1::Point2F(icCx, midY), icBgR, icBgR), iconBgB.get());
        }

        winrt::com_ptr<ID2D1StrokeStyle> roundStyle;
        d2dFac->CreateStrokeStyle(
            D2D1::StrokeStyleProperties(D2D1_CAP_STYLE_ROUND, D2D1_CAP_STYLE_ROUND,
                                        D2D1_CAP_STYLE_ROUND, D2D1_LINE_JOIN_ROUND),
            nullptr, 0, roundStyle.put());

        if (fgB) {
            if (info.kind == PeripheralKind::Headset) {
                // Auriculares de diadema: arco superior + copas izquierda/derecha
                winrt::com_ptr<ID2D1PathGeometry> archGeo;
                if (SUCCEEDED(d2dFac->CreatePathGeometry(archGeo.put())) && archGeo) {
                    winrt::com_ptr<ID2D1GeometrySink> sink;
                    if (SUCCEEDED(archGeo->Open(sink.put())) && sink) {
                        const float ar = 11.5f * s;
                        sink->BeginFigure(D2D1::Point2F(icCx - ar, midY + 1.0f * s), D2D1_FIGURE_BEGIN_HOLLOW);
                        sink->AddArc(D2D1::ArcSegment(
                            D2D1::Point2F(icCx + ar, midY + 1.0f * s),
                            D2D1::SizeF(ar, ar), 0.0f, D2D1_SWEEP_DIRECTION_CLOCKWISE, D2D1_ARC_SIZE_SMALL));
                        sink->EndFigure(D2D1_FIGURE_END_OPEN);
                        sink->Close();
                        rt->DrawGeometry(archGeo.get(), fgB.get(), 2.6f * s, roundStyle.get());
                    }
                }
                const D2D1_ROUNDED_RECT leftCup = D2D1::RoundedRect(
                    D2D1::RectF(icCx - 13.5f * s, midY - 1.5f * s, icCx - 7.5f * s, midY + 11.0f * s),
                    3.0f * s, 3.0f * s);
                const D2D1_ROUNDED_RECT rightCup = D2D1::RoundedRect(
                    D2D1::RectF(icCx + 7.5f * s, midY - 1.5f * s, icCx + 13.5f * s, midY + 11.0f * s),
                    3.0f * s, 3.0f * s);
                rt->FillRoundedRectangle(leftCup, fgB.get());
                rt->FillRoundedRectangle(rightCup, fgB.get());
            } else {
                // Mouse inalámbrico: cuerpo ovalado + rueda central
                const D2D1_ROUNDED_RECT body = D2D1::RoundedRect(
                    D2D1::RectF(icCx - 8.5f * s, midY - 12.5f * s, icCx + 8.5f * s, midY + 12.5f * s),
                    8.5f * s, 8.5f * s);
                rt->DrawRoundedRectangle(body, fgB.get(), 2.2f * s);
                rt->DrawLine(D2D1::Point2F(icCx, midY - 7.5f * s), D2D1::Point2F(icCx, midY - 2.5f * s),
                             fgB.get(), 2.2f * s, roundStyle.get());
            }
        }

        // 2. Centro: nombre del dispositivo + estado semántico
        std::wstring title = info.name.empty()
            ? (info.kind == PeripheralKind::Headset ? L"Auriculares" : L"Mouse inalámbrico")
            : info.name;
        if (title.size() > 22) title = title.substr(0, 21) + L"…";

        const int pct = std::clamp(info.percent, 0, 100);
        const bool isChg = info.isChargingAlert || info.charging;
        const uint32_t ringRgb = isChg ? 0x30D158u
            : (info.isFullAlert ? 0x30D158u
            : (pct <= 10 ? 0xFF453Au : (pct <= 20 ? 0xFF9F0Au : 0x30D158u)));

        std::wstring subText;
        uint32_t subRgb = 0;
        bool useCustomSubColor = false;
        if (info.isChargingAlert) {
            subText = L"⚡ Cargando";
            subRgb = 0x30D158u;
            useCustomSubColor = true;
        } else if (info.isFullAlert) {
            subText = L"✓ Carga completada";
            subRgb = 0x30D158u;
            useCustomSubColor = true;
        } else if (info.isLowAlert) {
            subText = L"⚠ Batería baja";
            subRgb = 0xFF9F0Au;
            useCustomSubColor = true;
        } else {
            subText = info.connection.empty() ? L"Conectado" : (L"Conectado · " + info.connection);
        }

        winrt::com_ptr<IDWriteTextFormat> titleFmt = useAppleFont
            ? FontManager::CreateAppleTextFormat(dw, 14.0f * s, DWRITE_FONT_WEIGHT_SEMI_BOLD,
                                                 DWRITE_TEXT_ALIGNMENT_LEADING, false)
            : FontManager::CreateTextFormat(dw, 14.0f * s, DWRITE_FONT_WEIGHT_SEMI_BOLD);
        winrt::com_ptr<IDWriteTextFormat> subFmt = useAppleFont
            ? FontManager::CreateAppleTextFormat(dw, 12.2f * s, DWRITE_FONT_WEIGHT_MEDIUM,
                                                 DWRITE_TEXT_ALIGNMENT_LEADING, false)
            : FontManager::CreateTextFormat(dw, 12.2f * s, DWRITE_FONT_WEIGHT_MEDIUM);
        if (titleFmt) {
            titleFmt->SetWordWrapping(DWRITE_WORD_WRAPPING_NO_WRAP);
            titleFmt->SetParagraphAlignment(DWRITE_PARAGRAPH_ALIGNMENT_FAR);
            const D2D1_RECT_F tr = D2D1::RectF(cardRc.left + 76.0f * s, cardRc.top + 14.0f * s,
                                               cardRc.right - 72.0f * s, midY - 1.0f * s);
            if (fgB) rt->DrawTextW(title.c_str(), static_cast<UINT32>(title.size()), titleFmt.get(), tr, fgB.get());
        }
        if (subFmt) {
            subFmt->SetWordWrapping(DWRITE_WORD_WRAPPING_NO_WRAP);
            subFmt->SetParagraphAlignment(DWRITE_PARAGRAPH_ALIGNMENT_NEAR);
            const D2D1_RECT_F sr = D2D1::RectF(cardRc.left + 76.0f * s, midY + 2.0f * s,
                                               cardRc.right - 72.0f * s, cardRc.bottom - 14.0f * s);
            winrt::com_ptr<ID2D1SolidColorBrush> customSubB;
            if (useCustomSubColor) rt->CreateSolidColorBrush(D2D1::ColorF(subRgb, 0.98f), customSubB.put());
            ID2D1Brush* sb = customSubB ? customSubB.get() : subB.get();
            if (sb) rt->DrawTextW(subText.c_str(), static_cast<UINT32>(subText.size()), subFmt.get(), sr, sb);
        }

        // 3. Derecha: anillo circular de batería estilo Apple (44 DIP)
        const float ringCx = cardRc.right - 40.0f * s;
        const float ringR = 20.0f * s;
        const float ringStroke = 4.0f * s;
        winrt::com_ptr<ID2D1SolidColorBrush> trackB, ringB;
        rt->CreateSolidColorBrush(dark ? D2D1::ColorF(1.0f, 1.0f, 1.0f, 0.14f)
                                       : D2D1::ColorF(0.0f, 0.0f, 0.0f, 0.10f),
                                  trackB.put());
        rt->CreateSolidColorBrush(D2D1::ColorF(ringRgb, 0.98f), ringB.put());
        if (trackB) {
            rt->DrawEllipse(D2D1::Ellipse(D2D1::Point2F(ringCx, midY), ringR, ringR), trackB.get(), ringStroke);
        }
        if (ringB && pct > 0) {
            if (pct >= 100) {
                rt->DrawEllipse(D2D1::Ellipse(D2D1::Point2F(ringCx, midY), ringR, ringR), ringB.get(), ringStroke);
            } else {
                const float angleRad = (static_cast<float>(pct) / 100.0f) * 2.0f * 3.14159265f;
                const float startX = ringCx;
                const float startY = midY - ringR;
                const float endX = ringCx + std::sin(angleRad) * ringR;
                const float endY = midY - std::cos(angleRad) * ringR;
                winrt::com_ptr<ID2D1PathGeometry> arcGeo;
                if (SUCCEEDED(d2dFac->CreatePathGeometry(arcGeo.put())) && arcGeo) {
                    winrt::com_ptr<ID2D1GeometrySink> sink;
                    if (SUCCEEDED(arcGeo->Open(sink.put())) && sink) {
                        sink->BeginFigure(D2D1::Point2F(startX, startY), D2D1_FIGURE_BEGIN_HOLLOW);
                        sink->AddArc(D2D1::ArcSegment(
                            D2D1::Point2F(endX, endY),
                            D2D1::SizeF(ringR, ringR), 0.0f,
                            D2D1_SWEEP_DIRECTION_CLOCKWISE,
                            pct > 50 ? D2D1_ARC_SIZE_LARGE : D2D1_ARC_SIZE_SMALL));
                        sink->EndFigure(D2D1_FIGURE_END_OPEN);
                        sink->Close();
                        rt->DrawGeometry(arcGeo.get(), ringB.get(), ringStroke, roundStyle.get());
                    }
                }
            }
        }

        winrt::com_ptr<IDWriteTextFormat> pctFmt = useAppleFont
            ? FontManager::CreateAppleTextFormat(dw, 11.2f * s, DWRITE_FONT_WEIGHT_BOLD,
                                                 DWRITE_TEXT_ALIGNMENT_CENTER, false)
            : FontManager::CreateTextFormat(dw, 11.2f * s, DWRITE_FONT_WEIGHT_BOLD);
        if (pctFmt && fgB) {
            pctFmt->SetTextAlignment(DWRITE_TEXT_ALIGNMENT_CENTER);
            pctFmt->SetParagraphAlignment(DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
            const std::wstring pctStr = std::to_wstring(pct) + L"%";
            const D2D1_RECT_F pr = D2D1::RectF(ringCx - ringR, midY - ringR, ringCx + ringR, midY + ringR);
            rt->DrawTextW(pctStr.c_str(), static_cast<UINT32>(pctStr.size()), pctFmt.get(), pr, fgB.get());
        }

        if (FAILED(rt->EndDraw())) return false;

        ReleaseDib();
        HDC screenDc = GetDC(nullptr);
        if (!screenDc) return false;
        BITMAPINFO bmi{};
        bmi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
        bmi.bmiHeader.biWidth = totalW;
        bmi.bmiHeader.biHeight = -totalH;
        bmi.bmiHeader.biPlanes = 1;
        bmi.bmiHeader.biBitCount = 32;
        bmi.bmiHeader.biCompression = BI_RGB;
        void* bits = nullptr;
        m_dib = CreateDIBSection(screenDc, &bmi, DIB_RGB_COLORS, &bits, nullptr, 0);
        if (!m_dib || !bits) {
            ReleaseDC(nullptr, screenDc);
            ReleaseDib();
            return false;
        }
        if (FAILED(wicBmp->CopyPixels(nullptr, static_cast<UINT>(totalW * 4),
                                      static_cast<UINT>(totalW * totalH * 4),
                                      reinterpret_cast<BYTE*>(bits)))) {
            ReleaseDC(nullptr, screenDc);
            ReleaseDib();
            return false;
        }
        m_memDc = CreateCompatibleDC(screenDc);
        m_oldBmp = SelectObject(m_memDc, m_dib);
        m_bmpW = totalW;
        m_bmpH = totalH;
        ReleaseDC(nullptr, screenDc);
        return true;
    }

    void CommitLayeredAlpha(BYTE alpha) {
        if (!m_hwnd || !m_memDc || m_bmpW <= 0 || m_bmpH <= 0) return;
        HDC screenDc = GetDC(nullptr);
        SIZE sz{m_bmpW, m_bmpH};
        POINT srcPt{0, 0};
        BLENDFUNCTION bf{};
        bf.BlendOp = AC_SRC_OVER;
        bf.SourceConstantAlpha = alpha;
        bf.AlphaFormat = AC_SRC_ALPHA;
        UpdateLayeredWindow(m_hwnd, screenDc, &m_winPt, &sz, m_memDc, &srcPt, 0, &bf, ULW_ALPHA);
        if (screenDc) ReleaseDC(nullptr, screenDc);
    }

    void OnTick() {
        const uint64_t elapsed = GetTickCount64() - m_startTickMs;
        if (elapsed >= m_holdDurationMs + kFadeOutDurationMs) {
            KillTimer(m_hwnd, kTimerTick);
            ShowWindow(m_hwnd, SW_HIDE);
            ReleaseDib();
            m_visible = false;
            return;
        }
        if (m_fadeInMs > 0 && elapsed < m_fadeInMs) {
            const float t = static_cast<float>(elapsed) / static_cast<float>(m_fadeInMs);
            const BYTE a = static_cast<BYTE>(std::clamp<int>(static_cast<int>(std::lround(t * 245.0f)), 20, 245));
            CommitLayeredAlpha(a);
            return;
        }
        if (elapsed > m_holdDurationMs) {
            const float t = static_cast<float>(elapsed - m_holdDurationMs) / static_cast<float>(kFadeOutDurationMs);
            const BYTE a = static_cast<BYTE>(std::clamp<int>(static_cast<int>(std::lround((1.0f - t) * 245.0f)), 0, 245));
            CommitLayeredAlpha(a);
        } else if (m_fadeInMs > 0 && elapsed >= m_fadeInMs && elapsed < m_fadeInMs + 48) {
            CommitLayeredAlpha(245);
        }
    }

    static LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
        if (msg == WM_NCCREATE) {
            auto* cs = reinterpret_cast<CREATESTRUCTW*>(lParam);
            SetWindowLongPtrW(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(cs->lpCreateParams));
            return TRUE;
        }
        if (msg == WM_NCHITTEST) return HTTRANSPARENT;
        if (msg == WM_MOUSEACTIVATE) return MA_NOACTIVATE;
        if (msg == WM_TIMER && wParam == kTimerTick) {
            if (auto* self = reinterpret_cast<DockFloatingTipWindow*>(GetWindowLongPtrW(hwnd, GWLP_USERDATA))) {
                self->OnTick();
            }
            return 0;
        }
        return DefWindowProcW(hwnd, msg, wParam, lParam);
    }

    HINSTANCE m_hInst = nullptr;
    GraphicsDevice* m_gfx = nullptr;
    HWND m_hwnd = nullptr;
    HDC m_memDc = nullptr;
    HBITMAP m_dib = nullptr;
    HGDIOBJ m_oldBmp = nullptr;
    int m_bmpW = 0;
    int m_bmpH = 0;
    POINT m_winPt{};
    uint64_t m_startTickMs = 0;
    uint64_t m_fadeInMs = 0;
    uint64_t m_holdDurationMs = kHoldDurationMs;
    uint32_t m_showCount = 0;
    bool m_visible = false;
    std::wstring m_text;
};

#endif
