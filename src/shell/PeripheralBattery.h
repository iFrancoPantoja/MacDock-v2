#pragma once

#include <functional>
#include <string>
#include <vector>

enum class PeripheralKind {
    Headset = 0,
    Mouse = 1,
    Other = 2,
};

struct PeripheralBatteryInfo {
    PeripheralKind kind = PeripheralKind::Other;
    std::wstring name;
    int percent = 0;
    bool charging = false;
    std::wstring connection; // L"2.4 GHz", L"USB", L"Bluetooth"
    bool isLowAlert = false;
    bool isFullAlert = false;
    bool isChargingAlert = false;
    bool isConnectedAlert = false;
};

class PeripheralBatteryMonitor {
public:
    using AlertCallback = std::function<void(const PeripheralBatteryInfo&)>;

    static std::vector<PeripheralBatteryInfo> GetSnapshot();
    static void RequestRefreshAsync(bool force, std::function<void()> onChanged,
                                    AlertCallback onAlert = nullptr);
};
