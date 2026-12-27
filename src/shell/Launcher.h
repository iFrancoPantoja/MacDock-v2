#pragma once

#include <string>
#include <vector>

#include "shell/ActivationPolicy.h"
#include "shell/ActivationClose.h"

namespace Launcher {

inline constexpr UINT kLaunchFailed = WM_APP + 113;
inline constexpr UINT kActivationReceipt = WM_APP + 121;
inline constexpr DWORD kActivationDenied = 0xE0010001;
inline constexpr DWORD kTrayActionDenied = 0xE0010003;
inline constexpr DWORD kExitUnverified = 0xE0010004;
inline constexpr DWORD kExitPending = 0xE0010005;
inline constexpr DWORD kRecycleIncomplete = 0xE0010006;
inline constexpr DWORD kFilesPartial = 0xE0010007;
inline constexpr DWORD kTrayMenuUnconfirmed = 0xE0010008;
inline constexpr DWORD kTrayRequestUnconfirmed = 0xE0010009;
inline constexpr DWORD kTrayChanged = 0xE001000A;
inline constexpr DWORD kExitPrompt = 0xE001000B;
inline constexpr DWORD kExitResident = 0xE001000C;
inline constexpr DWORD kExitNoWindow = 0xE001000D;
inline constexpr DWORD kTrayAccessDenied = 0xE001000E;
inline constexpr DWORD kTrayInputExpired = 0xE001000F;
void ReportTrayStatus(DWORD code);
void ReportTrayActionDenied();
void ReportExitUnverified(bool pending = false);
inline constexpr DWORD kElevatedActivationDenied = 0xE0010002;

void SetActivationOwner(HWND hwnd);
bool PollActivationReceipt(bool finalize = false);
void InvalidateWindow(HWND hwnd);
// Non-owning, static, lock-free notification for exact DWM restoration slots.
// The observer runs inside WinEvent and must not call into any UI.
void SetDwmDestroyObserver(void (*observer)(HWND) noexcept) noexcept;
void SetStageDestroyObserver(void (*observer)(HWND) noexcept) noexcept;
activation_policy::WindowKey CurrentWindowKey(HWND hwnd);
activation_policy::Intent BeginIntent();
bool IntentCurrent(const activation_policy::Intent& intent, HWND target = nullptr);
// Explicit tray actions are bound to both the original intent and exact target.
// Movement without a foreground change does not cancel an already requested wake.
bool TrayIntentCurrent(const activation_policy::Intent& intent, HWND target = nullptr);
bool ActivateTrayIfCurrent(activation_policy::WindowKey target, const activation_policy::Intent& intent,
                           HMONITOR monitor = nullptr);
// Stage verifies its destination WindowKey separately. This checks only
// the user's latest switch and foreground, not incidental pointer motion.
bool StageIntentCurrent(const activation_policy::Intent& intent, HWND target);
bool ActivateIfCurrent(activation_policy::WindowKey target, const activation_policy::Intent& intent,
                       HMONITOR monitor = nullptr);
bool CanCollapseWindow(HWND hwnd);

inline const wchar_t* FailureHint(DWORD code) {
    switch (code) {
        case ERROR_FILE_NOT_FOUND:
        case ERROR_PATH_NOT_FOUND:
            return L"No se encontró el destino. Verifica la ruta o el disco; si la app se movió, vuelve a fijarla.";
        case ERROR_FILE_INVALID:
            return L"El destino original cambió o no es válido. Revisa el acceso directo o vuelve a fijarlo.";
        case ERROR_NO_ASSOCIATION:
            return L"No hay una app asociada para abrir esto. Configura una en Ajustes de Windows.";
        case kElevatedActivationDenied:
            return L"No se pudo traer al frente la ventana de Administrador. Usa Alt+Tab para cambiar a ella.";
        case kTrayMenuUnconfirmed:
            return L"Se intentó abrir el menú de la app, pero no se confirmó. Revisa la ventana de la app.";
        case kTrayRequestUnconfirmed:
            return L"Se envió la acción a la app sin confirmación. Revisa la app o su icono de bandeja.";
        case kTrayChanged:
            return L"El icono de bandeja cambió o hay varias instancias. Actualiza y vuelve a intentarlo.";
        case kTrayInputExpired:
            return L"La espera de la bandeja expiró y no se ejecutó la acción. Haz clic de nuevo.";
        case kTrayAccessDenied:
            return L"La app tiene mayores privilegios o Windows denegó el acceso. Hazlo desde la propia app.";
        case kExitPrompt:
            return L"Elige guardar, descartar o cancelar en el diálogo de la app. MacDock no decidirá por ti.";
        case kExitResident:
            return L"La ventana se cerró, pero el proceso sigue abierto. Sal desde el menú de la propia app.";
        case kExitNoWindow:
            return L"No hay una ventana principal segura para cerrar. Sal desde la app o la bandeja de Windows.";
        case kExitUnverified:
            return L"No se pudo verificar la ventana o permisos para cerrar. Inténtalo desde la propia app.";
        case kExitPending:
            return L"La app sigue ejecutándose o canceló el cierre. Confirma el cierre dentro de la app.";
        case kFilesPartial:
            return L"Solo se enviaron los archivos legibles. Revisa la app y reintenta los que faltaron.";
        case kRecycleIncomplete:
            return L"No se confirmó que todo pasara a la Papelera. Verifica la carpeta original y la Papelera.";
        case kTrayActionDenied:
            return L"No se pudo confirmar el estado de la app en bandeja. Hazlo desde la propia app.";
        case kActivationDenied:
            return L"No se pudo traer la ventana al frente. Usa Alt+Tab o inténtalo de nuevo.";
        case ERROR_ACCESS_DENIED:
            return L"Windows denegó el acceso. Revisa los permisos o hazlo desde la propia app.";
        default: return L"Verifica que el destino esté disponible o ábrelo desde el menú Inicio.";
    }
}

// 将指定顶层窗口无闪烁迁移到目标显示器的工作区（自动处理最大化/最小化态与多屏 DPI）。
bool MoveWindowToMonitorWorkArea(HWND hwnd, HMONITOR targetMonitor);

// 启动应用、文件、文件夹、快捷方式、UWP/StartMenu (shell:AppsFolder\...) 或协议 URI (ms-settings: 等)。
// 若传入 targetMonitor，则将新启动/唤醒的窗口自动定位到该显示器工作区；appNameHint 用于辅助识别 AutoGenerated 快捷项。
bool Launch(const std::wstring& target, const std::wstring& args = L"", HMONITOR targetMonitor = nullptr,
            const std::wstring& appNameHint = L"");

// Inicia una aplicación solicitando elevación de administrador (verbo UAC "runas").
bool LaunchAsAdmin(const std::wstring& target, const std::wstring& args = L"");

// 使用指定目标应用（.exe / .lnk / UWP shell:AppsFolder\...）打开一组拖入的文件或文件夹。
// true means the request was queued. The target can still decline it;
// never convert a rejected application drop into a pin or a source delete.
bool OpenFilesWithApp(const std::wstring& appTarget, const std::vector<std::wstring>& files,
                      HMONITOR targetMonitor = nullptr);

// True means the request was handled (including pending verification), not
// that Windows has confirmed foreground ownership. See PollActivationReceipt.
bool ActivateWindow(HWND hwnd, HMONITOR targetMonitor = nullptr, bool forceMaximize = false);

// 最小化指定窗口。
bool MinimizeWindow(HWND hwnd);

// 检测目标窗口是否运行在高完整性级别（管理员提权）导致当前非提权进程受 UIPI 限制无法控制。
bool IsElevatedWindow(HWND hwnd);

// 点击运行中应用图标：前台单窗 -> 最小化并返回被最小化窗口句柄；多窗已在前台 -> 循环切到下一窗；否则置顶激活。
HWND ActivateOrToggleApp(const std::vector<HWND>& hwnds);

// 判断指定顶层窗口是否处于全屏状态（不含普通最大化窗口）。
bool IsWindowFullscreenOnMonitor(HWND hwnd);

// 尝试优雅退出前台全屏应用（浏览器 F11 / 无边框全屏最小化），返回是否成功触发退出。
bool ExitWindowFullscreen(HWND hwnd);

// 窗口快速排布（供快捷分屏、悬停最大化按钮、灵动岛、台前调度与顶部菜单栏「窗口」菜单共用）。
// mode: 0=居中, 1=左半屏, 2=右半屏, 3=最大化, 4=上半屏, 5=下半屏, 6=左上, 7=右上, 8=左下, 9=右下, 10=还原分屏前尺寸
void TileWindow(HWND hwnd, int mode);

// 双窗并排分屏（支持台前调度拖入双窗同屏显示，带 DWM 隐形边框无缝补偿）。
void SnapPairSideBySide(HWND leftHwnd, HWND rightHwnd, HMONITOR monitor = nullptr);

// 发送 Win+Key 系统快捷键。
void SendWinKeyCombo(WORD vk);

// 打开 Windows 快捷面板（兜底保留）。
void OpenQuickSettings();
void OpenWifiFlyout();
void OpenBluetoothSettings();
void FocusSystemTray();

// 解析 .lnk 快捷方式指向的真实目标路径（若非 .lnk 则返回展开后的自身路径）。
std::wstring ResolveShortcutTarget(const std::wstring& target);

// 在资源管理器中打开并高亮选中真实目标文件所在位置（支持 .lnk 自动追踪到真实 .exe）。
bool OpenFileLocation(const std::wstring& target);

// 启动指定应用的官方卸载程序（自动匹配 Windows Uninstall 注册表，UWP 应用引导至已安装应用设置）。
bool UninstallApp(const std::wstring& appName, const std::wstring& target, HWND ownerHwnd = nullptr);

// 温和关闭单个窗口（支持标准 WM_SYSCOMMAND SC_CLOSE、模态子弹窗检测、无系统菜单窗回退 WM_CLOSE 与保护壳窗）。
bool CloseWindowGracefully(HWND hwnd);
// A delayed tray request must never reacquire the same numeric handle as a new target.
bool CloseIfCurrent(activation_policy::WindowKey selected);

// 温和关闭应用的所有窗口（逐一调用 CloseWindowGracefully）。
void CloseWindowsGracefully(const std::vector<HWND>& hwnds);

// Only explicit force-quit menu actions carry a captured window identity and an image path.
void ForceQuitFromMenu(const std::vector<activation_close::Target>& targets);

// 清空系统回收站（附带原生确认对话框）。
void EmptyRecycleBin(HWND ownerHwnd = nullptr);

// 通过 IFileOperation 将拖入回收站图标的文件安全移入回收站（支持撤销）。
bool MoveFilesToRecycleBin(const std::vector<std::wstring>& paths, HWND ownerHwnd = nullptr);

}  // namespace Launcher
