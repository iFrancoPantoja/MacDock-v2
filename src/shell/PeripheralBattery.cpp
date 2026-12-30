#include "pch.h"
#include "core/ThreadPool.h"
#include "shell/PeripheralBattery.h"

#if defined(MACDOCK_INTERNAL_VERIFY) || defined(MACDOCK_TEST_SOURCE_ROOT)
std::vector<PeripheralBatteryInfo> PeripheralBatteryMonitor::GetSnapshot() { return {}; }
void PeripheralBatteryMonitor::RequestRefreshAsync(bool, std::function<void()>, AlertCallback) {}
#else

#include <hidsdi.h>
#include <hidpi.h>
#include <setupapi.h>
#include <devpkey.h>
#include <initguid.h>

#include <algorithm>
#include <atomic>
#include <cmath>
#include <mutex>
#include <thread>
#include <unordered_map>

namespace {

std::mutex g_mutex;
std::vector<PeripheralBatteryInfo> g_cached;
std::wstring g_lastKey;
ULONGLONG g_lastPollMs = 0;
std::atomic<bool> g_polling{false};

bool g_firstPollDone = false;
std::unordered_map<int, int> g_lastSeenPct;
std::unordered_map<int, bool> g_lastSeenCharging;
std::unordered_map<int, std::wstring> g_lastSeenConn;
std::unordered_map<int, bool> g_lastSeenPresent;
std::unordered_map<int, int> g_missedPollCount;
std::unordered_map<int, PeripheralBatteryInfo> g_lastValid;
std::unordered_map<int, bool> g_armedForFull;
std::unordered_map<int, bool> g_notifiedFull;
std::unordered_map<int, bool> g_notifiedLow;

std::wstring ToLower(std::wstring s) {
    for (auto& ch : s) ch = static_cast<wchar_t>(towlower(ch));
    return s;
}

std::wstring CleanPeripheralName(std::wstring name) {
    auto trimEnd = [](std::wstring& s) {
        while (!s.empty() && (s.back() == L' ' || s.back() == L'\t' || s.back() == L'\r' || s.back() == L'\n')) {
            s.pop_back();
        }
    };
    trimEnd(name);
    static constexpr const wchar_t* kSuffixes[] = {
        L" wireless gaming receiver",
        L" gaming receiver",
        L" wireless receiver",
        L" receiver",
        L" dongle",
    };
    bool stripped = true;
    while (stripped && !name.empty()) {
        stripped = false;
        const std::wstring low = ToLower(name);
        for (const wchar_t* suffix : kSuffixes) {
            const size_t sLen = wcslen(suffix);
            if (low.size() >= sLen && low.compare(low.size() - sLen, sLen, suffix) == 0) {
                name.erase(name.size() - sLen);
                trimEnd(name);
                stripped = true;
                break;
            }
        }
    }
    return name;
}

std::wstring SnapshotKey(const std::vector<PeripheralBatteryInfo>& list) {
    std::wstring k;
    for (const auto& p : list) {
        k += std::to_wstring(static_cast<int>(p.kind));
        k += L':';
        k += std::to_wstring(p.percent);
        k += L':';
        k += p.charging ? L'1' : L'0';
        k += L'|';
    }
    return k;
}

BYTE GetFirstReportId(PHIDP_PREPARSED_DATA ppd, HIDP_REPORT_TYPE rtype, USHORT capCount, BYTE fallback) {
    if (capCount == 0) return fallback;
    std::vector<HIDP_VALUE_CAPS> vc(capCount);
    USHORT n = capCount;
    if (HidP_GetValueCaps(rtype, vc.data(), &n, ppd) == HIDP_STATUS_SUCCESS && n > 0) {
        return vc[0].ReportID;
    }
    return fallback;
}

std::vector<BYTE> WriteReadOverlapped(HANDLE h, std::vector<BYTE>& outBuf, DWORD inLen, DWORD timeoutMs) {
    HANDLE evW = CreateEventW(nullptr, TRUE, FALSE, nullptr);
    if (!evW) return {};
    OVERLAPPED ovW{};
    ovW.hEvent = evW;
    DWORD written = 0;
    BOOL wok = WriteFile(h, outBuf.data(), static_cast<DWORD>(outBuf.size()), &written, &ovW);
    if (!wok) {
        if (GetLastError() != ERROR_IO_PENDING) {
            CloseHandle(evW);
            return {};
        }
        if (WaitForSingleObject(evW, timeoutMs) != WAIT_OBJECT_0) {
            CancelIo(h);
            GetOverlappedResult(h, &ovW, &written, TRUE);
            CloseHandle(evW);
            return {};
        }
        if (!GetOverlappedResult(h, &ovW, &written, FALSE)) {
            CloseHandle(evW);
            return {};
        }
    }
    CloseHandle(evW);

    HANDLE evR = CreateEventW(nullptr, TRUE, FALSE, nullptr);
    if (!evR) return {};
    OVERLAPPED ovR{};
    ovR.hEvent = evR;
    std::vector<BYTE> inBuf(inLen, 0);
    DWORD read = 0;
    BOOL rok = ReadFile(h, inBuf.data(), inLen, &read, &ovR);
    if (!rok) {
        if (GetLastError() != ERROR_IO_PENDING) {
            CloseHandle(evR);
            return {};
        }
        if (WaitForSingleObject(evR, timeoutMs) != WAIT_OBJECT_0) {
            CancelIo(h);
            GetOverlappedResult(h, &ovR, &read, TRUE);
            CloseHandle(evR);
            return {};
        }
        if (!GetOverlappedResult(h, &ovR, &read, FALSE)) {
            CloseHandle(evR);
            return {};
        }
    }
    CloseHandle(evR);
    return inBuf;
}

bool TryQueryCorsairBragi(const std::wstring& path, PeripheralBatteryInfo& out, bool& outDongleReportedOffline) {
    HANDLE h = CreateFileW(path.c_str(), GENERIC_READ | GENERIC_WRITE,
                           FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr, OPEN_EXISTING,
                           FILE_FLAG_OVERLAPPED, nullptr);
    if (h == INVALID_HANDLE_VALUE) return false;

    HIDD_ATTRIBUTES attr{};
    attr.Size = sizeof(attr);
    if (!HidD_GetAttributes(h, &attr) || attr.VendorID != 0x1B1C) {
        CloseHandle(h);
        return false;
    }

    PHIDP_PREPARSED_DATA ppd = nullptr;
    if (!HidD_GetPreparsedData(h, &ppd) || !ppd) {
        CloseHandle(h);
        return false;
    }
    HIDP_CAPS caps{};
    HidP_GetCaps(ppd, &caps);
    const BYTE outRepId = GetFirstReportId(ppd, HidP_Output, caps.NumberOutputValueCaps, 0x02);
    HidD_FreePreparsedData(ppd);

    if (caps.UsagePage != 0xFF42 || caps.Usage != 0x0001 ||
        caps.OutputReportByteLength < 64 || caps.InputReportByteLength < 64) {
        CloseHandle(h);
        return false;
    }

    wchar_t prodBuf[256]{};
    HidD_GetProductString(h, prodBuf, sizeof(prodBuf));
    std::wstring prod = prodBuf;
    const std::wstring prodLow = ToLower(prod);
    const bool isReceiver = attr.ProductID == 0x2A0F || attr.ProductID == 0x0A6B || attr.ProductID == 0x0A64 ||
                            prodLow.find(L"receiver") != std::wstring::npos ||
                            prodLow.find(L"dongle") != std::wstring::npos;
    const bool isWired = attr.ProductID == 0x2A0E || attr.ProductID == 0x0A6A || !isReceiver;

    BYTE targetDev = 0x08;
    if (isReceiver) {
        std::vector<BYTE> qSub(caps.OutputReportByteLength, 0);
        qSub[0] = outRepId; qSub[1] = 0x08; qSub[2] = 0x02; qSub[3] = 0x36;
        auto rSub = WriteReadOverlapped(h, qSub, caps.InputReportByteLength, 140);
        if (rSub.size() < 5 || rSub[3] != 0x00 || rSub[4] == 0) {
            if (rSub.size() >= 5 && rSub[3] == 0x00 && rSub[4] == 0) {
                outDongleReportedOffline = true;
            }
            CloseHandle(h);
            return false;
        }
        int childIdx = -1;
        for (int bit = 1; bit < 8; ++bit) {
            if ((rSub[4] & (1 << bit)) != 0) { childIdx = bit; break; }
        }
        if (childIdx < 0) {
            CloseHandle(h);
            return false;
        }
        targetDev = static_cast<BYTE>(0x08 | childIdx);
    }

    std::vector<BYTE> qLvl(caps.OutputReportByteLength, 0);
    qLvl[0] = outRepId; qLvl[1] = targetDev; qLvl[2] = 0x02; qLvl[3] = 0x0F;
    auto rLvl = WriteReadOverlapped(h, qLvl, caps.InputReportByteLength, 180);
    if (rLvl.size() < 6 || rLvl[3] != 0x00) {
        CloseHandle(h);
        return false;
    }
    const int rawTenths = rLvl[4] | (rLvl[5] << 8);
    if (rawTenths < 0 || rawTenths > 1050) {
        CloseHandle(h);
        return false;
    }
    int pct = (rawTenths >= 990) ? 100 : std::clamp(static_cast<int>(std::lround(rawTenths / 10.0)), 0, 100);

    bool charging = isWired && pct < 100;
    std::vector<BYTE> qSt(caps.OutputReportByteLength, 0);
    qSt[0] = outRepId; qSt[1] = targetDev; qSt[2] = 0x02; qSt[3] = 0x10;
    auto rSt = WriteReadOverlapped(h, qSt, caps.InputReportByteLength, 160);
    if (rSt.size() >= 5 && rSt[3] == 0x00) {
        if (rSt[4] == 3) pct = 100;
        charging = (rSt[4] == 1 && pct < 100) || (isWired && pct < 100);
    }
    CloseHandle(h);

    out.kind = PeripheralKind::Headset;
    std::wstring cleanName = CleanPeripheralName(prod);
    out.name = cleanName.empty() ? L"CORSAIR HS80 MAX" : std::move(cleanName);
    out.percent = pct;
    out.charging = charging;
    out.connection = isWired ? L"USB" : L"2.4 GHz";
    return true;
}

bool TryQueryGloriousMouse(const std::wstring& path, PeripheralBatteryInfo& out) {
    HANDLE h = CreateFileW(path.c_str(), GENERIC_READ | GENERIC_WRITE,
                           FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr, OPEN_EXISTING, 0, nullptr);
    if (h == INVALID_HANDLE_VALUE) return false;

    HIDD_ATTRIBUTES attr{};
    attr.Size = sizeof(attr);
    if (!HidD_GetAttributes(h, &attr) || attr.VendorID != 0x258A) {
        CloseHandle(h);
        return false;
    }

    PHIDP_PREPARSED_DATA ppd = nullptr;
    if (!HidD_GetPreparsedData(h, &ppd) || !ppd) {
        CloseHandle(h);
        return false;
    }
    HIDP_CAPS caps{};
    HidP_GetCaps(ppd, &caps);
    const BYTE featId = GetFirstReportId(ppd, HidP_Feature, caps.NumberFeatureValueCaps, 0x00);
    HidD_FreePreparsedData(ppd);

    if (caps.FeatureReportByteLength < 65 || caps.UsagePage < 0xFF00) {
        CloseHandle(h);
        return false;
    }

    std::vector<BYTE> reqBuf(caps.FeatureReportByteLength, 0);
    reqBuf[0] = featId; reqBuf[3] = 0x02; reqBuf[4] = 0x02; reqBuf[6] = 0x83;
    if (!HidD_SetFeature(h, reqBuf.data(), static_cast<ULONG>(reqBuf.size()))) {
        CloseHandle(h);
        return false;
    }
    Sleep(35);

    std::vector<BYTE> respBuf(caps.FeatureReportByteLength, 0);
    respBuf[0] = featId;
    if (!HidD_GetFeature(h, respBuf.data(), static_cast<ULONG>(respBuf.size()))) {
        CloseHandle(h);
        return false;
    }
    if (respBuf[1] != 0xA1 || respBuf[6] != 0x83) {
        CloseHandle(h);
        return false;
    }
    const BYTE status = respBuf[7];
    const int pct = respBuf[8];
    if (status == 0x01 || status == 0x03 || pct <= 0 || pct > 100) {
        CloseHandle(h);
        return false;
    }

    wchar_t prodBuf[256]{};
    HidD_GetProductString(h, prodBuf, sizeof(prodBuf));
    CloseHandle(h);
    std::wstring prod = prodBuf;
    const std::wstring prodLow = ToLower(prod);

    const bool isWirelessDongle =
        attr.ProductID == 0x2035 || attr.ProductID == 0x2022 || attr.ProductID == 0x2023 ||
        attr.ProductID == 0x2024 || attr.ProductID == 0x2025 || attr.ProductID == 0x2107 ||
        attr.ProductID == 0x2117 || prodLow.find(L"dongle") != std::wstring::npos ||
        prodLow.find(L"receiver") != std::wstring::npos ||
        prodLow.find(L"wireless") != std::wstring::npos;
    const bool isWired = !isWirelessDongle &&
        (attr.ProductID == 0x201B || attr.ProductID == 0x2011 || attr.ProductID == 0x2012 ||
         attr.ProductID == 0x2013 || attr.ProductID == 0x2014);

    out.kind = PeripheralKind::Mouse;
    out.name = prod.empty() ? L"Glorious Mouse" : prod;
    out.percent = pct;
    out.charging = (status == 0x02) || (isWired && pct < 100);
    out.connection = isWired ? L"USB" : L"2.4 GHz";
    return true;
}

void QueryHidDevices(bool& hasHeadset, PeripheralBatteryInfo& bestHeadset,
                     bool& hasMouse, PeripheralBatteryInfo& bestMouse,
                     bool& headsetDefinitelyOffline) {
    GUID hidGuid{};
    HidD_GetHidGuid(&hidGuid);
    HDEVINFO set = SetupDiGetClassDevsW(&hidGuid, nullptr, nullptr, DIGCF_PRESENT | DIGCF_DEVICEINTERFACE);
    if (set == INVALID_HANDLE_VALUE) return;

    SP_DEVICE_INTERFACE_DATA ifData{};
    ifData.cbSize = sizeof(ifData);
    for (DWORD i = 0; SetupDiEnumDeviceInterfaces(set, nullptr, &hidGuid, i, &ifData); ++i) {
        DWORD req = 0;
        SetupDiGetDeviceInterfaceDetailW(set, &ifData, nullptr, 0, &req, nullptr);
        if (req == 0) continue;
        std::vector<BYTE> buf(req, 0);
        auto* detail = reinterpret_cast<SP_DEVICE_INTERFACE_DETAIL_DATA_W*>(buf.data());
        detail->cbSize = sizeof(SP_DEVICE_INTERFACE_DETAIL_DATA_W);
        if (!SetupDiGetDeviceInterfaceDetailW(set, &ifData, detail, req, &req, nullptr)) continue;
        std::wstring path = detail->DevicePath;
        const std::wstring low = ToLower(path);
        const bool isCorsair = low.find(L"vid_1b1c") != std::wstring::npos;
        const bool isGlorious = low.find(L"vid_258a") != std::wstring::npos;
        if (!isCorsair && !isGlorious) continue;

        PeripheralBatteryInfo info{};
        bool dongleOffline = false;
        if (isCorsair && TryQueryCorsairBragi(path, info, dongleOffline)) {
            if (!hasHeadset || (info.charging && !bestHeadset.charging) ||
                (info.connection == L"USB" && bestHeadset.connection != L"USB")) {
                bestHeadset = std::move(info);
                hasHeadset = true;
            }
        } else if (isCorsair && dongleOffline) {
            headsetDefinitelyOffline = true;
        } else if (isGlorious && TryQueryGloriousMouse(path, info)) {
            if (!hasMouse || (info.charging && !bestMouse.charging) ||
                (info.connection == L"USB" && bestMouse.connection != L"USB")) {
                bestMouse = std::move(info);
                hasMouse = true;
            }
        }
    }
    SetupDiDestroyDeviceInfoList(set);
}

void QueryBluetoothFallback(bool& hasHeadset, PeripheralBatteryInfo& bestHeadset,
                            bool& hasMouse, PeripheralBatteryInfo& bestMouse) {
    if (hasHeadset && hasMouse) return;
    HDEVINFO set = SetupDiGetClassDevsW(nullptr, L"BTHENUM", nullptr, DIGCF_PRESENT | DIGCF_ALLCLASSES);
    if (set == INVALID_HANDLE_VALUE) return;

    static const DEVPROPKEY kKeyBat = {{0x104EA319, 0x6EE2, 0x4701, {0xBD, 0x47, 0x8D, 0xDB, 0xF4, 0x25, 0xBB, 0xE5}}, 2};
    static const DEVPROPKEY kKeyConn = {{0x83DA6326, 0x97A6, 0x4088, {0x94, 0x53, 0xA1, 0x92, 0x3F, 0x57, 0x3B, 0x29}}, 15};
    static const DEVPROPKEY kKeyName = {{0xA45C254E, 0xDF1C, 0x4EFD, {0x80, 0x20, 0x67, 0xD1, 0x46, 0xA8, 0x50, 0xE0}}, 14};
    static const DEVPROPKEY kKeyDesc = {{0xA45C254E, 0xDF1C, 0x4EFD, {0x80, 0x20, 0x67, 0xD1, 0x46, 0xA8, 0x50, 0xE0}}, 2};

    SP_DEVINFO_DATA dev{};
    dev.cbSize = sizeof(dev);
    BYTE buf[512]{};
    for (DWORD i = 0; SetupDiEnumDeviceInfo(set, i, &dev); ++i) {
        DEVPROPTYPE pType = 0;
        DWORD req = 0;
        if (!SetupDiGetDevicePropertyW(set, &dev, &kKeyBat, &pType, buf, sizeof(buf), &req, 0) || req < 1)
            continue;
        const int pct = buf[0];
        if (pct <= 0 || pct > 100) continue;

        if (SetupDiGetDevicePropertyW(set, &dev, &kKeyConn, &pType, buf, sizeof(buf), &req, 0) && req >= 1) {
            if (buf[0] == 0) continue;
        }

        std::wstring name;
        if (SetupDiGetDevicePropertyW(set, &dev, &kKeyName, &pType, buf, sizeof(buf), &req, 0) && req > 2) {
            name.assign(reinterpret_cast<const wchar_t*>(buf), req / 2);
            while (!name.empty() && name.back() == L'\0') name.pop_back();
        } else if (SetupDiGetDevicePropertyW(set, &dev, &kKeyDesc, &pType, buf, sizeof(buf), &req, 0) && req > 2) {
            name.assign(reinterpret_cast<const wchar_t*>(buf), req / 2);
            while (!name.empty() && name.back() == L'\0') name.pop_back();
        }
        const std::wstring low = ToLower(name);
        const bool isMouse = low.find(L"mouse") != std::wstring::npos || low.find(L"glorious") != std::wstring::npos ||
                             low.find(L"model o") != std::wstring::npos || low.find(L"model d") != std::wstring::npos;
        const bool isHeadset = low.find(L"hs80") != std::wstring::npos || low.find(L"corsair") != std::wstring::npos ||
                               low.find(L"headset") != std::wstring::npos || low.find(L"headphone") != std::wstring::npos ||
                               low.find(L"airpod") != std::wstring::npos;
        if (isMouse && !hasMouse) {
            bestMouse = {PeripheralKind::Mouse, name.empty() ? L"Mouse BT" : name, pct, false, L"Bluetooth", false, false};
            hasMouse = true;
        } else if (isHeadset && !hasHeadset) {
            bestHeadset = {PeripheralKind::Headset, name.empty() ? L"Auriculares BT" : name, pct, false, L"Bluetooth", false, false};
            hasHeadset = true;
        }
    }
    SetupDiDestroyDeviceInfoList(set);
}

std::vector<PeripheralBatteryInfo> QueryAll(bool& headsetDefinitelyOffline) {
    bool hasHeadset = false, hasMouse = false;
    headsetDefinitelyOffline = false;
    PeripheralBatteryInfo bestHeadset{}, bestMouse{};
    QueryHidDevices(hasHeadset, bestHeadset, hasMouse, bestMouse, headsetDefinitelyOffline);
    QueryBluetoothFallback(hasHeadset, bestHeadset, hasMouse, bestMouse);
    std::vector<PeripheralBatteryInfo> out;
    if (hasHeadset) out.push_back(std::move(bestHeadset));
    if (hasMouse) out.push_back(std::move(bestMouse));
    return out;
}

void CheckAlertsLocked(std::vector<PeripheralBatteryInfo>& list, std::vector<PeripheralBatteryInfo>& alerts,
                       bool headsetDefinitelyOffline) {
    bool seenHeadset = false, seenMouse = false;
    for (auto& p : list) {
        const int k = static_cast<int>(p.kind);
        if (p.kind == PeripheralKind::Headset) seenHeadset = true;
        if (p.kind == PeripheralKind::Mouse) seenMouse = true;
        g_missedPollCount[k] = 0;
        g_lastValid[k] = p;

        const bool hadPrev = g_lastSeenPct.count(k) > 0;
        const int prevPct = hadPrev ? g_lastSeenPct[k] : p.percent;
        const bool hadPrevCharging = g_lastSeenCharging.count(k) > 0;
        const bool prevCharging = hadPrevCharging ? g_lastSeenCharging[k] : false;
        const bool wasPresent = g_lastSeenPresent.count(k) > 0 && g_lastSeenPresent[k];
        const std::wstring prevConn = g_lastSeenConn.count(k) ? g_lastSeenConn[k] : L"";
        const bool isPluggedOrCharging = p.charging || p.connection == L"USB";
        g_lastSeenPct[k] = p.percent;
        g_lastSeenCharging[k] = p.charging;
        g_lastSeenConn[k] = p.connection;
        g_lastSeenPresent[k] = true;

        bool emittedAlert = false;
        if (g_firstPollDone &&
            ((p.charging && !prevCharging) || (p.connection == L"USB" && prevConn != L"USB"))) {
            g_notifiedLow[k] = false;
            if (p.percent >= 100) {
                g_notifiedFull[k] = true; g_armedForFull[k] = false;
                p.isFullAlert = true; alerts.push_back(p); emittedAlert = true;
            } else {
                g_notifiedFull[k] = false; g_armedForFull[k] = true;
                p.isChargingAlert = true; alerts.push_back(p); emittedAlert = true;
            }
        } else if (isPluggedOrCharging) {
            g_notifiedLow[k] = false;
            if (p.percent < 100) {
                g_notifiedFull[k] = false; g_armedForFull[k] = true;
            } else if (!g_notifiedFull[k] && (g_armedForFull[k] || (hadPrev && prevPct < 100))) {
                g_notifiedFull[k] = true; g_armedForFull[k] = false;
                p.isFullAlert = true; alerts.push_back(p); emittedAlert = true;
            }
        } else {
            if (p.percent < 100) g_notifiedFull[k] = false;
            if (p.percent > 22) g_notifiedLow[k] = false;
            else if (p.percent <= 15 && p.percent > 0 && !g_notifiedLow[k]) {
                g_notifiedLow[k] = true;
                p.isLowAlert = true; alerts.push_back(p); emittedAlert = true;
            }
        }
        if (g_firstPollDone && !wasPresent && !emittedAlert) {
            p.isConnectedAlert = true;
            alerts.push_back(p);
        }
    }

    auto handleMissing = [&](PeripheralKind kind, bool seen, bool definitelyOffline) {
        if (seen) return;
        const int k = static_cast<int>(kind);
        if (definitelyOffline || (++g_missedPollCount[k] >= 2)) {
            g_lastSeenPresent[k] = false;
            g_lastSeenCharging.erase(k);
            g_lastSeenConn[k].clear();
            g_lastValid.erase(k);
            g_missedPollCount[k] = 0;
        } else if (g_lastValid.count(k)) {
            list.push_back(g_lastValid[k]);
        }
    };
    handleMissing(PeripheralKind::Headset, seenHeadset, headsetDefinitelyOffline);
    handleMissing(PeripheralKind::Mouse, seenMouse, false);
    g_firstPollDone = true;
}

} // namespace

std::vector<PeripheralBatteryInfo> PeripheralBatteryMonitor::GetSnapshot() {
    std::lock_guard<std::mutex> lk(g_mutex);
    return g_cached;
}

void PeripheralBatteryMonitor::RequestRefreshAsync(bool force, std::function<void()> onChanged,
                                                   AlertCallback onAlert) {
    const ULONGLONG now = GetTickCount64();
    {
        std::lock_guard<std::mutex> lk(g_mutex);
        if (!force && g_lastPollMs != 0 && (now - g_lastPollMs) < 2500ULL) return;
    }
    if (g_polling.exchange(true)) return;
    macdock::threadpool::Submit([force, onChanged = std::move(onChanged), onAlert = std::move(onAlert)]() {
        try {
            bool headsetDefinitelyOffline = false;
            auto found = QueryAll(headsetDefinitelyOffline);
            std::vector<PeripheralBatteryInfo> alerts;
            bool changed = false;
            {
                std::lock_guard<std::mutex> lk(g_mutex);
                CheckAlertsLocked(found, alerts, headsetDefinitelyOffline);
                const std::wstring key = SnapshotKey(found);
                g_cached = std::move(found);
                g_lastPollMs = GetTickCount64();
                if (key != g_lastKey) { g_lastKey = key; changed = true; }
            }
            if ((changed || force) && onChanged) onChanged();
            if (onAlert) {
                for (const auto& a : alerts) onAlert(a);
            }
        } catch (...) {
        }
        g_polling.store(false);
    });
}

#endif
