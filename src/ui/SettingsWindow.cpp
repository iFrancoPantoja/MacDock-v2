#include "pch.h"
#include "ui/QueryIme.h"
#include "ui/PanelFit.h"
#include "ui/LookPreview.h"
#include "app/DesignTokens.h"
#include "app/PersonalRepoConfig.h"
#include "shell/ClipboardIO.h"

#include "core/MathUtil.h"
#include "core/StringUtil.h"
#include "render/CompositionHost.h"
#include "render/FontManager.h"
#include "render/GraphicsDevice.h"
#include "render/LiquidGlass.h"
#include "resource.h"
#include "shell/AppResolver.h"
#include "shell/AutoStart.h"
#include "shell/HotkeyManager.h"
#include "shell/IslandHubService.h"
#include "shell/Launcher.h"
#include "shell/MediaSession.h"
#include "shell/SystemAudio.h"
#include "shell/WeatherService.h"
#include "shell/WorkAreaLogic.h"
#include "ui/IPhoneMirrorWindow.h"
#include "ui/MenuBarClockLogic.h"
#include "ui/NotificationLayout.h"
#include "ui/SearchMatchLogic.h"
#include "ui/SettingsWindow.h"
#include "ui/WidgetLayoutLogic.h"

#ifndef DWMWA_USE_HOSTBACKDROPBRUSH
#define DWMWA_USE_HOSTBACKDROPBRUSH 17
#endif

namespace {

constexpr wchar_t kSettingsClass[] = L"MacDockSettingsWindow";
constexpr int kTabCount = 10;
constexpr float kSettingsHeaderH = 58.0f;
constexpr float kSettingsCorner = 15.0f;
constexpr UINT_PTR kTimerLensTravel = 813;
constexpr UINT_PTR kTimerSettingsCaret = 811;
constexpr UINT_PTR kTimerTextCommitDebounce = 812;
constexpr UINT kTextCommitDebounceMs = 450;
constexpr UINT kMsgSettingsAsyncResult = WM_APP + 83;

// 左上角红黄绿三色按钮
constexpr int kCtrlClose = 1;
constexpr int kCtrlMinimize = 2;
constexpr int kCtrlZoomCenter = 3;
constexpr int kCtrlNavBack = 4;
constexpr int kCtrlNavForward = 5;
constexpr int kCtrlTabBase = 10;

// Sliders
constexpr int kCtrlIconSize = 101;
constexpr int kCtrlMagnification = 102;
constexpr int kCtrlCornerRadius = 103;
constexpr int kCtrlBlurRadius = 104;
constexpr int kCtrlGlassOpacity = 105;
constexpr int kCtrlStageMaxGroups = 106;
constexpr int kCtrlBottomMargin = 107;
constexpr int kCtrlMenuBarOpacity = 108;
constexpr int kCtrlAiWarnPct = 110;
constexpr int kCtrlLaunchpadOpacity = 111;
constexpr int kCtrlLaunchpadBlur = 112;
constexpr int kCtrlMenuBarScale = 113;
constexpr int kCtrlGenieDuration = 114;
constexpr int kCtrlWidgetOpacity = 115;
constexpr int kCtrlMenuBarBlur = 116;
constexpr int kCtrlMenuBarBorderOpacity = 117;

// Segments
constexpr int kCtrlDockPosition = 201;
constexpr int kCtrlTaskbarMode = 202;
constexpr int kCtrlStageShortcut = 203;
constexpr int kCtrlWeatherCity = 204;
constexpr int kCtrlDockTheme = 205;
constexpr int kCtrlLooks = 475;
constexpr int kCtrlIndicatorStyle = 206;
constexpr int kCtrlIslandStyle = 207;
constexpr int kCtrlLaunchpadMode = 210;
constexpr int kCtrlWallpaperMode = 211;
constexpr int kCtrlWallpaperInterval = 212;
constexpr int kCtrlAiProviderSel = 213;
constexpr int kCtrlAiUnitSel = 214;
constexpr int kCtrlIPhoneMode = 215;
constexpr int kCtrlDockTintStyle = 216;
constexpr int kCtrlMusicSkin = 217;
constexpr int kCtrlMusicAccent = 218;
constexpr int kCtrlMusicSize = 219;
constexpr int kCtrlEmailAccountSel = 220;
constexpr int kCtrlMenuBarStyle = 221;
constexpr int kCtrlPhoneMirrorTab = 222;
constexpr int kCtrlAndroidMode = 223;
constexpr int kCtrlLaunchpadGlassStyle = 224;
constexpr int kCtrlDockMonitorMode = 225;
constexpr int kCtrlMenuBarPosition = 226;
constexpr int kCtrlBugCategory = 227;
constexpr int kCtrlHarmonyMode = 228;
constexpr int kCtrlNotifQuietPreset = 229;
constexpr int kCtrlMenuBarTextColorMode = 230;
constexpr int kCtrlWidgetSizePreset = 231;
constexpr int kCtrlDockHidePreset = 232;
constexpr int kCtrlMbClockDateStyle = 233;
constexpr int kCtrlMbClockWeekdayStyle = 234;
constexpr int kCtrlMbClockAmPmStyle = 235;
constexpr int kCtrlAndroidKeyboardMode = 236;

// Toggles
constexpr int kCtrlSmartHide = 302;
constexpr int kCtrlHideFullscreen = 303;
constexpr int kCtrlShowUnpinned = 304;
constexpr int kCtrlShowDownloads = 305;
constexpr int kCtrlShowRecycle = 306;
constexpr int kCtrlWindowPreview = 307;
constexpr int kCtrlMinimizeAnim = 308;
constexpr int kCtrlBounce = 309;
constexpr int kCtrlTooltip = 310;
constexpr int kCtrlStageEnabled = 311;
constexpr int kCtrlStageAutoHide = 312;
constexpr int kCtrlMenuBarEnabled = 313;
constexpr int kCtrlMenuBarReserve = 314;
constexpr int kCtrlWidgetsEnabled = 315;
constexpr int kCtrlGlobalHotkeys = 316;
constexpr int kCtrlHotCorners = 317;
constexpr int kCtrlAutoStart = 318;
constexpr int kCtrlReplaceAltTab = 322;
constexpr int kCtrlNotifBanners = 323;
constexpr int kCtrlShowLaunchpad = 324;
constexpr int kCtrlShowDockMusic = 325;
constexpr int kCtrlShowDockTray = 326;
constexpr int kCtrlShowDockPower = 327;
constexpr int kCtrlUseMacIcons = 328;
constexpr int kCtrlDesktopBoxes = 329;
constexpr int kCtrlWidgetClock = 330;
constexpr int kCtrlWidgetWeather = 331;
constexpr int kCtrlWidgetCalendar = 332;
constexpr int kCtrlWidgetSysmon = 333;
constexpr int kCtrlWidgetNote = 334;
constexpr int kCtrlWidgetBattery = 335;
constexpr int kCtrlWidgetMusic = 336;
constexpr int kCtrlWidgetPomodoro = 337;
constexpr int kCtrlIslandEnabled = 340;
constexpr int kCtrlSuppressNativeToast = 342;
constexpr int kCtrlDockReserveWorkArea = 343;
constexpr int kCtrlDockPerMonitorApps = 399;
constexpr int kCtrlIconReflections = 344;
constexpr int kCtrlAttentionBounce = 345;
constexpr int kCtrlRelocateThirdParty = 346;
constexpr int kCtrlIslandAutoCollapse = 347;
constexpr int kCtrlIslandAutoLineMode = 381;
constexpr int kCtrlIslandWeChat = 348;
constexpr int kCtrlAiProviderEnabled = 349;
constexpr int kCtrlEmailEnabled = 350;
constexpr int kCtrlShowDockIPhone = 351;
constexpr int kCtrlIPhoneAutoCrop = 352;
constexpr int kCtrlAutoCheckUpdates = 353;
constexpr int kCtrlDockGlassEnabled = 354;
constexpr int kCtrlAlwaysAutoHide = 355;
constexpr int kCtrlMenuBarAutoHide = 356;
constexpr int kCtrlMusicLyrics = 357;
constexpr int kCtrlMusicEq = 358;
constexpr int kCtrlWidgetAi = 359;
constexpr int kCtrlIPhoneAutoFold = 360;
constexpr int kCtrlLaunchpadDualPane = 361;
constexpr int kCtrlUseAppleFont = 362;
constexpr int kCtrlSyncSysFont = 363;
constexpr int kCtrlAndroidScreenOff = 364;
constexpr int kCtrlAndroidTopmost = 365;
constexpr int kCtrlGameMode = 366;
constexpr int kCtrlHideOnMaximized = 367;
constexpr int kCtrlDockHideOnMaximized = 382;
constexpr int kCtrlWidgetDocs = 368;
constexpr int kCtrlWidgetClipboard = 379;
constexpr int kCtrlRestoreAnim = 380;
constexpr int kCtrlWpRotateCustom = 369;
constexpr int kCtrlMbShowWifi = 370;
constexpr int kCtrlMbShowBluetooth = 371;
constexpr int kCtrlMbShowDisplay = 372;
constexpr int kCtrlMbShowVolume = 373;
constexpr int kCtrlMbShowBattery = 374;
constexpr int kCtrlMbShowSearch = 375;
constexpr int kCtrlMbShowTrayQuick = 376;
constexpr int kCtrlMbShowControlCenter = 377;
constexpr int kCtrlMbShowClock = 378;
constexpr int kCtrlMbShowIme = 383;
constexpr int kCtrlHarmonyScreenOff = 384;
constexpr int kCtrlHarmonyTopmost = 385;
constexpr int kCtrlMinimizeToAppIcon = 386;
constexpr int kCtrlWinDigitHotkeys = 387;
constexpr int kCtrlMouseSideSnap = 388;
constexpr int kCtrlSnapHotkeys = 389;
constexpr int kCtrlNotifDnd = 390;
constexpr int kCtrlNotifQuietEnabled = 391;
constexpr int kCtrlDoubleCtrlSearch = 392;
constexpr int kCtrlMbShowNetSpeed = 393;
constexpr int kCtrlShowDockClock = 394;
constexpr int kCtrlWidgetAviation = 395;
constexpr int kCtrlLaunchpadHideNames = 396;
constexpr int kCtrlMbShowExternalDrive = 397;
constexpr int kCtrlWidgetTransparent = 398;
constexpr int kCtrlMbClock24Hour = 400;
constexpr int kCtrlMbClockShowSeconds = 499;

// Action buttons
constexpr int kCtrlOpenControlCenter = 401;
constexpr int kCtrlOpenNotifCenter = 402;
constexpr int kCtrlOpenWifiSettings = 403;
constexpr int kCtrlOpenLaunchpad = 404;
constexpr int kCtrlOpenMissionControl = 405;
constexpr int kCtrlOpenConfig = 406;
constexpr int kCtrlRestoreDefaults = 407;
constexpr int kCtrlRestoreTaskbar = 408;
constexpr int kCtrlRestoreNativeAltTab = 409;
constexpr int kCtrlResetWidgets = 410;
constexpr int kCtrlRefreshWeather = 411;
constexpr int kCtrlAddDockItem = 412;
constexpr int kCtrlChooseMusicApp = 413;
constexpr int kCtrlResetMusicApp = 414;
constexpr int kCtrlSyncIslandHub = 416;
constexpr int kCtrlImportWallpapers = 417;
constexpr int kCtrlNextWallpaper = 418;
constexpr int kCtrlOpenWallpaperFolder = 419;
constexpr int kCtrlOpenIPhoneMirror = 420;
constexpr int kCtrlInstallAppleUsb = 421;
constexpr int kCtrlCheckUpdates = 422;
constexpr int kCtrlUpgradeNow = 423;
constexpr int kCtrlOpenGitHubRelease = 424;
constexpr int kCtrlOpenDonateFolder = 425;
constexpr int kCtrlConfirmBindEmail = 426;
constexpr int kCtrlUnbindEmail = 427;
constexpr int kCtrlStackAllWidgets = 428;
constexpr int kCtrlUnstackAllWidgets = 429;
constexpr int kCtrlRestoreLpHidden = 430;
constexpr int kCtrlNewDesktopBox = 431;
constexpr int kCtrlAutoOrganizeDesk = 432;
constexpr int kCtrlOpenQuarkDownload = 452;
constexpr int kCtrlImportAppleFont = 433;
constexpr int kCtrlRestoreWinFont = 434;
constexpr int kCtrlOpenAndroidMirror = 435;
constexpr int kCtrlOpenHarmonyMirror = 450;
constexpr int kCtrlHarmonyWirelessDisplay = 451;
constexpr int kCtrlResetMbSystemIcons = 436;
constexpr int kCtrlAddLaunchpadApp = 437;
constexpr int kCtrlChooseDocFolder = 438;
constexpr int kCtrlDissolveAllBoxes = 439;
constexpr int kCtrlSubmitBug = 440;
constexpr int kCtrlToggleAdminLogin = 441;
constexpr int kCtrlVerifyAdminKey = 442;
constexpr int kCtrlLogoutAdmin = 443;
constexpr int kCtrlRefreshBugs = 444;
constexpr int kCtrlOpenBugWebAdmin = 445;
constexpr int kCtrlAddBugImage = 446;
constexpr int kCtrlClearBugImages = 447;
constexpr int kCtrlReloadDynWallpaper = 448;
constexpr int kCtrlRefreshMyBugs = 449;
constexpr int kCtrlAddGameExe = 453;
constexpr int kCtrlAddRunningGame = 454;
constexpr int kCtrlClearGameList = 455;
constexpr int kCtrlClearAllHotkeys = 456;
constexpr int kCtrlNotifQuietStartDec = 457;
constexpr int kCtrlNotifQuietStartInc = 458;
constexpr int kCtrlNotifQuietEndDec = 459;
constexpr int kCtrlNotifQuietEndInc = 460;
constexpr int kCtrlNotifAddMuteDraft = 461;
constexpr int kCtrlNotifAddRunningMute = 462;
constexpr int kCtrlNotifClearMuted = 463;
constexpr int kCtrlApplyWeatherCity = 464;
constexpr int kCtrlAutoWeatherCity = 465;
constexpr int kCtrlResetQuickSearchDoubleCtrl = 466;
constexpr int kCtrlClearSettingsSearch = 467;
constexpr int kCtrlExportPreset = 468;
constexpr int kCtrlImportPreset = 469;
constexpr int kCtrlOpenGitHubIssues = 470;
constexpr int kCtrlOpenBaiduDownload = 471;
constexpr int kCtrlOpenOnboarding = 472;
constexpr int kCtrlResetMbClockFmt = 473;

// Text inputs
constexpr int kCtrlInputAiEndpoint = 501;
constexpr int kCtrlInputAiApiKey = 502;
constexpr int kCtrlInputAiTotal = 503;
constexpr int kCtrlInputAiUsed = 504;
constexpr int kCtrlInputEmailAddr = 505;
constexpr int kCtrlInputEmailHost = 506;
constexpr int kCtrlInputEmailAuth = 507;
constexpr int kCtrlInputIPhoneName = 508;
constexpr int kCtrlInputAndroidAddr = 509;
constexpr int kCtrlInputBugTitle = 510;
constexpr int kCtrlInputBugDesc = 511;
constexpr int kCtrlInputBugContact = 512;
constexpr int kCtrlInputAdminKey = 513;
constexpr int kCtrlInputHarmonyAddr = 514;
constexpr int kCtrlInputMuteApp = 515;
constexpr int kCtrlInputSettingsSearch = 516;
constexpr int kCtrlInputWeatherCity = 517;
constexpr int kCtrlInputMenuBarCustomColor = 518;
constexpr int kCtrlInputMbClockCustomFmt = 519;

// Wallpaper tiles & Admin Bug Action buttons
constexpr int kCtrlWallpaperTileBase = 600;
constexpr int kCtrlBugResolveBase = 1200;
constexpr int kCtrlBugDeleteBase = 1400;
constexpr int kCtrlBugViewImgBase = 1600;
constexpr int kCtrlBugReplyFixedBase = 1800;
constexpr int kCtrlRemoveGameBase = 2200;
constexpr int kCtrlHkRecordBase = 2400;
constexpr int kCtrlHkClearBase = 2420;
constexpr int kCtrlQuickMuteAppBase = 2500;
constexpr int kCtrlRemoveMuteAppBase = 2600;
constexpr int kCtrlWeatherSuggestBase = 2700;
constexpr int kCtrlSearchHitBase = 2800;
constexpr int kCustomHotkeySlotCount = 8;  // 0..6 经典全局热键 + 7 全局索引唤起键

IconBitmap DecodeImageBytesWic(const void* data, size_t size, int maxSide) {
    IconBitmap out;
    if (!data || size == 0) return out;
    winrt::com_ptr<IWICImagingFactory> wic;
    if (FAILED(CoCreateInstance(CLSID_WICImagingFactory, nullptr, CLSCTX_INPROC_SERVER,
                                IID_PPV_ARGS(wic.put()))) ||
        !wic) {
        return out;
    }
    winrt::com_ptr<IWICStream> stream;
    if (FAILED(wic->CreateStream(stream.put())) || !stream) return out;
    if (FAILED(stream->InitializeFromMemory(reinterpret_cast<WICInProcPointer>(const_cast<void*>(data)),
                                            static_cast<DWORD>(size)))) {
        return out;
    }
    winrt::com_ptr<IWICBitmapDecoder> dec;
    if (FAILED(wic->CreateDecoderFromStream(stream.get(), nullptr, WICDecodeMetadataCacheOnDemand,
                                            dec.put())) ||
        !dec) {
        return out;
    }
    winrt::com_ptr<IWICBitmapFrameDecode> frame;
    if (FAILED(dec->GetFrame(0, frame.put())) || !frame) return out;
    UINT sw = 0, sh = 0;
    if (FAILED(frame->GetSize(&sw, &sh)) || sw == 0 || sh == 0) return out;

    const float scale = std::min(1.0f, static_cast<float>(maxSide) / static_cast<float>(std::max(sw, sh)));
    const UINT dw = std::max<UINT>(32, static_cast<UINT>(std::lround(sw * scale)));
    const UINT dh = std::max<UINT>(32, static_cast<UINT>(std::lround(sh * scale)));

    winrt::com_ptr<IWICBitmapScaler> scaler;
    if (FAILED(wic->CreateBitmapScaler(scaler.put())) || !scaler) return out;
    if (FAILED(scaler->Initialize(frame.get(), dw, dh, WICBitmapInterpolationModeFant))) return out;

    winrt::com_ptr<IWICFormatConverter> conv;
    if (FAILED(wic->CreateFormatConverter(conv.put())) || !conv) return out;
    if (FAILED(conv->Initialize(scaler.get(), GUID_WICPixelFormat32bppPBGRA, WICBitmapDitherTypeNone,
                                nullptr, 0.0, WICBitmapPaletteTypeCustom))) {
        return out;
    }
    out.width = static_cast<int>(dw);
    out.height = static_cast<int>(dh);
    out.bgra.resize(static_cast<size_t>(dw) * dh * 4);
    if (FAILED(conv->CopyPixels(nullptr, dw * 4, static_cast<UINT>(out.bgra.size()), out.bgra.data()))) {
        return {};
    }
    return out;
}

IconBitmap LoadResourceOrOverrideImage(HINSTANCE hInst, int resId, const std::wstring& overridePath,
                                       int maxSide) {
    if (!overridePath.empty() && GetFileAttributesW(overridePath.c_str()) != INVALID_FILE_ATTRIBUTES) {
        std::ifstream ifs(std::filesystem::path(overridePath), std::ios::binary);
        if (ifs.is_open()) {
            std::vector<char> bytes((std::istreambuf_iterator<char>(ifs)), std::istreambuf_iterator<char>());
            if (!bytes.empty()) {
                IconBitmap custom = DecodeImageBytesWic(bytes.data(), bytes.size(), maxSide);
                if (!custom.Empty()) return custom;
            }
        }
    }
    HRSRC hRes = FindResourceW(hInst, MAKEINTRESOURCEW(resId), RT_RCDATA);
    if (!hRes) return {};
    HGLOBAL hMem = LoadResource(hInst, hRes);
    const DWORD sz = SizeofResource(hInst, hRes);
    const void* ptr = hMem ? LockResource(hMem) : nullptr;
    if (!ptr || sz == 0) return {};
    return DecodeImageBytesWic(ptr, sz, maxSide);
}

struct TabVisualMeta {
    const wchar_t* title;
    const wchar_t* subtitle;
    D2D1_COLOR_F topColor;
    D2D1_COLOR_F botColor;
};

const TabVisualMeta& GetTabMeta(int tabIndex) {
    static const TabVisualMeta kMeta[kTabCount] = {
        {L"Apariencia del Dock", L"Iconos, cristal líquido, tamaño y controles de música",
         D2D1::ColorF(0.10f, 0.56f, 1.00f, 1.0f), D2D1::ColorF(0.32f, 0.34f, 0.94f, 1.0f)},
        {L"Comportamiento", L"Posición, autoocultado, modo gaming y minimización",
         D2D1::ColorF(0.42f, 0.36f, 0.96f, 1.0f), D2D1::ColorF(0.68f, 0.28f, 0.88f, 1.0f)},
        {L"Barra superior", L"Barra superior, reloj, iconos del sistema y notificaciones",
         D2D1::ColorF(1.00f, 0.30f, 0.28f, 1.0f), D2D1::ColorF(0.96f, 0.20f, 0.42f, 1.0f)},
        {L"Fondos de pantalla", L"Explora fondos locales y configura rotación automática",
         D2D1::ColorF(0.14f, 0.72f, 0.96f, 1.0f), D2D1::ColorF(0.18f, 0.80f, 0.48f, 1.0f)},
        {L"Widgets y Escritorio", L"Widgets, cajas de escritorio y clima",
         D2D1::ColorF(1.00f, 0.62f, 0.08f, 1.0f), D2D1::ColorF(0.98f, 0.38f, 0.16f, 1.0f)},
        {L"Espejo móvil", L"Conecta dispositivos iPhone, Android o HarmonyOS",
         D2D1::ColorF(0.06f, 0.52f, 1.00f, 1.0f), D2D1::ColorF(0.16f, 0.74f, 0.92f, 1.0f)},
        {L"Launchpad y Atajos", L"Launchpad, búsqueda rápida, portapapeles y atajos",
         D2D1::ColorF(0.44f, 0.46f, 0.52f, 1.0f), D2D1::ColorF(0.28f, 0.30f, 0.36f, 1.0f)},
        {L"Acerca de y versión", L"Información de versión de MacDock v2",
         D2D1::ColorF(0.20f, 0.78f, 0.36f, 1.0f), D2D1::ColorF(0.14f, 0.66f, 0.72f, 1.0f)},
        {L"Acerca de MacDock v2", L"Edición personal en español basada en proyecto MIT",
         D2D1::ColorF(1.00f, 0.22f, 0.42f, 1.0f), D2D1::ColorF(0.96f, 0.42f, 0.56f, 1.0f)},
        {L"Comentarios", L"Describe un problema, adjunta captura o revisa estado",
         D2D1::ColorF(1.00f, 0.68f, 0.06f, 1.0f), D2D1::ColorF(0.96f, 0.50f, 0.04f, 1.0f)},
    };
    return kMeta[std::clamp(tabIndex, 0, kTabCount - 1)];
}

void DrawMacSettingsBadgeIcon(ID2D1DeviceContext* ctx, int tabIndex, const D2D1_RECT_F& rc, float s) {
    if (!ctx) return;
    const auto& meta = GetTabMeta(tabIndex);
    const float w = rc.right - rc.left;
    const float h = rc.bottom - rc.top;
    const float rad = std::min(w, h) * 0.26f;
    const D2D1_ROUNDED_RECT rr = D2D1::RoundedRect(rc, rad, rad);

    const D2D1_GRADIENT_STOP stops[2] = {{0.0f, meta.topColor}, {1.0f, meta.botColor}};
    winrt::com_ptr<ID2D1GradientStopCollection> col;
    winrt::com_ptr<ID2D1LinearGradientBrush> bgBr;
    if (SUCCEEDED(ctx->CreateGradientStopCollection(stops, 2, col.put())) &&
        SUCCEEDED(ctx->CreateLinearGradientBrush(
            D2D1::LinearGradientBrushProperties(D2D1::Point2F(rc.left, rc.top), D2D1::Point2F(rc.left, rc.bottom)),
            col.get(), bgBr.put()))) {
        ctx->FillRoundedRectangle(rr, bgBr.get());
    }
    winrt::com_ptr<ID2D1SolidColorBrush> rimB, fgB, softFgB;
    ctx->CreateSolidColorBrush(D2D1::ColorF(1.0f, 1.0f, 1.0f, 0.28f), rimB.put());
    ctx->CreateSolidColorBrush(D2D1::ColorF(1.0f, 1.0f, 1.0f, 0.97f), fgB.put());
    ctx->CreateSolidColorBrush(D2D1::ColorF(1.0f, 1.0f, 1.0f, 0.62f), softFgB.put());
    if (rimB) ctx->DrawRoundedRectangle(rr, rimB.get(), std::max(0.75f, 0.75f * s));
    if (!fgB) return;

    const float cx = (rc.left + rc.right) * 0.5f;
    const float cy = (rc.top + rc.bottom) * 0.5f;
    const float u = std::min(w, h) / 22.0f;
    const float st = std::max(1.1f, 1.45f * u);

    switch (std::clamp(tabIndex, 0, kTabCount - 1)) {
        case 0: {  // 程序坞外观：底部 Dock 条 + 3 图标方块
            ctx->FillRoundedRectangle(
                D2D1::RoundedRect(D2D1::RectF(cx - 7.2f * u, cy + 1.5f * u, cx + 7.2f * u, cy + 5.8f * u),
                                  2.0f * u, 2.0f * u),
                softFgB.get());
            for (int k = -1; k <= 1; ++k) {
                const float ix = cx + static_cast<float>(k) * 4.2f * u;
                ctx->FillRoundedRectangle(
                    D2D1::RoundedRect(D2D1::RectF(ix - 1.5f * u, cy - 3.6f * u, ix + 1.5f * u, cy - 0.6f * u),
                                      0.8f * u, 0.8f * u),
                    fgB.get());
            }
            break;
        }
        case 1: {  // 行为与游戏模式：macOS 双开关滑槽
            ctx->FillRoundedRectangle(
                D2D1::RoundedRect(D2D1::RectF(cx - 6.2f * u, cy - 4.8f * u, cx + 6.2f * u, cy - 0.6f * u),
                                  2.1f * u, 2.1f * u),
                softFgB.get());
            ctx->FillEllipse(D2D1::Ellipse(D2D1::Point2F(cx + 3.6f * u, cy - 2.7f * u), 1.6f * u, 1.6f * u),
                             fgB.get());
            ctx->DrawRoundedRectangle(
                D2D1::RoundedRect(D2D1::RectF(cx - 6.2f * u, cy + 0.8f * u, cx + 6.2f * u, cy + 5.0f * u),
                                  2.1f * u, 2.1f * u),
                fgB.get(), 1.15f * u);
            ctx->FillEllipse(D2D1::Ellipse(D2D1::Point2F(cx - 3.6f * u, cy + 2.9f * u), 1.5f * u, 1.5f * u),
                             fgB.get());
            break;
        }
        case 2: {  // 菜单栏与通知：精致通知铃铛
            ctx->DrawRoundedRectangle(
                D2D1::RoundedRect(D2D1::RectF(cx - 4.0f * u, cy - 5.2f * u, cx + 4.0f * u, cy + 2.8f * u),
                                  3.6f * u, 3.6f * u),
                fgB.get(), st);
            ctx->DrawLine(D2D1::Point2F(cx - 5.8f * u, cy + 2.8f * u), D2D1::Point2F(cx + 5.8f * u, cy + 2.8f * u),
                          fgB.get(), st);
            ctx->FillEllipse(D2D1::Ellipse(D2D1::Point2F(cx, cy + 5.2f * u), 1.4f * u, 1.4f * u), fgB.get());
            break;
        }
        case 3: {  // 壁纸：画框 + 山峰 + 太阳
            ctx->DrawRoundedRectangle(
                D2D1::RoundedRect(D2D1::RectF(cx - 6.5f * u, cy - 5.2f * u, cx + 6.5f * u, cy + 5.2f * u),
                                  2.0f * u, 2.0f * u),
                fgB.get(), 1.25f * u);
            ctx->FillEllipse(D2D1::Ellipse(D2D1::Point2F(cx - 2.6f * u, cy - 1.8f * u), 1.6f * u, 1.6f * u),
                             fgB.get());
            ctx->DrawLine(D2D1::Point2F(cx - 4.8f * u, cy + 3.6f * u), D2D1::Point2F(cx - 0.8f * u, cy - 0.6f * u),
                          fgB.get(), 1.25f * u);
            ctx->DrawLine(D2D1::Point2F(cx - 0.8f * u, cy - 0.6f * u), D2D1::Point2F(cx + 2.2f * u, cy + 2.2f * u),
                          fgB.get(), 1.25f * u);
            ctx->DrawLine(D2D1::Point2F(cx + 1.2f * u, cy + 1.2f * u), D2D1::Point2F(cx + 4.6f * u, cy - 1.4f * u),
                          fgB.get(), 1.25f * u);
            break;
        }
        case 4: {  // 收纳框与小组件：2x2 圆角小组件网格
            const float g = 1.2f * u;
            const float b = 4.5f * u;
            ctx->FillRoundedRectangle(D2D1::RoundedRect(D2D1::RectF(cx - b - g, cy - b - g, cx - g, cy - g),
                                                        1.2f * u, 1.2f * u),
                                      fgB.get());
            ctx->FillRoundedRectangle(D2D1::RoundedRect(D2D1::RectF(cx + g, cy - b - g, cx + b + g, cy - g),
                                                        1.2f * u, 1.2f * u),
                                      softFgB.get());
            ctx->FillRoundedRectangle(D2D1::RoundedRect(D2D1::RectF(cx - b - g, cy + g, cx - g, cy + b + g),
                                                        1.2f * u, 1.2f * u),
                                      softFgB.get());
            ctx->FillRoundedRectangle(D2D1::RoundedRect(D2D1::RectF(cx + g, cy + g, cx + b + g, cy + b + g),
                                                        1.2f * u, 1.2f * u),
                                      fgB.get());
            break;
        }
        case 5: {  // 手机屏幕镜像：手机轮廓 + 屏幕高光
            ctx->DrawRoundedRectangle(
                D2D1::RoundedRect(D2D1::RectF(cx - 4.0f * u, cy - 6.4f * u, cx + 4.0f * u, cy + 6.4f * u),
                                  1.8f * u, 1.8f * u),
                fgB.get(), st);
            ctx->FillRoundedRectangle(
                D2D1::RoundedRect(D2D1::RectF(cx - 1.6f * u, cy - 4.8f * u, cx + 1.6f * u, cy - 3.6f * u),
                                  0.6f * u, 0.6f * u),
                fgB.get());
            ctx->DrawLine(D2D1::Point2F(cx - 1.8f * u, cy + 4.4f * u), D2D1::Point2F(cx + 1.8f * u, cy + 4.4f * u),
                          fgB.get(), 1.15f * u);
            break;
        }
        case 6: {  // 启动台与快捷键：macOS ⌘ Command 标志
            const float o = 3.2f * u;
            const float rr2 = 1.8f * u;
            ctx->DrawRoundedRectangle(
                D2D1::RoundedRect(D2D1::RectF(cx - o, cy - o, cx + o, cy + o), 0.5f * u, 0.5f * u), fgB.get(),
                1.25f * u);
            const float d = 4.2f * u;
            ctx->DrawEllipse(D2D1::Ellipse(D2D1::Point2F(cx - d, cy - d), rr2, rr2), fgB.get(), 1.2f * u);
            ctx->DrawEllipse(D2D1::Ellipse(D2D1::Point2F(cx + d, cy - d), rr2, rr2), fgB.get(), 1.2f * u);
            ctx->DrawEllipse(D2D1::Ellipse(D2D1::Point2F(cx - d, cy + d), rr2, rr2), fgB.get(), 1.2f * u);
            ctx->DrawEllipse(D2D1::Ellipse(D2D1::Point2F(cx + d, cy + d), rr2, rr2), fgB.get(), 1.2f * u);
            break;
        }
        case 7: {  // 版本更新与日志：向上的云端升级箭头
            ctx->DrawLine(D2D1::Point2F(cx, cy + 5.2f * u), D2D1::Point2F(cx, cy - 4.8f * u), fgB.get(), st);
            ctx->DrawLine(D2D1::Point2F(cx - 3.8f * u, cy - 1.2f * u), D2D1::Point2F(cx, cy - 5.2f * u), fgB.get(),
                          st);
            ctx->DrawLine(D2D1::Point2F(cx + 3.8f * u, cy - 1.2f * u), D2D1::Point2F(cx, cy - 5.2f * u), fgB.get(),
                          st);
            ctx->DrawLine(D2D1::Point2F(cx - 4.6f * u, cy + 5.4f * u), D2D1::Point2F(cx + 4.6f * u, cy + 5.4f * u),
                          softFgB.get(), 1.3f * u);
            break;
        }
        case 8: {  // 支持开发者：简洁心形
            ctx->FillEllipse(D2D1::Ellipse(D2D1::Point2F(cx - 2.6f * u, cy - 1.6f * u), 3.0f * u, 3.0f * u),
                             fgB.get());
            ctx->FillEllipse(D2D1::Ellipse(D2D1::Point2F(cx + 2.6f * u, cy - 1.6f * u), 3.0f * u, 3.0f * u),
                             fgB.get());
            winrt::com_ptr<ID2D1Factory> fac;
            ctx->GetFactory(fac.put());
            winrt::com_ptr<ID2D1PathGeometry> heart;
            if (fac && SUCCEEDED(fac->CreatePathGeometry(heart.put())) && heart) {
                winrt::com_ptr<ID2D1GeometrySink> sink;
                if (SUCCEEDED(heart->Open(sink.put())) && sink) {
                    sink->BeginFigure(D2D1::Point2F(cx - 5.3f * u, cy - 0.4f * u), D2D1_FIGURE_BEGIN_FILLED);
                    sink->AddLine(D2D1::Point2F(cx, cy + 5.6f * u));
                    sink->AddLine(D2D1::Point2F(cx + 5.3f * u, cy - 0.4f * u));
                    sink->EndFigure(D2D1_FIGURE_END_CLOSED);
                    sink->Close();
                    ctx->FillGeometry(heart.get(), fgB.get());
                }
            }
            break;
        }
        default: {  // 问题反馈：对话气泡 + 感叹点
            ctx->DrawRoundedRectangle(
                D2D1::RoundedRect(D2D1::RectF(cx - 6.0f * u, cy - 5.0f * u, cx + 6.0f * u, cy + 3.2f * u),
                                  3.2f * u, 3.2f * u),
                fgB.get(), 1.3f * u);
            ctx->DrawLine(D2D1::Point2F(cx - 2.2f * u, cy + 3.2f * u), D2D1::Point2F(cx - 4.2f * u, cy + 6.0f * u),
                          fgB.get(), 1.25f * u);
            ctx->FillEllipse(D2D1::Ellipse(D2D1::Point2F(cx - 2.4f * u, cy - 0.9f * u), 1.0f * u, 1.0f * u),
                             fgB.get());
            ctx->FillEllipse(D2D1::Ellipse(D2D1::Point2F(cx, cy - 0.9f * u), 1.0f * u, 1.0f * u), fgB.get());
            ctx->FillEllipse(D2D1::Ellipse(D2D1::Point2F(cx + 2.4f * u, cy - 0.9f * u), 1.0f * u, 1.0f * u),
                             fgB.get());
            break;
        }
    }
}

void DrawSearchMagnifier(ID2D1DeviceContext* ctx, float cx, float cy, float radius, ID2D1Brush* brush, float s) {
    if (!ctx || !brush) return;
    ctx->DrawEllipse(D2D1::Ellipse(D2D1::Point2F(cx - 0.8f * s, cy - 0.8f * s), radius, radius), brush,
                     std::max(1.1f, 1.25f * s));
    const float off = radius * 0.72f;
    ctx->DrawLine(D2D1::Point2F(cx - 0.8f * s + off, cy - 0.8f * s + off),
                  D2D1::Point2F(cx + radius * 1.15f, cy + radius * 1.15f), brush, std::max(1.2f, 1.4f * s));
}

}  // namespace

SettingsWindow::~SettingsWindow() {
    if (m_asyncBridge) {
        std::lock_guard<std::mutex> lk(m_asyncBridge->mu);
        m_asyncBridge->alive.store(false, std::memory_order_release);
        m_asyncBridge->hwnd = nullptr;
        m_asyncBridge->queue.clear();
    }
    if (m_hwnd) {
        KillTimer(m_hwnd, kTimerSettingsCaret);
        KillTimer(m_hwnd, kTimerLensTravel);
        KillTimer(m_hwnd, kTimerTextCommitDebounce);
        DestroyWindow(m_hwnd);
        m_hwnd = nullptr;
    }
}

void SettingsWindow::PostUiTaskToBridge(const std::shared_ptr<AsyncUiBridge>& bridge, std::function<void()> fn) {
    if (!bridge || !fn) return;
    HWND target = nullptr;
    {
        std::lock_guard<std::mutex> lk(bridge->mu);
        if (!bridge->alive.load(std::memory_order_acquire) || !bridge->hwnd) return;
        bridge->queue.push_back(std::move(fn));
        target = bridge->hwnd;
    }
    if (target && IsWindow(target)) {
        PostMessageW(target, kMsgSettingsAsyncResult, 0, 0);
    }
}

void SettingsWindow::PostUiTask(std::function<void()> fn) {
    PostUiTaskToBridge(m_asyncBridge, std::move(fn));
}

void SettingsWindow::DrainUiTasks() {
    auto bridge = m_asyncBridge;
    if (!bridge) return;
    std::deque<std::function<void()>> batch;
    {
        std::lock_guard<std::mutex> lk(bridge->mu);
        if (!bridge->alive.load(std::memory_order_acquire)) return;
        batch.swap(bridge->queue);
    }
    for (auto& fn : batch) {
        if (!bridge->alive.load(std::memory_order_acquire)) break;
        if (fn) fn();
    }
}

void SettingsWindow::ScheduleTextCommitDebounce() {
    if (m_hwnd) {
        SetTimer(m_hwnd, kTimerTextCommitDebounce, kTextCommitDebounceMs, nullptr);
    }
}

void SettingsWindow::FlushPendingTextCommit() {
    if (m_hwnd) {
        KillTimer(m_hwnd, kTimerTextCommitDebounce);
    }
    if (!m_textInputDirty) return;
    m_textInputDirty = false;
    if (m_callbacks.onConfigChanged) {
        m_callbacks.onConfigChanged(m_config, true);
    }
}

const SettingsWindow::ControlItem* SettingsWindow::FindControlById(int id) const {
    if (id == 0) return nullptr;
    for (const auto& c : m_controls) {
        if (c.kind == ControlKind::TextInput && c.id == id) return &c;
    }
    return nullptr;
}

void SettingsWindow::LoadAiQuotaDrafts() {
    if (m_config.aiProviders.empty()) m_config.aiProviders = DockConfig::DefaultAiProviders();
    const size_t idx = std::clamp<size_t>(static_cast<size_t>(m_selectedAiIdx), 0, m_config.aiProviders.size() - 1);
    wchar_t b1[32]{}, b2[32]{};
    swprintf_s(b1, L"%.2f", m_config.aiProviders[idx].totalQuota);
    swprintf_s(b2, L"%.2f", m_config.aiProviders[idx].usedQuota);
    m_draftAiTotal = b1;
    m_draftAiUsed = b2;
}

void SettingsWindow::ResetCaretBlink() {
    m_caretBlinkOn = true;
    if (m_hwnd && m_focusedInputId != 0) {
        SetTimer(m_hwnd, kTimerSettingsCaret, 520, nullptr);
    }
}

void SettingsWindow::FocusTextInput(int id, bool selectAll) {
    const bool changed = (m_focusedInputId != id);
    if (changed && m_focusedInputId != 0) {
        FlushPendingTextCommit();
        if (m_focusedInputId == kCtrlInputAiTotal || m_focusedInputId == kCtrlInputAiUsed) {
            LoadAiQuotaDrafts();
        }
    }
    m_focusedInputId = id;
    m_selectingText = false;
    if (changed) {
        m_pendingHighSurrogate = 0;
    }
    const std::wstring cur = GetTextInputValue(id);
    if (changed) {
        m_editState = {};
        if (selectAll) {
            text_edit::SelectAll(cur, m_editState);
        } else {
            m_editState.ResetToEnd(cur.size());
        }
    } else {
        m_editState.Clamp(cur.size());
    }
    ResetCaretBlink();
}

void SettingsWindow::BlurTextInput() {
    m_pendingHighSurrogate = 0;
    FlushPendingTextCommit();
    if (m_focusedInputId == 0) return;
    if (m_focusedInputId == kCtrlInputAiTotal || m_focusedInputId == kCtrlInputAiUsed) {
        LoadAiQuotaDrafts();
    }
    m_focusedInputId = 0;
    m_selectingText = false;
    m_editState.imeComp.clear();
    if (m_hwnd) KillTimer(m_hwnd, kTimerSettingsCaret);
}

void SettingsWindow::SyncFocusedImePos() {
    if (!m_hwnd || m_focusedInputId == 0) return;
    const ControlItem* ci = FindControlById(m_focusedInputId);
    if (!ci) return;
    if (HIMC himc = ImmGetContext(m_hwnd)) {
        const float scrollOff = ci->fixedSidebar ? 0.0f : m_scrollDip;
        const float boxLeftPx = (m_shadowPad + ci->interactiveRect.x + 9.0f) * m_dpiScale;
        const float boxTopPx = (m_shadowPad + ci->interactiveRect.y - scrollOff +
                                (ci->multiline ? 6.0f : 0.0f)) * m_dpiScale;
        const LONG ix = static_cast<LONG>(std::lround(boxLeftPx + m_lastCaretRes.caretRelX));
        const LONG iy = static_cast<LONG>(
            std::lround(boxTopPx + m_lastCaretRes.caretRelY + m_lastCaretRes.caretH + 4.0f * m_dpiScale));
        COMPOSITIONFORM cf{};
        cf.dwStyle = CFS_POINT;
        cf.ptCurrentPos = {ix, iy};
        ImmSetCompositionWindow(himc, &cf);
        CANDIDATEFORM cand{};
        cand.dwIndex = 0;
        cand.dwStyle = CFS_CANDIDATEPOS;
        cand.ptCurrentPos = {ix, iy};
        ImmSetCandidateWindow(himc, &cand);
        ImmReleaseContext(m_hwnd, himc);
    }
}

void SettingsWindow::ReleaseSurfaces() {
    m_wechatQrGpu = nullptr;
    m_alipayQrGpu = nullptr;
    m_wpThumbGpuCache.clear();
    m_bugAttachGpus.clear();
    if (m_wallpaperMgr) {
        m_wallpaperMgr->TrimDecodedThumbnails();
    }
    m_glass.ReleaseSurfaces();
}

void SettingsWindow::Initialize(HINSTANCE hInst, CompositionHost& host, GraphicsDevice& gfx,
                                WallpaperManager* wallpaperMgr, UpdateChecker* updateChecker,
                                BugReportService* bugService, SettingsCallbacks callbacks) {
    m_hInst = hInst;
    m_gfx = &gfx;
    m_wallpaperMgr = wallpaperMgr;
    m_updateChecker = updateChecker;
    m_bugService = bugService;
    m_callbacks = std::move(callbacks);

    HICON hBigIcon = static_cast<HICON>(
        LoadImageW(hInst, MAKEINTRESOURCEW(IDI_APPICON), IMAGE_ICON, 32, 32, LR_DEFAULTCOLOR));
    HICON hSmallIcon = static_cast<HICON>(
        LoadImageW(hInst, MAKEINTRESOURCEW(IDI_APPICON), IMAGE_ICON, 16, 16, LR_DEFAULTCOLOR));

    WNDCLASSEXW wc{};
    wc.cbSize = sizeof(wc);
    wc.hInstance = hInst;
    wc.hIcon = hBigIcon;
    wc.hIconSm = hSmallIcon;
    wc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
    wc.lpfnWndProc = &SettingsWindow::WndProc;
    wc.lpszClassName = kSettingsClass;
    RegisterClassExW(&wc);

    const std::wstring settingsTitle = std::wstring(L"MacDock v") + kMacDockVersionW + L" Preferencias";
    m_hwnd = CreateWindowExW(WS_EX_NOREDIRECTIONBITMAP | WS_EX_APPWINDOW, kSettingsClass,
                             settingsTitle.c_str(), WS_POPUP | WS_MINIMIZEBOX | WS_SYSMENU, 0, 0, 890, 724,
                             nullptr, nullptr, hInst, this);
    if (!m_hwnd) return;
    if (hBigIcon) SendMessageW(m_hwnd, WM_SETICON, ICON_BIG, reinterpret_cast<LPARAM>(hBigIcon));
    if (hSmallIcon) SendMessageW(m_hwnd, WM_SETICON, ICON_SMALL, reinterpret_cast<LPARAM>(hSmallIcon));
    if (m_asyncBridge) {
        std::lock_guard<std::mutex> lk(m_asyncBridge->mu);
        m_asyncBridge->hwnd = m_hwnd;
        m_asyncBridge->alive.store(true, std::memory_order_release);
    }

    const BOOL enableBackdrop = TRUE;
    DwmSetWindowAttribute(m_hwnd, DWMWA_USE_HOSTBACKDROPBRUSH, &enableBackdrop, sizeof(enableBackdrop));
    m_glass.Attach(m_hwnd, host, gfx, true);
    BuildLayout();
}

void SettingsWindow::LoadEmailDraftFromSelection() {
    if (m_selectedEmailIdx >= 0 && static_cast<size_t>(m_selectedEmailIdx) < m_config.emailAccounts.size()) {
        const auto& acc = m_config.emailAccounts[m_selectedEmailIdx];
        m_draftEmailAddr = acc.address;
        m_draftEmailHost = acc.imapHost;
        m_draftEmailAuth = acc.authCode;
    } else if (m_config.emailAccounts.empty() && !m_config.emailAddress.empty()) {
        m_draftEmailAddr = m_config.emailAddress;
        m_draftEmailHost = m_config.emailImapHost;
        m_draftEmailAuth = m_config.emailAuthCode;
    } else {
        m_draftEmailAddr.clear();
        m_draftEmailHost.clear();
        m_draftEmailAuth.clear();
    }
}

void SettingsWindow::LoadDonationQrBitmaps() {
    const std::wstring donateDir = Str::RoamingDataDir() + L"\\donate";
    if (m_wechatQrBmp.Empty()) {
        m_wechatQrBmp = LoadResourceOrOverrideImage(m_hInst, IDR_DONATE_WECHAT,
                                                    donateDir + L"\\wechat_qr.jpg", 380);
    }
    if (m_alipayQrBmp.Empty()) {
        m_alipayQrBmp = LoadResourceOrOverrideImage(m_hInst, IDR_DONATE_ALIPAY,
                                                    donateDir + L"\\alipay_qr.jpg", 380);
    }
}

void SettingsWindow::ApplyWeatherCitySearch(const std::wstring& rawCity) {
    const std::wstring trimmed = Str::Trim(rawCity);
    if (trimmed.empty() || trimmed == L"Automático" || trimmed == L"Ubicación automática" ||
        _wcsicmp(trimmed.c_str(), L"auto") == 0) {
        m_config.weatherCity.clear();
        m_weatherCityDraft.clear();
        m_weatherSearchHint = L"Cambiado a ubicación automática. Actualizando el clima…";
    } else {
        WeatherCityMatch matched{};
        if (WeatherService::LookupBuiltInCity(trimmed, matched)) {
            m_config.weatherCity = matched.displayName;
            m_weatherCityDraft = matched.displayName;
            m_weatherSearchHint = L"Ciudad cambiada a «" + matched.displayName +
                                  (matched.province.empty() ? L"" : (L" · " + matched.province)) +
                                  L"». Obteniendo clima actual…";
        } else {
            m_config.weatherCity = trimmed;
            m_weatherCityDraft = trimmed;
            m_weatherSearchHint = L"Ciudad cambiada a «" + trimmed + L"». Buscando datos del clima…";
        }
    }
    if (m_callbacks.onConfigChanged) m_callbacks.onConfigChanged(m_config, true);
    if (m_callbacks.onRefreshWeather) m_callbacks.onRefreshWeather();
    BuildLayout();
    RedrawContent();
}

std::vector<SettingsWindow::SettingsSearchHit> SettingsWindow::QuerySettingsSearch(
    const std::wstring& query) const {
    const std::wstring q = Str::Trim(query);
    if (q.empty()) return {};

    struct CatalogItem {
        int tab;
        const wchar_t* title;
        const wchar_t* subtitle;
        const wchar_t* keywords;
        const wchar_t* sectionKeyword;
    };
    static const CatalogItem kCatalog[] = {
        {0, L"Iniciar con Windows", L"Elige si MacDock v2 inicia automáticamente con Windows",
         L"开机 自启 启动 登录 autostart startup boot", L"Iniciar con Windows"},
        {0, L"Estilos Liquid Glass", L"Amanecer, Noche y Enfoque (con deshacer)",
         L"外观 主题 方案 晨曦 夜航 专注 微澜 Veyrell", L"Estilos Liquid Glass"},
        {0, L"Liquid Glass e iconos", L"Personaliza el cristal líquido, tinte, iconos y reflejos del Dock",
         L"外观 毛玻璃 透明 纯液态玻璃 液态玻璃 主题 色调 倒影 图标 材质 预设 导出 导入 备份 迁移 lume liquid glass theme preset export import dock", L"Apariencia y Liquid Glass"},
        {0, L"Tamaño e intensidad de lupa", L"Ampliación, espaciado, esquinas, desenfoque y opacidad",
         L"尺寸 大小 放大 鱼眼 圆角 模糊 透明度 浓度 间距 size magnification blur opacity", L"Tamaño y ampliación"},
        {0, L"Reproductor de música", L"Apariencia del reproductor de música en el Dock",
         L"音乐 歌词 胶囊 网易云 qq音乐 apple music spotify 音柱 播放器", L"Reproductor de música"},
        {0, L"Fuentes y sistema", L"Importa fuentes .ttf/.otf o restaura la predeterminada",
         L"字体 苹果 苹方 sf pro 鸿蒙 渲染 font", L"Tipografía estilo macOS"},
        {1, L"Barra de tareas de Windows", L"Elige ocultar o mantener la barra de tareas de Windows",
         L"任务栏 taskbar appbar 避让 隐藏", L"Posición y autoocultado"},
        {1, L"Posición y autoocultado", L"Posición del Dock, monitores y autoocultado",
         L"位置 停靠 隐藏 自动隐藏 多屏 副屏 工作区 position hide monitor", L"Posición y autoocultado"},
        {1, L"Modo Gaming y pantalla completa", L"Oculta el Dock y pausa animaciones al jugar en pantalla completa",
         L"游戏 防打扰 全屏 名单 lol 原神 预览 弹跳 气泡 game fullscreen", L"Modo Gaming y pantalla completa"},
        {1, L"Módulos del Dock", L"Activa o desactiva módulos fijos del Dock",
         L"模块 时间 日期 农历 日历 时钟 未固定 启动台 下载 托盘 电源 废纸篓 回收站 clock calendar lunar", L"Módulos del Dock"},
        {1, L"Efecto Genio y Organizador visual", L"Animación Genio y Organizador visual",
         L"最小化 沙漏 动画 genie 台前调度 stage alt tab 调度中心", L"Minimización y Organizador visual"},
        {0, L"Barra de tareas, restablecer y guía", L"Restaura la barra de Windows o restablece ajustes",
         L"恢复默认 重置 还原 默认设置 引导 新手 教程 偏好设置入口 任务栏 reset default onboarding guide taskbar", L"Guía, barra de Windows y restablecer"},
        {2, L"Apariencia de la barra", L"Posición, color de texto, desenfoque y reserva de espacio",
         L"finder 菜单栏 顶栏 字体颜色 字色 模糊度 描边 浅色壁纸 透明 比例 缩放 侧边 menubar blur color", L"Barra superior"},
        {2, L"Iconos del sistema en la barra", L"Elige qué iconos aparecen a la derecha de la barra superior",
         L"网速 流量 排行 速度 上传 下载 u盘 外接 存储 弹出 wifi 蓝牙 亮度 音量 电池 输入法 时间 时钟 speed usb eject", L"Iconos de la derecha"},
        {2, L"Fecha y hora en la barra", L"Personaliza fecha, día de la semana, 24h y segundos",
         L"时间 日期 格式 自定义 秒 秒数 星期 周 12小时 24小时 上午 下午 clock date time format seconds", L"Formato de fecha y hora"},
        {2, L"No molestar", L"Horario silencioso y lista de apps silenciadas",
         L"免打扰 dnd 静默 黑名单 勿扰 静音 时段 通知", L"No molestar y silencio por app"},
        {2, L"Dynamic Island", L"Elige estilo cápsula o notch y alertas de apps",
         L"灵动岛 刘海 微信 qq 消息 提醒 悬浮 island notch", L"Dynamic Island"},
        {2, L"Alertas de cuota IA", L"Configura proveedor, saldo y aviso de cuota baja",
         L"ai 额度 openai deepseek 余额 提醒", L"Cuotas de IA"},
        {3, L"Fondos y rotación", L"Elige fondo de pantalla o rotación automática",
         L"壁纸 4k 新 轮播 换壁纸 导入 海滩 伦敦 风景 wallpaper", L"Modo de fondo"},
        {4, L"Organizador de escritorio", L"Organiza tus archivos del escritorio en cajas translúcidas",
         L"收纳筐 收纳 整理 桌面 文件夹 归类 毛玻璃 box", L"Organizador de escritorio"},
        {4, L"Widgets de escritorio", L"Opacidad, tamaño y galería de widgets",
         L"小组件 透明 无底色 背景浓度 航空 仪表盘 温度 频率 显卡 功耗 内存 时钟 日历 监控 便签 电池 黑胶 番茄钟 提示音 文档 映射 粘贴板 剪贴板 widget aviation transparent", L"Galería de widgets"},
        {4, L"Clima y ubicación", L"Detecta tu ciudad automáticamente o busca una manualmente",
         L"天气 城市 定位 搜索 温度 北京 上海 深圳 广州 杭州 weather city location", L"Ubicación y ciudad para el clima"},
        {5, L"Android", L"Conecta por USB o depuración inalámbrica y usa el teclado del PC",
         L"安卓 android 投屏 镜像 无线 调试 ip 端口 配对 键盘 打字 输入 中文 scrcpy adb uhid keyboard", L"Android 120Hz"},
        {5, L"Espejo móvil", L"Elige conexión Android, HarmonyOS o iPhone",
         L"movil espejo mirror phone android iphone harmonyos", L"Espejo móvil (3 ecosistemas)"},
        {6, L"Apariencia de Launchpad", L"Elige Launchpad en ventana cristal o pantalla completa",
         L"启动台 launchpad 玻璃 透明 双栏 隐藏 名称 纯图标 无字 应用", L"Launchpad Liquid Glass"},
        {6, L"Búsqueda rápida, Portapapeles y Calculadora", L"Configura atajo de búsqueda rápida y portapapeles",
         L"全局 索引 文件 搜索 快捷键 双击 ctrl 计算 算式 换算 单位 listary 剪贴板 快搜 quicksearch calc", L"Búsqueda y Portapapeles"},
        {6, L"Atajos globales", L"Atajos globales, Win+1..9, botones laterales y esquinas activas",
         L"快捷键 热键 分屏 热角 总开关 鼠标 hotkey", L"Atajos de teclado"},
        {7, L"Versión", L"Consulta la versión instalada y busca actualizaciones",
         L"更新 版本 升级 夸克 百度 官网 github update", L"Versión"},
        {8, L"Acerca de MacDock v2", L"Información de la edición personal y enlaces de soporte",
         L"赞助 打赏 微信 支付宝 开发者 爱运动的cc donate", L"Acerca de MacDock v2"},
        {9, L"Comentarios y reportes", L"Adjunta capturas o abre GitHub Issues",
         L"反馈 bug 建议 截图 工单 github issues feedback", L"Enviar comentario o fallo"},
        {1, L"Lista de juegos personalizados", L"Añade manualmente .exe de juegos o apps en pantalla completa",
         L"游戏 白名单 应用 exe game", L"Juegos personalizados"},
        {2, L"Notificaciones y distintivos", L"Notificaciones Liquid Glass y distintivos",
         L"通知 横幅 弹窗 角标 弹跳 notification", L"Notificaciones y distintivos"},
        {2, L"Correo IMAP", L"Configuración de cuentas de correo",
         L"邮箱 邮件 imap qq邮箱 163 email", L"Correo IMAP"},
        {5, L"HarmonyOS Mirror", L"Conexión inalámbrica para HarmonyOS",
         L"harmonyos espejo wireless", L"Espejo HarmonyOS"},
        {5, L"Espejo de iPhone", L"Revisa los modos de conexión AirPlay y USB",
         L"iphone ios 苹果 投屏 镜像 airplay", L"Espejo iPhone (iOS / AirPlay)"},
        {6, L"Atajos personalizados", L"Graba combinaciones para Spotlight, Mission Control, Centro de Control y barra de tareas",
         L"快捷键 热键 录制 聚焦 调度中心 控制中心 任务栏 spotlight mission control", L"Atajos personalizados"},
        {0, L"Importar / Exportar perfil", L"Guarda o importa tu perfil visual en JSON",
         L"导入 导出 备份 预设 还原 preset backup", L"Apariencia y Liquid Glass"},
        {7, L"Historial de cambios", L"Consulta las novedades y correcciones de esta versión",
         L"版本 历史 更新 记录 日志 changelog", L"Notas de la versión"},
    };

    struct ScoredHit {
        int score = 0;
        SettingsSearchHit hit;
    };
    const std::wstring qLower = AppResolver::NormalizeLower(q);
    std::vector<ScoredHit> scored;
    for (const auto& item : kCatalog) {
        int sc = search_match::ScoreAppMatch(item.title, L"", qLower) * 2;
        if (sc == 0) {
            const std::wstring hay = std::wstring(item.subtitle) + L" " + item.keywords;
            sc = search_match::ScoreAppMatch(hay, L"", qLower);
        }
        if (sc > 0) {
            scored.push_back({sc, {item.tab, item.title, item.subtitle, item.sectionKeyword}});
        }
    }
    std::stable_sort(scored.begin(), scored.end(),
                     [](const ScoredHit& a, const ScoredHit& b) { return a.score > b.score; });
    std::vector<SettingsSearchHit> out;
    out.reserve(std::min<size_t>(scored.size(), 16));
    for (size_t i = 0; i < scored.size() && i < 16; ++i) {
        out.push_back(std::move(scored[i].hit));
    }
    return out;
}

void SettingsWindow::EndSettingsSearch() {
    const bool searching=!m_settingsSearchDraft.empty();
    BlurTextInput();
    m_settingsSearchDraft.clear();
    m_searchHits.clear();
    m_searchSelection=0;
    if (searching) m_scrollDip=m_beforeSearchScroll;
}

void SettingsWindow::NavigateSettings(int tab, float scroll, bool remember) {
    const bool fromSearch=!m_settingsSearchDraft.empty();
    EndSettingsSearch();
    tab=std::clamp(tab,0,kTabCount-1);
    if (remember && (tab!=m_activeTab || fromSearch || std::abs(m_scrollDip-scroll)>1.f)) {
        if (m_back.size()>=32) m_back.pop_front();
        m_back.push_back({m_activeTab,m_scrollDip});
        m_forward.clear();
    }
    m_activeTab=tab;
    m_scrollDip=scroll;
    m_hoverCtrl=-1;
    m_lensTravel={};
    m_recordingHotkeySlot=-1;
    m_hotkeyRecordHint.clear();
    if (tab==3 && m_wallpaperMgr) m_wallpaperMgr->RequestCatalog(m_config.customWallpaperDir,true);
    if (tab==9 && m_bugService) {
        m_bugService->RefreshMyBugsAsync();
        if (m_bugService->IsAdminUnlocked()) m_bugService->RefreshAdminListAsync();
    }
    BuildLayout();
    RedrawContent();
}

void SettingsWindow::BrowseSettings(bool forward) {
    if (!m_settingsSearchDraft.empty()) {
        if (!forward) { EndSettingsSearch(); BuildLayout(); RedrawContent(); }
        return;
    }
    auto& source=forward?m_forward:m_back;
    auto& destination=forward?m_back:m_forward;
    if (source.empty()) return;
    const auto location=source.back();
    source.pop_back();
    destination.push_back({m_activeTab,m_scrollDip});
    NavigateSettings(location.tab,location.scroll,false);
}

void SettingsWindow::HighlightSearchResult(int index) {
    if (m_searchHits.empty()) return;
    m_searchSelection=std::clamp(index,0,static_cast<int>(m_searchHits.size())-1);
    if (const auto* row=FindControlById(kCtrlSearchHitBase+m_searchSelection)) {
        const float low=row->rect.y+row->rect.h-m_panelH+12.f;
        const float high=row->rect.y-kSettingsHeaderH-6.f;
        m_scrollDip=std::clamp(std::clamp(m_scrollDip,low,std::max(low,high)),0.f,m_maxScrollDip);
    }
    RedrawContent();
}

void SettingsWindow::JumpToSearchResult(SettingsSearchHit hit) {
    NavigateSettings(hit.tabIndex);
    if (!hit.sectionKeyword.empty()) {
        for (const auto& [secTitle, yDip] : m_sectionHeaders) {
            if (secTitle.find(hit.sectionKeyword) != std::wstring::npos) {
                m_scrollDip = mathx::Clamp(yDip - kSettingsHeaderH - 14.0f, 0.0f, m_maxScrollDip);
                break;
            }
        }
    }
    RedrawContent();
}

void SettingsWindow::BuildLayout() {
    m_awaitingInstallerStatus = false;
    m_controls.clear();
    m_rowDividers.clear();
    m_sectionHeaders.clear();
    m_infoLines.clear();
    m_searchHits.clear();
    m_donateQrYDip = -1.0f;
    m_bugThumbYDip = -1.0f;

    if (m_config.aiProviders.empty()) {
        m_config.aiProviders = DockConfig::DefaultAiProviders();
    }
    m_selectedAiIdx = std::clamp(m_selectedAiIdx, 0, static_cast<int>(m_config.aiProviders.size()) - 1);

    const BugServiceSnapshot bugSnap = m_bugService ? m_bugService->Snapshot() : BugServiceSnapshot{};

    // 左上角 macOS 红黄绿窗口按钮
    m_controls.push_back({ControlKind::TrafficBtn, kCtrlClose, L"Cerrar", L"", L"", {16.0f, 16.0f, 12.5f, 12.5f},
                          {12.0f, 12.0f, 20.0f, 20.0f}, 0, 0, 0, 0, false, true});
    m_controls.push_back({ControlKind::TrafficBtn, kCtrlMinimize, L"Minimizar", L"", L"", {36.0f, 16.0f, 12.5f, 12.5f},
                          {32.0f, 12.0f, 20.0f, 20.0f}, 0, 0, 0, 1, false, true});
    m_controls.push_back({ControlKind::TrafficBtn, kCtrlZoomCenter, L"Centrar", L"", L"", {56.0f, 16.0f, 12.5f, 12.5f},
                          {52.0f, 12.0f, 20.0f, 20.0f}, 0, 0, 0, 2, false, true});

    for (int n=0;n<2;++n) {
        RectF bounds{m_sidebarW+15.f+32.f*n,14.f,30.f,30.f};
        ControlItem item{ControlKind::ActionBtn,n?kCtrlNavForward:kCtrlNavBack,n?L"Adelante":L"Atrás",
                         L"",L"",bounds,bounds,0,0,0,0,false,true};
        item.disabled=n ? (m_forward.empty() || !m_settingsSearchDraft.empty())
                        : (m_back.empty() && m_settingsSearchDraft.empty());
        m_controls.push_back(std::move(item));
    }

    // 左侧栏顶部 macOS 原生搜索框（支持中文 / 拼音首字母快速定位设置）
    {
        const bool hasQuery = !m_settingsSearchDraft.empty();
        const RectF searchRc{12.0f, 44.0f, m_sidebarW - 24.0f, 28.0f};
        const RectF searchBox{12.0f, 44.0f, m_sidebarW - (hasQuery ? 46.0f : 24.0f), 28.0f};
        ControlItem si;
        si.kind = ControlKind::TextInput;
        si.id = kCtrlInputSettingsSearch;
        si.placeholder = L"Buscar…";
        si.rect = searchRc;
        si.interactiveRect = searchBox;
        si.fixedSidebar = true;
        m_controls.push_back(std::move(si));
        if (hasQuery) {
            const RectF clrRc{m_sidebarW - 34.0f, 47.0f, 20.0f, 22.0f};
            m_controls.push_back({ControlKind::ActionBtn, kCtrlClearSettingsSearch, L"×", L"", L"", clrRc, clrRc,
                                  0, 0, 0, 0, false, true});
        }
    }

    std::wstring bugTabTitle = L"Comentarios";
    if (bugSnap.isAdmin) {
        bugTabTitle = (bugSnap.openCount > 0)
                          ? (L"问题反馈 (" + std::to_wstring(bugSnap.openCount) + L")")
                          : L"问题反馈 (管理)";
    }

    const std::wstring tabLabels[kTabCount] = {
        L"Apariencia del Dock",
        L"Comportamiento",
        L"Barra superior",
        L"Fondos de pantalla",
        L"Widgets y Escritorio",
        L"Espejo móvil",
        L"Launchpad y Atajos",
        L"Acerca de y versión",
        L"Acerca de MacDock v2",
        bugTabTitle,
    };
    float ty = 84.0f;
    for (int i = 0; i < kTabCount; ++i) {
        if (i == 3 || i == 7) {
            ty += 10.0f;  // macOS 侧边栏逻辑分组呼吸间距（核心栏 | 桌面与效率 | 更新与支持）
        }
        const RectF rc{10.0f, ty, m_sidebarW - 20.0f, 32.0f};
        m_controls.push_back(
            {ControlKind::TabBtn, kCtrlTabBase + i, tabLabels[i], L"", L"", rc, rc, 0, 0, 0, i, false, true});
        ty += 34.5f;
    }

    const float contentX = m_sidebarW + 22.0f;
    const float contentW = m_panelW - contentX - 24.0f;
    const float rowPad = 14.0f;
    float y = kSettingsHeaderH + 17.0f;

    bool inGroup = false;
    bool groupHasRow = false;
    bool prevWasSubLabel = false;

    auto pushRowDividerIfNeeded = [&]() {
        if (inGroup && groupHasRow && !prevWasSubLabel) {
            m_rowDividers.push_back({contentX + rowPad, contentX + contentW - rowPad, y});
        }
        if (inGroup) {
            groupHasRow = true;
            prevWasSubLabel = false;
        }
    };

    auto addSection = [&](const wchar_t* title) {
        m_sectionHeaders.push_back({title, y});
        y += 25.0f;
    };

    // Sections live on one continuous surface. Preserve the original row
    // geometry, scroll offsets and hit targets when separating groups.
    auto beginGroup = [&]() {
        inGroup = true;
        groupHasRow = false;
        prevWasSubLabel = false;
    };
    auto endGroup = [&]() {
        inGroup = false;
        groupHasRow = false;
        prevWasSubLabel = false;
        y += 18.0f;
    };

    auto addSubLabel = [&](const wchar_t* text) {
        if (inGroup && groupHasRow) {
            m_rowDividers.push_back({contentX + rowPad, contentX + contentW - rowPad, y});
        }
        m_infoLines.push_back({text, y + 5.0f, true, true});
        y += 23.0f;
        if (inGroup) {
            groupHasRow = true;
            prevWasSubLabel = true;
        }
    };

    auto addSlider = [&](int id, const wchar_t* label, float lo, float hi, float step) {
        pushRowDividerIfNeeded();
        const float rowH = 38.0f;
        const RectF row{contentX, y, contentW, rowH};
        const float trackX = contentX + 206.0f;
        const float trackW = contentW - 206.0f - 70.0f;
        m_controls.push_back({ControlKind::Slider, id, label, L"", L"", row,
                              {trackX, y + 6.0f, trackW, rowH - 12.0f}, lo, hi, step});
        y += rowH;
    };

    auto addToggle = [&](int id, const wchar_t* label, const wchar_t* subtitle = L"") {
        pushRowDividerIfNeeded();
        const bool hasSub = (subtitle && subtitle[0] != L'\0');
        const float rowH = hasSub ? 48.0f : 38.0f;
        const RectF row{contentX, y, contentW, rowH};
        const RectF sw{contentX + contentW - rowPad - 42.0f, y + (rowH - 22.0f) * 0.5f, 42.0f, 22.0f};
        m_controls.push_back({ControlKind::Toggle, id, label, subtitle ? subtitle : L"", L"", row, sw});
        y += rowH;
    };

    auto addSegments = [&](int id, const std::vector<const wchar_t*>& labels) {
        pushRowDividerIfNeeded();
        const float rowH = 38.0f;
        const float segPad = 12.0f;
        const float segW = (contentW - segPad * 2.0f) / static_cast<float>(labels.size());
        for (size_t i = 0; i < labels.size(); ++i) {
            const RectF r{contentX + segPad + segW * static_cast<float>(i), y + 4.0f, segW, rowH - 8.0f};
            m_controls.push_back(
                {ControlKind::Segment, id, labels[i], L"", L"", r, r, 0, 0, 0, static_cast<int>(i)});
        }
        y += rowH;
    };

    auto addTextInput = [&](int id, const wchar_t* label, const wchar_t* placeholder, bool secret = false,
                            bool multiline = false) {
        pushRowDividerIfNeeded();
        const float rowH = multiline ? 104.0f : 40.0f;
        const RectF row{contentX, y, contentW, rowH};
        const RectF box{contentX + 132.0f, y + 5.0f, contentW - 146.0f, rowH - 10.0f};
        ControlItem ci;
        ci.kind = ControlKind::TextInput;
        ci.id = id;
        ci.label = label;
        ci.placeholder = placeholder;
        ci.rect = row;
        ci.interactiveRect = box;
        ci.secretMask = secret;
        ci.multiline = multiline;
        m_controls.push_back(std::move(ci));
        y += rowH;
    };

    auto addActionPair = [&](int id1, const std::wstring& lbl1, bool pri1, int id2, const std::wstring& lbl2,
                             bool pri2, const std::wstring& payload1 = L"", const std::wstring& payload2 = L"") {
        const float gap = 12.0f;
        const float btnW = (contentW - gap) * 0.5f;
        const RectF r1{contentX, y, btnW, 33.0f};
        const RectF r2{contentX + btnW + gap, y, btnW, 33.0f};
        ControlItem c1{ControlKind::ActionBtn, id1, lbl1, L"", L"", r1, r1, 0, 0, 0, 0, pri1};
        c1.payload = payload1;
        ControlItem c2{ControlKind::ActionBtn, id2, lbl2, L"", L"", r2, r2, 0, 0, 0, 0, pri2};
        c2.payload = payload2;
        m_controls.push_back(std::move(c1));
        m_controls.push_back(std::move(c2));
        y += 45.0f;
    };

    auto addSingleAction = [&](int id, const std::wstring& lbl, bool primary, const std::wstring& payload = L"") {
        const RectF r{contentX, y, contentW, 33.0f};
        ControlItem ci{ControlKind::ActionBtn, id, lbl, L"", L"", r, r, 0, 0, 0, 0, primary};
        ci.payload = payload;
        m_controls.push_back(std::move(ci));
        y += 43.0f;
    };

    auto addSegmentsMultiRow = [&](int id, const std::vector<std::wstring>& labels, size_t maxCols) {
        if (labels.empty()) return;
        pushRowDividerIfNeeded();
        const float rowH = 35.0f;
        const float segPad = 12.0f;
        size_t idx = 0;
        while (idx < labels.size()) {
            const size_t cnt = std::min(maxCols, labels.size() - idx);
            const float segW = (contentW - segPad * 2.0f) / static_cast<float>(cnt);
            for (size_t c = 0; c < cnt; ++c) {
                const RectF r{contentX + segPad + segW * static_cast<float>(c), y + 3.0f, segW, rowH - 6.0f};
                m_controls.push_back({ControlKind::Segment, id, labels[idx + c], L"", L"", r, r, 0, 0, 0,
                                      static_cast<int>(idx + c)});
            }
            idx += cnt;
            y += rowH;
        }
    };

    // 搜索模式：输入关键词时右侧立即呈现 macOS 风格搜索结果直达卡片
    if (!Str::Trim(m_settingsSearchDraft).empty()) {
        m_searchHits = QuerySettingsSearch(m_settingsSearchDraft);
        m_searchSelection=std::clamp(m_searchSelection,0,std::max(0,static_cast<int>(m_searchHits.size())-1));
        const std::wstring hdr = m_searchHits.empty() ? L"No se encontraron ajustes" :
            std::to_wstring(m_searchHits.size()) + L" resultados";
        addSection(hdr.c_str());
        if (m_searchHits.empty()) {
            beginGroup();
            y += 10.0f;
            m_infoLines.push_back(
                {L"No se encontraron ajustes para «" + Str::Trim(m_settingsSearchDraft) +
                     L"». Prueba con: red, clima, atajos, fondos, widgets o barra.",
                 y, true, true});
            y += 28.0f;
            endGroup();
        } else {
            beginGroup();
            for (size_t hi = 0; hi < m_searchHits.size(); ++hi) {
                if (hi > 0) {
                    m_rowDividers.push_back({contentX + rowPad, contentX + contentW - rowPad, y});
                }
                const auto& h = m_searchHits[hi];
                const auto& tabMeta = GetTabMeta(h.tabIndex);
                const RectF rc{contentX + 6.0f, y + 4.0f, contentW - 12.0f, 44.0f};
                ControlItem ci{ControlKind::ActionBtn, kCtrlSearchHitBase + static_cast<int>(hi), h.title,
                               std::wstring(tabMeta.title) + L"  ·  " + h.subtitle, L"", rc, rc, 0, 0, 0,
                               h.tabIndex, false};
                m_controls.push_back(std::move(ci));
                y += 52.0f;
            }
            endGroup();
        }
        m_maxScrollDip = std::max(0.0f, (y + 24.0f) - m_panelH);
        m_scrollDip = mathx::Clamp(m_scrollDip, 0.0f, m_maxScrollDip);
        return;
    }

    if (m_activeTab == 0) {
        // ---- Tab 0: 开机自启、程序坞视觉外观、尺寸比例、Dock 音乐与苹果字体 ----
        addSection(L"Estilos Liquid Glass");
        {
            const float width=contentW/3.f;
            for (int idx=0;idx<3;++idx) {
                const RectF rect{contentX+idx*width,y, width,105.f};
                m_controls.push_back({ControlKind::Segment,kCtrlLooks,dock_looks::names[idx],
                                      L"",L"",rect,rect,0,0,0,idx});
            }
            if (m_lookHistory.before) {
                const RectF undo{contentX+contentW-88.f,y-26.f,84.f,24.f};
                m_controls.push_back({ControlKind::Segment,kCtrlLooks,L"Deshacer",L"",L"",undo,undo,0,0,0,3});
            }
            y+=115.f;
        }
        addSection(L"Apariencia y Liquid Glass");
        beginGroup();
        addToggle(kCtrlDockGlassEnabled, L"Liquid Glass",
                  L"Si se desactiva, usa fondo sólido sin blur GPU");
        addSubLabel(L"Tinte de cristal");
        addSegments(kCtrlDockTintStyle,
                    {L"Hielo", L"Escarcha", L"Océano", L"Cuarzo", L"Oscuro", L"Sistema"});
        addSubLabel(L"Estilo del Dock");
        addSegmentsMultiRow(kCtrlDockTheme,
                            {L"Cristal hielo", L"Liquid Glass", L"Obsidiana", L"Escarcha", L"Aurora", L"Flotante"}, 3);
        addSubLabel(L"Indicador de app activa");
        addSegments(kCtrlIndicatorStyle, {L"Punto clásico", L"Píldora luminosa", L"Oculto"});
        addToggle(kCtrlIconReflections, L"Reflejo de iconos en el cristal", L"Muestra un suave reflejo en la base del Dock");
        addToggle(kCtrlUseMacIcons, L"Usar iconos estilo macOS",
                  L"Aplica iconos estilo macOS al Explorador, Terminal, Ajustes y Papelera");
        endGroup();

        addActionPair(kCtrlAddDockItem, L"+ Añadir app o archivo…", true, kCtrlOpenLaunchpad,
                      L"Administrar en Launchpad", false);
        addActionPair(kCtrlExportPreset, L"Exportar perfil…", false, kCtrlImportPreset,
                      L"Importar perfil…", false);

        addSection(L"Tamaño y ampliación");
        beginGroup();
        addSlider(kCtrlIconSize, L"Tamaño de iconos", 32.0f, 76.0f, 1.0f);
        addSlider(kCtrlBottomMargin, L"Margen desde el borde", 0.0f, 64.0f, 1.0f);
        addSlider(kCtrlMagnification, L"Ampliación al pasar el mouse", 1.0f, 2.2f, 0.05f);
        addSlider(kCtrlCornerRadius, L"Radio de esquinas", 6.0f, 30.0f, 1.0f);
        addSlider(kCtrlBlurRadius, L"Desenfoque (Blur)", 8.0f, 40.0f, 1.0f);
        addSlider(kCtrlGlassOpacity, L"Opacidad del cristal", 0.00f, 0.92f, 0.01f);
        endGroup();

        addSection(L"Iniciar con Windows");
        beginGroup();
        addToggle(kCtrlAutoStart,L"Abrir MacDock v2 al iniciar Windows",L"Sincronizado con el inicio de sesión de Windows");
        endGroup();

        addSection(L"Reproductor de música");
        beginGroup();
        addToggle(kCtrlShowDockMusic, L"Mostrar reproductor de música en el Dock",
                  L"Compatible con Spotify, Apple Music, YouTube y reproductores de Windows");
        addSubLabel(L"Estilo del reproductor");
        addSegments(kCtrlMusicSkin,
                    {L"Cristal", L"Obsidiana", L"Portada", L"Aurora", L"Icono"});
        addSegments(kCtrlMusicAccent, {L"Cian", L"Esmeralda", L"Rosa", L"Ámbar", L"Blanco"});
        addSubLabel(L"Ancho del reproductor");
        addSegments(kCtrlMusicSize, {L"Compacto", L"Estándar", L"Ancho"});
        addToggle(kCtrlMusicLyrics, L"Mostrar subtítulo / letras", L"Se desplaza con la reproducción");
        addToggle(kCtrlMusicEq, L"Mostrar ecualizador animado");
        endGroup();

        addActionPair(kCtrlChooseMusicApp, L"Elegir reproductor…", true, kCtrlResetMusicApp,
                      L"Detección automática", false);

        addSection(L"Tipografía estilo macOS");
        beginGroup();
        addToggle(kCtrlUseAppleFont, L"Activar fuente moderna estilo Apple",
                  L"Mejora la nitidez tipográfica en todo MacDock v2");
        addToggle(kCtrlSyncSysFont, L"Ajusta también la fuente del sistema para tu usuario",
                  L"Guarda respaldo en font_backup.bin y ajusta la fuente de usuario");
        y += 4.0f;
        const std::wstring fontStatus =
            L"Fuente activa: " +
            FontManager::ActiveFontSummary(m_gfx ? m_gfx->DWriteFactory() : nullptr) +
            L" (Fuente instalada " + std::to_wstring(FontManager::CustomFontFileCount()) + L")";
        m_infoLines.push_back({fontStatus, y, true, true});
        y += 22.0f;
        endGroup();

        addActionPair(kCtrlImportAppleFont, L"+ Importar fuente (.ttf / .otf)…", true,
                      kCtrlRestoreWinFont, L"↺ Restaurar fuente de Windows", false);

        addSection(L"Guía, barra de Windows y restablecer");
        beginGroup();
        y += 6.0f;
        m_infoLines.push_back(
            {L"Puedes restaurar la barra de Windows cuando quieras sin perder archivos.",
             y, true, true});
        y += 23.0f;
        endGroup();
        addActionPair(kCtrlRestoreTaskbar, L"Restaurar barra de tareas de Windows", true,
                      kCtrlOpenOnboarding, L"Ver guía rápida", false);
        addSingleAction(kCtrlRestoreDefaults, L"Restablecer configuración…", false);
    } else if (m_activeTab == 1) {
        // ---- Tab 1: 停靠行为、工作区预留、全屏游戏模式、Dock 功能模块与 3D 台前调度 ----
        addSection(L"Posición y autoocultado");
        beginGroup();
        addSubLabel(L"Posición del Dock");
        addSegments(kCtrlDockPosition, {L"Inferior", L"Izquierda", L"Derecha", L"Superior"});
        addSubLabel(L"Multi-monitor");
        addSegments(kCtrlDockMonitorMode, {L"Principal", L"Secundario", L"Todos"});
        addToggle(kCtrlDockPerMonitorApps, L"Mostrar solo apps de cada monitor",
                  L"Cada monitor muestra solo las apps abiertas en esa pantalla");
        addSubLabel(L"Barra de tareas de Windows");
        addSegments(kCtrlTaskbarMode, {L"Mantener", L"Modo AppBar", L"Ocultar"});
        addSubLabel(L"Autoocultar");
        addSegments(kCtrlDockHidePreset, {L"Siempre visible", L"Autoocultar", L"Inteligente", L"Al maximizar"});
        addToggle(kCtrlDockReserveWorkArea, L"Reservar espacio para el Dock",
                  L"Las ventanas maximizadas dejan libre el espacio del Dock abajo");
        addToggle(kCtrlDockHideOnMaximized, L"Ocultar Dock al maximizar ventanas",
                  L"Mantiene la barra superior visible y libera todo el espacio inferior");
        addToggle(kCtrlHideOnMaximized, L"Ocultar Dock y barra superior al maximizar",
                  L"Mueve el cursor al borde superior para volver a mostrarla");
        addToggle(kCtrlAlwaysAutoHide, L"Ocultar Dock automáticamente",
                  L"Acercar el cursor al borde muestra el Dock y se oculta al salir");
        addToggle(kCtrlSmartHide, L"Oculta el Dock suavemente si una ventana lo cubre y reaparece al bajar el mouse");
        endGroup();

        addSection(L"Modo Gaming y pantalla completa");
        beginGroup();
        addToggle(kCtrlGameMode, L"Reducir distracciones en juegos",
                  L"Detecta juegos en pantalla completa o sin bordes y entra en reposo (0% interferencia)");
        addToggle(kCtrlHideFullscreen, L"Ocultar en pantalla completa");
        addToggle(kCtrlWindowPreview, L"Vista previa de ventanas al pasar el mouse");
        addToggle(kCtrlBounce, L"Animación de rebote al abrir apps");
        addToggle(kCtrlTooltip, L"Mostrar nombre al pasar el mouse");
        endGroup();

        addSection(L"Juegos personalizados");
        beginGroup();
        if (m_config.gameModeApps.empty()) {
            m_infoLines.push_back(
                {L"Sin juegos personalizados (ya detecta VALORANT, Warzone, CS2, LoL y pantalla completa automáticamente)",
                 y + 5.0f, true, true});
            y += 26.0f;
        } else {
            const size_t showMax = std::min<size_t>(m_config.gameModeApps.size(), 64);
            for (size_t gi = 0; gi < showMax; ++gi) {
                if (gi > 0) m_rowDividers.push_back({contentX + rowPad, contentX + contentW - rowPad, y});
                const std::wstring& exeTok = m_config.gameModeApps[gi];
                m_infoLines.push_back({L"🎮 " + exeTok, y + 6.0f, false, true});
                const RectF rmBtn{contentX + contentW - rowPad - 64.0f, y + 3.0f, 64.0f, 24.0f};
                ControlItem rmItem{ControlKind::ActionBtn, kCtrlRemoveGameBase + static_cast<int>(gi), L"Quitar",
                                   L"", L"", rmBtn, rmBtn, 0, 0, 0, 0, false};
                rmItem.payload = exeTok;
                m_controls.push_back(std::move(rmItem));
                y += 32.0f;
            }
        }
        endGroup();

        addActionPair(kCtrlAddGameExe, L"+ Elegir juego (.exe / .lnk)…", true,
                      kCtrlAddRunningGame, L"+ Añadir app abierta", false);
        if (!m_config.gameModeApps.empty()) {
            addSingleAction(kCtrlClearGameList, L"Limpiar lista de juegos", false);
        }

        addSection(L"Módulos del Dock");
        beginGroup();
        addToggle(kCtrlShowUnpinned, L"Mostrar apps abiertas no fijadas",
                  L"Muestra las apps abiertas no fijadas a la derecha del Dock");
        addToggle(kCtrlShowLaunchpad, L"Mostrar Launchpad a la izquierda");
        addToggle(kCtrlShowDownloads, L"Mostrar pila de «Descargas»");
        addToggle(kCtrlShowDockTray, L"Mostrar acceso a la bandeja del sistema");
        addToggle(kCtrlShowDockClock, L"Mostrar reloj y calendario en el Dock",
                  L"Muestra el reloj en el Dock y abre el calendario con festivos de Colombia");
        addToggle(kCtrlShowDockPower, L"Mostrar «Centro de Energía»",
                  L"Bloquear, suspender, cerrar sesión, reiniciar o apagar");
        addToggle(kCtrlShowRecycle, L"Mostrar «Papelera»");
        addToggle(kCtrlShowDockIPhone, L"Mostrar acceso a Espejo Móvil");
        endGroup();

        addSection(L"Minimización y Organizador visual");
        beginGroup();
        addToggle(kCtrlMinimizeToAppIcon, L"Minimizar ventanas dentro del icono de la app",
                  L"Si se desactiva, las ventanas minimizadas aparecen al lado derecho del Dock");
        addToggle(kCtrlMinimizeAnim, L"Efecto Genio (lámpara mágica) al minimizar",
                  L"Al minimizar, la ventana se absorbe con efecto Genio hacia el Dock");
        addToggle(kCtrlRestoreAnim, L"Animación inversa al restaurar",
                  L"Al abrir desde el Dock, la ventana se despliega desde el icono");
        addSlider(kCtrlGenieDuration, L"Duración de animación", 0.20f, 1.20f, 0.02f);
        addToggle(kCtrlStageEnabled, L"Organizador");
        addToggle(kCtrlStageAutoHide, L"Oculta el organizador lateral cuando una ventana se maximiza");
        addSlider(kCtrlStageMaxGroups, L"Máximo de grupos en Organizador", 3.0f, 7.0f, 1.0f);
        addToggle(kCtrlReplaceAltTab, L"Usar Organizador en lugar de Alt+Tab");
        addSubLabel(L"Atajo de cambio de ventanas");
        addSegments(kCtrlStageShortcut, {L"Alt+Tab", L"Ctrl+Alt+Tab", L"Alt+Q", L"Ctrl+Alt+S"});
        if (m_hotkeyFeedbackSlot == kCtrlStageShortcut && !m_hotkeyRecordHint.empty()) {
            m_infoLines.push_back({m_hotkeyRecordHint, y, false, true});
            y += 22.0f;
        }
        endGroup();

        addActionPair(kCtrlRestoreNativeAltTab, L"Restaurar Alt+Tab de Windows", false,
                      kCtrlOpenMissionControl, L"Abrir Mission Control", true);
    } else if (m_activeTab == 2) {
        // ---- Tab 2: Finder 菜单栏外观/缩放/两侧固定、系统通知、独立灵动岛、AI 与邮箱 ----
        addSection(L"Barra superior");
        beginGroup();
        addToggle(kCtrlMenuBarEnabled, L"Activar barra superior estilo macOS",
                  L"Bandeja del sistema, USB, red, volumen y controles rápidos");
        addSubLabel(L"Posición de la barra");
        addSegments(kCtrlMenuBarPosition, {L"Superior", L"Izquierda", L"Derecha"});
        addSlider(kCtrlMenuBarScale, L"Escala de la barra superior", 0.80f, 1.45f, 0.05f);
        addSubLabel(L"Material de la barra");
        addSegments(kCtrlMenuBarStyle, {L"Adaptativo", L"Transparente", L"Cristal"});
        addSlider(kCtrlMenuBarOpacity, L"Opacidad del fondo", 0.00f, 0.85f, 0.01f);
        addSlider(kCtrlMenuBarBlur, L"Desenfoque de la barra superior", 0.0f, 48.0f, 1.0f);
        addSlider(kCtrlMenuBarBorderOpacity, L"Contraste del borde", 0.00f, 1.00f, 0.02f);
        addSubLabel(L"Color de texto e iconos");
        addSegments(kCtrlMenuBarTextColorMode,
                    {L"Automático", L"Oscuro", L"Blanco", L"Personalizado"});
        if (m_config.menuBarTextColorMode == L"custom") {
            addTextInput(kCtrlInputMenuBarCustomColor, L"Color de texto personalizado (#RRGGBB)",
                         L"Ej. #1D1D1F (oscuro) o #FFFFFF (blanco)");
        }
        addToggle(kCtrlMenuBarAutoHide, L"Ocultar barra automáticamente");
        addToggle(kCtrlMenuBarReserve, L"Reservar espacio superior",
                  L"Las ventanas maximizadas respetan la altura de la barra superior");
        endGroup();

        addSection(L"Iconos de la derecha");
        beginGroup();
        const auto hasWifiHw = SystemAudio::CachedWifiHardware();
        addToggle(kCtrlMbShowNetSpeed, L"Velocidad de red (Subida / Bajada)",
                  L"Muestra velocidad de subida y bajada en vivo (usa muestreo cada 1 s)");
        addToggle(kCtrlMbShowExternalDrive, L"Unidades USB y almacenamiento externo",
                  L"Solo controla el icono de expulsión en la barra superior");
        addToggle(kCtrlMbShowWifi, hasWifiHw.value_or(false) ? L"Icono de Wi-Fi" : L"Icono de red");
        addToggle(kCtrlMbShowBluetooth, L"Icono de Bluetooth");
        addToggle(kCtrlMbShowDisplay, L"Icono de brillo");
        addToggle(kCtrlMbShowVolume, L"Icono de sonido y volumen");
        addToggle(kCtrlMbShowBattery, L"Icono de batería");
        addToggle(kCtrlMbShowIme, L"Indicador de idioma / teclado");
        addToggle(kCtrlMbShowSearch, L"Icono de búsqueda Spotlight");
        addToggle(kCtrlMbShowTrayQuick, L"Botón de bandeja en segundo plano");
        addToggle(kCtrlMbShowControlCenter, L"Icono del Centro de Control");
        addToggle(kCtrlMbShowClock, L"Fecha y hora");
        endGroup();

        addActionPair(kCtrlResetMbSystemIcons, L"↺ Restaurar iconos de barra superior", false,
                      kCtrlOpenWifiSettings,
                      !hasWifiHw.has_value() ? L"Abrir ajustes de red" :
                      *hasWifiHw ? L"Abrir ajustes de Wi-Fi" : L"Abrir ajustes de Ethernet", false);

        addSection(L"Formato de fecha y hora");
        beginGroup();
        {
            SYSTEMTIME nowSt{};
            GetLocalTime(&nowSt);
            const menu_clock::MenuBarClockOptions previewOpt{
                m_config.menuBarClockDateStyle, m_config.menuBarClockWeekdayStyle,
                m_config.menuBarClockUse24Hour, m_config.menuBarClockAmPmStyle,
                m_config.menuBarClockShowSeconds, m_config.menuBarClockCustomFormat};
            const std::wstring previewTxt =
                L"Vista previa en vivo: " + menu_clock::FormatMenuBarClock(nowSt, previewOpt, false);
            addSubLabel(previewTxt.c_str());
        }
        addSubLabel(L"Formato de fecha");
        addSegments(kCtrlMbClockDateStyle, {L"26 dic", L"26 dic 2026", L"2026-12-10", L"12/10", L"Ocultar"});
        addSubLabel(L"Día de la semana");
        addSegments(kCtrlMbClockWeekdayStyle, {L"Jue", L"Jueves", L"Thu", L"Ocultar"});
        addSubLabel(L"Indicador AM / PM");
        addSegments(kCtrlMbClockAmPmStyle, {L"AM/PM", L"Período", L"12h", L"Ocultar"});
        addToggle(kCtrlMbClock24Hour, L"Formato de 24 horas");
        addToggle(kCtrlMbClockShowSeconds, L"Mostrar segundos",
                  L"Actualiza el reloj cada segundo sin afectar el rendimiento");
        addTextInput(kCtrlInputMbClockCustomFmt, L"Formato personalizado",
                     L"Déjalo vacío para el formato estándar o escribe uno personalizado (ej. ddd dd/MM HH:mm)");
        endGroup();
        addSingleAction(kCtrlResetMbClockFmt, L"↺ Restaurar formato de reloj", false);

        addSection(L"Notificaciones y distintivos");
        beginGroup();
        addToggle(kCtrlNotifBanners, L"Mostrar notificaciones Liquid Glass arriba a la derecha",
                  L"Haz clic en la notificación para ir directo a la app");
        addToggle(kCtrlSuppressNativeToast, L"Ocultar notificaciones nativas de Windows");
        addToggle(kCtrlRelocateThirdParty, L"Mover notificaciones flotantes arriba a la derecha (no tapa el Dock)");
        addToggle(kCtrlAttentionBounce, L"Rebotar icono del Dock al recibir notificaciones",
                  L"Rebota suavemente y muestra el distintivo numérico al llegar mensajes");
        endGroup();

        addSection(L"No molestar y silencio por app");
        beginGroup();
        addToggle(kCtrlNotifDnd, L"Activar modo No molestar",
                  L"Silencia notificaciones y rebotes del Dock");
        addToggle(kCtrlNotifQuietEnabled, L"Horario silencioso automático",
                  L"Activa No molestar automáticamente en el horario elegido");
        const std::wstring quietLbl =
            L"Horario silencioso (" + notif_layout::FormatMinuteOfDay(m_config.notificationQuietStartMin) + L" ~ " +
            notif_layout::FormatMinuteOfDay(m_config.notificationQuietEndMin) + L"）";
        addSubLabel(quietLbl.c_str());
        addSegments(kCtrlNotifQuietPreset, {L"22:00~08:00", L"23:00~07:30", L"12:00~14:00", L"00:00~07:00"});
        {
            const float btnGap = 8.0f;
            const float btnW = (contentW - rowPad * 2.0f - btnGap * 3.0f) * 0.25f;
            const float bx0 = contentX + rowPad;
            const struct { int id; const wchar_t* label; } kStepBtns[4] = {
                {kCtrlNotifQuietStartDec, L"Inicio -30m"},
                {kCtrlNotifQuietStartInc, L"Inicio +30m"},
                {kCtrlNotifQuietEndDec, L"Fin -30m"},
                {kCtrlNotifQuietEndInc, L"Fin +30m"},
            };
            for (int bi = 0; bi < 4; ++bi) {
                const RectF rc{bx0 + static_cast<float>(bi) * (btnW + btnGap), y + 2.0f, btnW, 28.0f};
                m_controls.push_back(ControlItem{ControlKind::ActionBtn, kStepBtns[bi].id, kStepBtns[bi].label, L"",
                                                 L"", rc, rc, 0, 0, 0, 0, false});
            }
            y += 38.0f;
        }
        addSubLabel(L"Silenciar apps frecuentes con 1 clic");
        {
            std::vector<std::wstring> quickApps = {L"Discord", L"Spotify", L"WhatsApp", L"Telegram",
                                                   L"Steam", L"Slack", L"OneDrive", L"Teams", L"Chrome"};
            if (m_callbacks.onQueryKnownNotifApps) {
                for (const auto& seenName : m_callbacks.onQueryKnownNotifApps()) {
                    const std::wstring tok = notif_layout::NormalizeMuteAppToken(seenName);
                    if (tok.empty()) continue;
                    bool dup = false;
                    for (const auto& q : quickApps) {
                        if (notif_layout::NormalizeMuteAppToken(q) == tok) {
                            dup = true;
                            break;
                        }
                    }
                    if (!dup && quickApps.size() < 24) quickApps.push_back(seenName);
                }
            }
            const int cols = 3;
            const float chipGap = 8.0f;
            const float chipW = (contentW - rowPad * 2.0f - chipGap * static_cast<float>(cols - 1)) /
                                static_cast<float>(cols);
            for (size_t qi = 0; qi < quickApps.size(); ++qi) {
                const int col = static_cast<int>(qi % static_cast<size_t>(cols));
                const bool muted = notif_layout::MatchesMutedNotificationApp(quickApps[qi], L"", L"",
                                                                             m_config.notificationMutedApps);
                std::wstring chipLbl = (muted ? L"☑ " : L"☐ ") + quickApps[qi];
                if (chipLbl.size() > 14) chipLbl = chipLbl.substr(0, 13) + L"…";
                const RectF rc{contentX + rowPad + static_cast<float>(col) * (chipW + chipGap), y + 2.0f, chipW,
                               28.0f};
                ControlItem ci{ControlKind::ActionBtn, kCtrlQuickMuteAppBase + static_cast<int>(qi), chipLbl, L"",
                               L"", rc, rc, 0, 0, 0, 0, muted};
                ci.payload = quickApps[qi];
                m_controls.push_back(std::move(ci));
                if (col == cols - 1 || qi + 1 == quickApps.size()) {
                    y += 34.0f;
                }
            }
        }
        addTextInput(kCtrlInputMuteApp, L"Silenciar app manualmente", L"Nombre de app o proceso (ej. Discord.exe)");
        if (m_config.notificationMutedApps.empty()) {
            m_infoLines.push_back({L"No hay apps silenciadas aún.",
                                   y + 4.0f, true, true});
            y += 24.0f;
        } else {
            m_infoLines.push_back({L"Apps silenciadas (" +
                                       std::to_wstring(m_config.notificationMutedApps.size()) + L"):",
                                   y + 4.0f, true, true});
            y += 24.0f;
            const size_t showMax = std::min<size_t>(m_config.notificationMutedApps.size(), 64);
            for (size_t mi = 0; mi < showMax; ++mi) {
                const std::wstring& tok = m_config.notificationMutedApps[mi];
                m_infoLines.push_back({L"🔕 " + tok, y + 6.0f, false, true});
                const RectF rmBtn{contentX + contentW - rowPad - 64.0f, y + 3.0f, 64.0f, 24.0f};
                ControlItem rmItem{ControlKind::ActionBtn, kCtrlRemoveMuteAppBase + static_cast<int>(mi), L"Quitar",
                                   L"", L"", rmBtn, rmBtn, 0, 0, 0, 0, false};
                rmItem.payload = tok;
                m_controls.push_back(std::move(rmItem));
                y += 30.0f;
            }
        }
        endGroup();

        addActionPair(kCtrlNotifAddMuteDraft, L"+ Silenciar esta app", true,
                      kCtrlNotifAddRunningMute, L"+ Elegir de apps abiertas", false);
        if (!m_config.notificationMutedApps.empty()) {
            addSingleAction(kCtrlNotifClearMuted, L"Limpiar lista silenciada", false);
        }

        addSection(L"Dynamic Island");
        beginGroup();
        addToggle(kCtrlIslandEnabled, L"Activar Dynamic Island",
                  L"Se expande al pasar el cursor y se contrae al alejarlo");
        addSubLabel(L"Estilo de Dynamic Island");
        addSegments(kCtrlIslandStyle, {L"Cápsula flotante", L"Notch superior"});
        addToggle(kCtrlIslandAutoCollapse, L"Contraer automáticamente al retirar el cursor");
        addToggle(kCtrlIslandAutoLineMode, L"Contraer en barra superior en pantalla completa",
                  L"Se contrae al maximizar o jugar en pantalla completa");
        addToggle(kCtrlIslandWeChat, L"Mostrar alertas de apps y correo en Dynamic Island",
                  L"Pasa el cursor para leer y usa la rueda para cambiar de app");
        endGroup();

        addSection(L"Cuotas de IA");
        beginGroup();
        std::vector<std::wstring> aiTabLabels;
        for (const auto& p : m_config.aiProviders) {
            aiTabLabels.push_back((p.enabled ? L"● " : L"○ ") + p.name);
        }
        addSegmentsMultiRow(kCtrlAiProviderSel, aiTabLabels, 4);
        addToggle(kCtrlAiProviderEnabled, L"Activar cuota y alertas para el proveedor seleccionado");
        addSegments(kCtrlAiUnitSel, {L"Yuanes (¥)", L"Dólares ($)", L"M Tokens"});
        addTextInput(kCtrlInputAiEndpoint, L"URL de API", L"https://api.openai.com (opcional)");
        addTextInput(kCtrlInputAiApiKey, L"Clave API Key", L"sk-... (opcional)", true);
        addTextInput(kCtrlInputAiTotal, L"Cuota total", L"Ej. 100.0");
        addTextInput(kCtrlInputAiUsed, L"Cuota usada", L"Ej. 18.5");
        addSlider(kCtrlAiWarnPct, L"Alerta de cuota baja (%)", 5.0f, 40.0f, 1.0f);
        endGroup();

        addSection(L"Correo IMAP");
        beginGroup();
        std::vector<std::wstring> mailSlots;
        for (size_t i = 0; i < m_config.emailAccounts.size(); ++i) {
            const auto& acc = m_config.emailAccounts[i];
            std::wstring shortAddr = acc.address;
            if (shortAddr.size() > 16) shortAddr = shortAddr.substr(0, 14) + L"..";
            mailSlots.push_back((acc.enabled ? L"✓ " : L"⏸ ") + shortAddr);
        }
        mailSlots.push_back(L"+ Añadir correo");
        m_selectedEmailIdx = std::clamp(m_selectedEmailIdx, 0, static_cast<int>(mailSlots.size()) - 1);
        addSegmentsMultiRow(kCtrlEmailAccountSel, mailSlots, 3);

        if (static_cast<size_t>(m_selectedEmailIdx) < m_config.emailAccounts.size()) {
            addToggle(kCtrlEmailEnabled, L"Activar alertas de correo nuevo en Dynamic Island");
        }
        addTextInput(kCtrlInputEmailAddr, L"Dirección de correo", L"Ej. tu@correo.com");
        addTextInput(kCtrlInputEmailHost, L"Servidor IMAP", L"Auto por dominio (SSL 993)");
        addTextInput(kCtrlInputEmailAuth, L"Contraseña de app IMAP", L"Ingresa contraseña de aplicación", true);
        endGroup();

        const bool editingExistingMail =
            (static_cast<size_t>(m_selectedEmailIdx) < m_config.emailAccounts.size());
        addActionPair(kCtrlConfirmBindEmail,
                      editingExistingMail ? L"✓ Actualizar correo" : L"✓ Guardar correo", true,
                      kCtrlUnbindEmail, L"Desvincular correo", false);

        addActionPair(kCtrlSyncIslandHub, L"↻ Sincronizar ahora", true, kCtrlOpenNotifCenter,
                      L"Abrir Notificaciones", false);
    } else if (m_activeTab == 3) {
        // ---- Tab 3: 云端真 4K 壁纸（44 款含海滩/风景/建筑/自然/抽象/动漫/人物 + 实时动态渲染 + 勾选轮播）----
        addSection(L"Modo de fondo");
        beginGroup();
        addSubLabel(L"Modo de cambio");
        addSegments(kCtrlWallpaperMode, {L"Sin cambios", L"Fondo fijo", L"Rotación"});
        addSubLabel(L"Intervalo de rotación");
        addSegments(kCtrlWallpaperInterval, {L"5 min", L"15 min", L"30 min", L"1 hora", L"3 horas", L"Diario"});
        addToggle(kCtrlWpRotateCustom, L"Rotar solo los fondos marcados",
                  L"Marca «☑ Rotar» en la esquina de cada fondo (o haz clic derecho)");
        endGroup();

        addActionPair(kCtrlImportWallpapers, L"+ Importar fondo local (.zip / imagen)…", true,
                      kCtrlNextWallpaper, L"↻ Siguiente fondo", false);

        if (m_wallpaperMgr) {
            const auto entries = m_wallpaperMgr->RequestCatalog(m_config.customWallpaperDir)
                ? m_wallpaperMgr->EntriesMeta() : std::vector<WallpaperEntry>{};
            size_t cachedCnt = 0;
            size_t cloudTotal = 0;
            for (const auto& e : entries) {
                if (e.isCloud) {
                    ++cloudTotal;
                    if (e.isDownloaded) ++cachedCnt;
                }
            }
            const std::wstring wpStatus = m_wallpaperMgr->StatusText();
            if (!wpStatus.empty()) {
                m_infoLines.push_back({L"• " + wpStatus, y, false, false});
                y += 22.0f;
            }
            m_infoLines.push_back(
                {L"• Biblioteca 4K en caché: " + std::to_wstring(cachedCnt) + L" / " +
                     std::to_wstring(cloudTotal) + L" fotos  |  En rotación: " +
                     (m_config.wallpaperRotateSelectionCustom
                          ? (std::to_wstring(m_config.wallpaperRotateSelectedIds.size()) + L" fotos")
                          : std::wstring(L"Todos los fondos")),
                 y, true, false});
            y += 24.0f;

            addSection(L"Galería de fondos 4K");
            const int cols = 3;
            const float gapX = 12.0f;
            const float gapY = 12.0f;
            const float tileW = (contentW - gapX * (cols - 1)) / static_cast<float>(cols);
            const float tileH = 108.0f;
            for (size_t i = 0; i < entries.size(); ++i) {
                const int col = static_cast<int>(i % cols);
                const int row = static_cast<int>(i / cols);
                const RectF tr{contentX + col * (tileW + gapX), y + row * (tileH + gapY), tileW, tileH};
                m_controls.push_back({ControlKind::WallpaperTile, kCtrlWallpaperTileBase + static_cast<int>(i),
                                      entries[i].displayName, entries[i].id, L"", tr, tr, 0, 0, 0,
                                      static_cast<int>(i)});
            }
            const int rows = static_cast<int>((entries.size() + cols - 1) / cols);
            y += std::max(1, rows) * (tileH + gapY) + 4.0f;
        }

        addSingleAction(kCtrlOpenWallpaperFolder, L"Abrir carpeta de fondos 4K", false);
        m_infoLines.push_back(
            {L"Nota: los fondos marcados como «Nuevo» aparecen primero. Haz clic en cualquiera para descargarlo y aplicarlo.",
             y, true, false});
        y += 22.0f;
    } else if (m_activeTab == 4) {
        // ---- Tab 4: macOS 桌面文件收纳筐（支持删除）+ 12 款桌面小组件（含航空仪表盘、文档映射 & 分类粘贴板）+ 天气城市搜索 ----
        addSection(L"Organizador de escritorio");
        beginGroup();
        addToggle(kCtrlDesktopBoxes, L"Activar cajas organizadoras en el escritorio",
                  L"Cajas translúcidas redimensionables para ordenar tu escritorio");
        endGroup();

        addActionPair(kCtrlNewDesktopBox, L"+ Nueva caja de escritorio", true,
                      kCtrlAutoOrganizeDesk, L"✦ Organizar escritorio automáticamente", false);
        addSingleAction(kCtrlDissolveAllBoxes, L"Eliminar cajas y devolver archivos al escritorio", false);

        addSection(L"Galería de widgets");
        beginGroup();
        addToggle(kCtrlWidgetsEnabled, L"Activar widgets de escritorio",
                  L"Arrastra un widget sobre otro para apilarlos y usa la rueda para cambiar");
        addToggle(kCtrlWidgetTransparent, L"Widgets transparentes sin fondo",
                  L"Hace los widgets totalmente transparentes sobre el fondo");
        addSlider(kCtrlWidgetOpacity, L"Opacidad de widgets", 0.00f, 0.85f, 0.01f);
        addSubLabel(L"Tamaño general de los widgets (también editable por clic derecho)");
        addSegments(kCtrlWidgetSizePreset, {L"Pequeño", L"Mediano", L"Grande"});
        addToggle(kCtrlWidgetClock, L"1. Reloj analógico y fecha");
        addToggle(kCtrlWidgetWeather, L"2. Clima en vivo por horas");
        addToggle(kCtrlWidgetCalendar, L"3. Calendario mensual (Festivos CO)");
        addToggle(kCtrlWidgetSysmon, L"4. Monitor CPU / RAM / GPU");
        addToggle(kCtrlWidgetNote, L"5. Notas rápidas");
        addToggle(kCtrlWidgetBattery, L"6. Batería y energía");
        addToggle(kCtrlWidgetMusic, L"7. Reproductor de música");
        addToggle(kCtrlWidgetPomodoro, L"8. Temporizador Pomodoro (25 min)");
        addToggle(kCtrlWidgetAi, L"9. Cuotas de IA");
        addToggle(kCtrlWidgetDocs, L"10. Carpeta rápida en escritorio",
                  L"Explora documentos con la rueda y arrastra archivos para organizarlos");
        addToggle(kCtrlWidgetClipboard, L"11. Historial de portapapeles",
                  L"Guarda texto, enlaces, imágenes y archivos copiados");
        addToggle(kCtrlWidgetAviation, L"12. Panel de telemetría (CPU/GPU/Temp)",
                  L"Monitorea CPU, RAM y GPU en tiempo real");
        y += 4.0f;
        const std::wstring curDocDir =
            m_config.docWidgetFolderPath.empty() ? L"Carpeta predeterminada «Documentos»" : m_config.docWidgetFolderPath;
        m_infoLines.push_back({L"Carpeta vinculada: " + curDocDir, y, true, true});
        y += 22.0f;
        endGroup();

        addSingleAction(kCtrlChooseDocFolder, L"Elegir carpeta para el widget de documentos…", true);

        addActionPair(kCtrlStackAllWidgets, L"⧉ Apilar widgets activos", false,
                      kCtrlUnstackAllWidgets, L"⊞ Desagrupar todos los widgets", false);

        addSection(L"Ubicación y ciudad para el clima");
        beginGroup();
        addSubLabel(L"Ciudades rápidas");
        addSegments(kCtrlWeatherCity, {L"Auto", L"Cali", L"Bogotá", L"Medellín", L"Madrid"});
        addTextInput(kCtrlInputWeatherCity, L"Buscar ciudad…",
                     L"Escribe una ciudad (ej. Cali / Bogotá / Madrid) y pulsa Enter");
        if (!Str::Trim(m_weatherCityDraft).empty()) {
            const auto matches = WeatherService::SearchBuiltInCities(m_weatherCityDraft, 6);
            if (!matches.empty()) {
                const int cols = 3;
                const float gap = 8.0f;
                const float cw = (contentW - rowPad * 2.0f - gap * static_cast<float>(cols - 1)) /
                                 static_cast<float>(cols);
                for (size_t mi = 0; mi < matches.size(); ++mi) {
                    const int col = static_cast<int>(mi % static_cast<size_t>(cols));
                    const std::wstring chipText =
                        matches[mi].displayName +
                        (matches[mi].province.empty() ? L"" : (L" · " + matches[mi].province));
                    const RectF rc{contentX + rowPad + static_cast<float>(col) * (cw + gap), y + 2.0f, cw, 28.0f};
                    const bool isCur = (_wcsicmp(m_config.weatherCity.c_str(), matches[mi].displayName.c_str()) == 0);
                    ControlItem ci{ControlKind::ActionBtn, kCtrlWeatherSuggestBase + static_cast<int>(mi), chipText,
                                   L"", L"", rc, rc, 0, 0, 0, 0, isCur};
                    ci.payload = matches[mi].displayName;
                    m_controls.push_back(std::move(ci));
                    if (col == cols - 1 || mi + 1 == matches.size()) {
                        y += 34.0f;
                    }
                }
            }
        }
        {
            const std::wstring curWeatherStatus =
                m_config.weatherCity.empty()
                    ? L"Modo actual: ubicación automática"
                    : (L"Ciudad fija: " + m_config.weatherCity + L" (también puedes cambiarla desde el widget)");
            m_infoLines.push_back({curWeatherStatus, y + 4.0f, true, true});
            y += 23.0f;
            if (!m_weatherSearchHint.empty()) {
                m_infoLines.push_back({m_weatherSearchHint, y + 2.0f, false, true});
                y += 22.0f;
            }
        }
        endGroup();

        addActionPair(kCtrlApplyWeatherCity, L"✓ Cambiar ciudad", true,
                      kCtrlAutoWeatherCity, L"📍 Ubicación automática", false);
        addActionPair(kCtrlRefreshWeather, L"↻ Actualizar clima ahora", false, kCtrlResetWidgets, L"Restablecer widgets",
                      false);
    } else if (m_activeTab == 5) {
        // ---- Tab 5: 三生态手机屏幕镜像（iPhone · 安卓 · 鸿蒙 HarmonyOS） ----
        addSection(L"Espejo móvil (3 ecosistemas)");
        beginGroup();
        addSubLabel(L"Pestaña predeterminada");
        addSegments(kCtrlPhoneMirrorTab, {L"iPhone", L"Android 120Hz", L"HarmonyOS"});
        endGroup();

        addActionPair(kCtrlOpenIPhoneMirror, L"▶ Abrir espejo iPhone", true,
                      kCtrlOpenAndroidMirror, L"▶ Abrir espejo Android 120Hz", true);
        addActionPair(kCtrlOpenHarmonyMirror, L"▶ Abrir espejo HarmonyOS", true,
                      kCtrlHarmonyWirelessDisplay, L"Pantalla inalámbrica", false);

        addSection(L"Android 120Hz (USB / inalámbrico)");
        beginGroup();
        addTextInput(kCtrlInputAndroidAddr, L"Dirección IP:puerto",
                     L"IP:puerto de depuración inalámbrica (ej. 192.168.1.88:38421)");
        addSubLabel(L"Calidad y fluidez Android");
        addSegments(kCtrlAndroidMode, {L"120Hz Ultra", L"60Hz Equilibrado", L"Baja latencia"});
        addSubLabel(L"Modo de teclado físico");
        addSegments(kCtrlAndroidKeyboardMode, {L"Teclado HID directo (recomendado)", L"Modo compatible SDK"});
        addToggle(kCtrlAndroidScreenOff, L"Apagar pantalla del móvil al proyectar (ahorro de batería)");
        addToggle(kCtrlAndroidTopmost, L"Mantener ventana siempre encima y contraer controles");
        m_infoLines.push_back(
            {L"Sugerencia: activa 'Depuración USB (ajustes de seguridad)' en Opciones de desarrollador si el control táctil o teclado no responde.",
             y + 4.0f, true, true});
        y += 24.0f;
        endGroup();

        addSection(L"Espejo HarmonyOS");
        beginGroup();
        addTextInput(kCtrlInputHarmonyAddr, L"Dirección HarmonyOS", L"Ej. 192.168.1.88:5555");
        addSubLabel(L"Calidad y fluidez HarmonyOS");
        addSegments(kCtrlHarmonyMode, {L"120Hz Ultra", L"60Hz Equilibrado", L"Baja latencia"});
        addToggle(kCtrlHarmonyScreenOff, L"Apagar pantalla del móvil al proyectar (ahorro de batería)");
        addToggle(kCtrlHarmonyTopmost, L"Mantener ventana siempre encima y contraer controles");
        endGroup();

        addSection(L"Espejo iPhone (iOS / AirPlay)");
        beginGroup();
        addTextInput(kCtrlInputIPhoneName, L"Nombre del receptor", L"MacDock AirPlay");
        addSubLabel(L"Perfil de calidad de streaming");
        addSegments(kCtrlIPhoneMode, {L"Alta calidad (60 fps)", L"Equilibrado", L"Baja latencia"});
        addToggle(kCtrlIPhoneAutoCrop, L"Recortar bordes negros solo en modo horizontal");
        addToggle(kCtrlIPhoneAutoFold, L"Contraer barra de controles al iniciar transmisión");
        m_infoLines.push_back(
            {L"Nota: AirPlay en iOS es un flujo unidireccional de audio y video; para escribir desde el PC en iPhone, empareja el teclado por Bluetooth.",
             y + 4.0f, true, true});
        y += 24.0f;
        endGroup();

        addActionPair(kCtrlInstallAppleUsb, L"Configurar driver USB iPhone", false,
                      kCtrlOpenControlCenter, L"Abrir Centro de Control", false);
    } else if (m_activeTab == 6) {
        // ---- Tab 6: 启动台与全局快捷键 ----
        addSection(L"Launchpad Liquid Glass");
        beginGroup();
        addSubLabel(L"Estilo de Launchpad");
        addSegments(kCtrlLaunchpadMode, {L"Pantalla completa", L"Ventana flotante Liquid Glass"});
        addSubLabel(L"Material de cristal");
        addSegments(kCtrlLaunchpadGlassStyle,
                    {L"Claro", L"Transparente", L"Aurora", L"Esmerilado", L"Igual al Dock"});
        addSlider(kCtrlLaunchpadOpacity, L"Opacidad de cristal de Launchpad", 0.00f, 0.92f, 0.01f);
        addSlider(kCtrlLaunchpadBlur, L"Desenfoque de Launchpad", 0.0f, 44.0f, 1.0f);
        addToggle(kCtrlLaunchpadDualPane, L"Vista en doble panel (Frecuentes + Todas)");
        addToggle(kCtrlLaunchpadHideNames, L"Ocultar nombres bajo los iconos",
                  L"Oculta los nombres en Launchpad para un diseño minimalista");
        endGroup();

        addSection(L"Búsqueda rápida, portapapeles y calculadora");
        beginGroup();
        addToggle(kCtrlDoubleCtrlSearch, L"Activar búsqueda rápida y portapapeles",
                  L"Indexa tus archivos al abrirse para buscar, calcular y ver el portapapeles");
        {
            pushRowDividerIfNeeded();
            const int qsSlot = 7;
            const std::wstring curVal = m_config.quickSearchHotkey;
            const bool isRec = (m_recordingHotkeySlot == qsSlot);
            std::wstring dispKey;
            if (isRec) {
                dispKey = L"Pulsa nueva combinación… (Esc cancelar)";
            } else if (curVal.empty() || _wcsicmp(curVal.c_str(), L"double_ctrl") == 0) {
                dispKey = L"Doble Ctrl";
            } else {
                dispKey = hotkey_logic::FormatShortcutDisplay(curVal);
            }
            m_infoLines.push_back({L"Atajo de búsqueda rápida", y + 9.0f, false, true});
            const float clrW = 54.0f;
            const float dblW = 86.0f;
            const float recW = 166.0f;
            const float clrX = contentX + contentW - rowPad - clrW;
            const float dblX = clrX - 6.0f - dblW;
            const float recX = dblX - 6.0f - recW;
            const RectF recRc{recX, y + 5.0f, recW, 27.0f};
            const RectF dblRc{dblX, y + 5.0f, dblW, 27.0f};
            const RectF clrRc{clrX, y + 5.0f, clrW, 27.0f};
            m_controls.push_back({ControlKind::ActionBtn, kCtrlHkRecordBase + qsSlot, dispKey, L"", L"", recRc, recRc,
                                  0, 0, 0, 0, isRec});
            const bool isDoubleCtrl =
                (curVal.empty() || _wcsicmp(curVal.c_str(), L"double_ctrl") == 0);
            m_controls.push_back({ControlKind::ActionBtn, kCtrlResetQuickSearchDoubleCtrl, L"Doble Ctrl", L"", L"",
                                  dblRc, dblRc, 0, 0, 0, 0, isDoubleCtrl && !isRec});
            m_controls.push_back({ControlKind::ActionBtn, kCtrlHkClearBase + qsSlot, L"Quitar", L"", L"", clrRc, clrRc,
                                  0, 0, 0, 0, false});
            y += 38.0f;
            m_infoLines.push_back(
                {m_hotkeyFeedbackSlot == qsSlot && !m_hotkeyRecordHint.empty()
                     ? m_hotkeyRecordHint
                     : L"Haz clic en la casilla para grabar tu atajo preferido.",
                 y + 3.0f, true, true});
            y += 22.0f;
        }
        endGroup();

        addSection(L"Interruptor general de atajos globales");
        beginGroup();
        addToggle(kCtrlGlobalHotkeys, L"Activar atajos globales",
                  L"Personaliza o desactiva cada atajo individualmente abajo");
        addToggle(kCtrlWinDigitHotkeys, L"Usar Win + 1..9 para abrir apps del Dock",
                  L"Las teclas 1 al 9 abren las primeras 9 apps fijadas en el Dock");
        addToggle(kCtrlMouseSideSnap, L"Dividir ventanas con botones laterales del mouse",
                  L"Si se desactiva, los botones laterales funcionan normal (Atrás/Adelante)");
        addToggle(kCtrlSnapHotkeys, L"Atajos de división de ventanas",
                  L"Requiere activar atajos globales (Ctrl+Alt + flechas / Enter)");
        addToggle(kCtrlHotCorners, L"Activar esquinas activas", L"Esquina sup-izq: Mission Control · sup-der: Launchpad");
        endGroup();

        addSection(L"Atajos personalizados");
        beginGroup();
        y += 4.0f;
        const std::wstring hkBanner =
            m_config.enableGlobalHotkeys
                ? L"Atajos activos: haz clic en cualquier casilla para cambiar la combinación"
                : L"Interruptor general apagado: activa los atajos globales arriba para usar estas combinaciones.";
        m_infoLines.push_back({hkBanner, y, !m_config.enableGlobalHotkeys, true});
        y += 22.0f;
        const auto warning = m_callbacks.onQueryHotkeyWarning ? m_callbacks.onQueryHotkeyWarning() : std::wstring{};
        if (!warning.empty()) {
            m_infoLines.push_back({L"• " + warning, y, false, true});
            y += 22.0f;
        }
        if (!m_hotkeyRecordHint.empty() && m_hotkeyFeedbackSlot != 7 && m_hotkeyFeedbackSlot != kCtrlStageShortcut) {
            m_infoLines.push_back({L"• " + m_hotkeyRecordHint, y, false, true});
            y += 22.0f;
        }
        static const wchar_t* kHkLabels[7] = {
            L"1. Launchpad",
            L"2. Spotlight",
            L"3. Mission Control",
            L"4. Organizador visual",
            L"5. Centro de Control",
            L"6. Centro de Notificaciones",
            L"7. Mostrar / Ocultar barra de tareas",
        };
        for (int hi = 0; hi < 7; ++hi) {
            if (hi > 0) m_rowDividers.push_back({contentX + rowPad, contentX + contentW - rowPad, y});
            const std::wstring* field = HotkeyFieldForSlot(m_config, hi);
            const std::wstring curVal = field ? *field : L"off";
            const bool isRec = (m_recordingHotkeySlot == hi);
            const std::wstring btnText =
                isRec ? L"Pulsa combinación… (Esc cancelar)" : hotkey_logic::FormatShortcutDisplay(curVal);
            m_infoLines.push_back({kHkLabels[hi], y + 8.0f, false, true});
            const float clearW = 58.0f;
            const float recW = 190.0f;
            const float clearX = contentX + contentW - rowPad - clearW;
            const float recX = clearX - 8.0f - recW;
            const RectF recRc{recX, y + 4.0f, recW, 26.0f};
            const RectF clrRc{clearX, y + 4.0f, clearW, 26.0f};
            m_controls.push_back(
                {ControlKind::ActionBtn, kCtrlHkRecordBase + hi, btnText, L"", L"", recRc, recRc, 0, 0, 0, 0, isRec});
            m_controls.push_back(
                {ControlKind::ActionBtn, kCtrlHkClearBase + hi, L"Quitar", L"", L"", clrRc, clrRc, 0, 0, 0, 0, false});
            y += 35.0f;
        }
        y += 2.0f;
        endGroup();

        addSingleAction(kCtrlClearAllHotkeys, L"Limpiar todos los atajos", false);

        addActionPair(kCtrlAddLaunchpadApp, L"+ Añadir app al Launchpad…", true,
                      kCtrlOpenLaunchpad, L"Abrir Launchpad", false);

        if (!m_config.launchpadCustomApps.empty()) {
            m_infoLines.push_back(
                {L"• Apps añadidas manualmente al Launchpad: " + std::to_wstring(m_config.launchpadCustomApps.size()) +
                     L" (también puedes arrastrar .exe / .lnk)",
                 y, true, false});
            y += 22.0f;
        }

        addActionPair(kCtrlRestoreLpHidden, L"Restaurar iconos ocultos", false,
                      kCtrlOpenConfig, L"Abrir archivo config.json", false);

        addActionPair(kCtrlRestoreDefaults, L"Restablecer todo", false,
                      kCtrlRestoreTaskbar, L"Restaurar barra de tareas ahora", false);
    } else if (m_activeTab == 7) {
        // ---- Tab 7: 官方宣传网站更新源与开发者日志 ----
        addSection(L"Versión");
        beginGroup();
        y += 6.0f;
        UpdateCheckStatus st;
        if (m_updateChecker) st = m_updateChecker->Status();
        m_awaitingInstallerStatus = st.waitingForInstaller;
        m_infoLines.push_back(
            {L"Versión instalada: MacDock v2 · " + st.currentVersion +
                 (st.hasUpdate ? (L"   |   Disponible: v" + st.latestVersion) : L"   |   Edición personal"),
             y, false, true});
        y += 23.0f;
        m_infoLines.push_back(
            {personal_repo::SourceDisplayLabel() + L" (mantiene tu configuración al actualizar)", y, true, true});
        y += 23.0f;
        m_infoLines.push_back({L"Estado: " + st.statusText, y, !st.hasUpdate, true});
        y += 23.0f;
        addToggle(kCtrlAutoCheckUpdates, L"Buscar actualizaciones automáticamente");
        endGroup();

        const bool installBlocked = st.waitingForInstaller || st.installationUnconfirmed;
        const bool busy = st.checking || st.downloading;
        const bool upgradeAction = st.hasUpdate || installBlocked;
        const std::wstring rightBtnLabel = st.downloading
            ? (L"Descargando (" + std::to_wstring(st.downloadProgressPct) + L"%)…")
            : st.waitingForInstaller ? L"Esperando instalador…"
            : st.installationUnconfirmed ? L"Revisa el instalador"
            : st.checking && upgradeAction ? L"Espera la verificación"
            : upgradeAction ? L"Descargar e instalar" : L"Abrir GitHub personal";
        addActionPair(kCtrlCheckUpdates, st.checking ? L"Buscando…" : L"Buscar actualizaciones", !busy,
                      upgradeAction ? kCtrlUpgradeNow : kCtrlOpenGitHubRelease,
                      rightBtnLabel, upgradeAction && !busy && !installBlocked);
        m_controls[m_controls.size() - 2].disabled = busy;
        m_controls.back().disabled = upgradeAction && (busy || installBlocked);
        if (installBlocked) {
            addSingleAction(kCtrlOpenGitHubRelease, L"Abrir página de releases", false);
        }

        addSection(L"Notas de la versión");
        beginGroup();
        y += 8.0f;
        const auto logLines = UpdateChecker::LoadDeveloperChangelogLines();
        for (const auto& ln : logLines) {
            const bool isHdr = (!ln.empty() && (ln[0] == L'#' || ln[0] == L'【'));
            m_infoLines.push_back({ln, y, !isHdr, true});
            y += 22.0f;
        }
        y += 6.0f;
        endGroup();
    } else if (m_activeTab == 8) {
        // ---- Tab 8: 软件打赏支持页面（微信支付 & 支付宝收款码）----
        LoadDonationQrBitmaps();
        addSection(L"Acerca de MacDock v2");
        beginGroup();
        y += 8.0f;
        m_infoLines.push_back({L"Gracias por usar MacDock v2 (Edición personal en español).", y, false, true});
        y += 26.0f;
        m_donateQrYDip = y;
        y += 268.0f;
#ifdef MACDOCK_DEV_ADMIN
        m_infoLines.push_back(
            {L"Puedes reemplazar los códigos colocando wechat_qr.jpg / alipay_qr.jpg en la carpeta de recursos", y, true, true});
        y += 24.0f;
#endif
        endGroup();

#ifdef MACDOCK_DEV_ADMIN
        addActionPair(kCtrlOpenDonateFolder, L"Abrir carpeta de recursos", false,
                      kCtrlOpenGitHubRelease, L"Abrir repositorio en GitHub", true);
#else
        addSingleAction(kCtrlOpenGitHubRelease, L"Abrir repositorio en GitHub", true);
#endif
    } else {
        // ---- Tab 9: 问题反馈（公开版仅提供用户匿名反馈与 GitHub Issues，开发者后台经 MACDOCK_DEV_ADMIN 宏隔离）----
        m_bugThumbYDip = -1.0f;
        addSection(L"Enviar comentario o fallo");
        beginGroup();
        addSubLabel(L"Categoría");
        addSegments(kCtrlBugCategory, {L"Error", L"Interfaz", L"Rendimiento", L"Sugerencia"});
        addTextInput(kCtrlInputBugTitle, L"Título breve", L"Resumen en una frase (obligatorio)");
        addTextInput(kCtrlInputBugDesc, L"Pasos para reproducir",
                     L"Describe qué ocurrió. Puedes pegar capturas con Ctrl+V…", false, true);
        addTextInput(kCtrlInputBugContact, L"Contacto (opcional)", L"Correo o usuario para seguimiento");
        y += 4.0f;
        if (!m_bugAttachments.empty()) {
            m_infoLines.push_back(
                {L"📎 Capturas adjuntas (" + std::to_wstring(m_bugAttachments.size()) + L"/3):",
                 y, false, true});
            y += 20.0f;
            m_bugThumbYDip = y;
            y += 88.0f;
        } else {
            m_infoLines.push_back({L"Tip: haz clic en «Adjuntar captura» o pega una imagen con Ctrl+V (máx. 3)",
                                   y, true, true});
            y += 22.0f;
        }
        const std::wstring statusTxt = !m_bugLocalHint.empty()
                                           ? m_bugLocalHint
                                           : (!bugSnap.statusMessage.empty()
                                                  ? bugSnap.statusMessage
                                                  : L"Puedes reportar problemas o sugerencias directamente en tu GitHub Issues.");
        m_infoLines.push_back({L"• " + statusTxt, y, false, true});
        y += 22.0f;
        if (!bugSnap.reporterTag.empty()) {
            m_infoLines.push_back(
                {L"• Código de reporte local: " + bugSnap.reporterTag,
                 y, true, true});
            y += 22.0f;
        }
        endGroup();

        addActionPair(kCtrlAddBugImage,
                      L"+ Adjuntar captura (" + std::to_wstring(m_bugAttachments.size()) + L"/3)", false,
                      kCtrlClearBugImages, L"Limpiar capturas", false);

#ifdef MACDOCK_DEV_ADMIN
        addActionPair(kCtrlSubmitBug, bugSnap.busy ? L"Enviando…" : L"Enviar reporte", true,
                      kCtrlToggleAdminLogin,
                      bugSnap.isAdmin ? L"Panel admin activo" : L"Acceso admin", false);
#else
        addActionPair(kCtrlSubmitBug, bugSnap.busy ? L"Enviando…" : L"Enviar reporte anónimo", true,
                      kCtrlOpenGitHubIssues, L"Abrir GitHub Issues", false);
#endif

        if (!bugSnap.myItems.empty() || !bugSnap.isAdmin) {
            const std::wstring myHdr =
                L"📋 Mis reportes" +
                (bugSnap.reporterTag.empty() ? L"" : (L" · " + bugSnap.reporterTag)) +
                L" (" + std::to_wstring(bugSnap.myItems.size()) + L")";
            addSection(myHdr.c_str());
            addSingleAction(kCtrlRefreshMyBugs, L"↻ Actualizar estado", false);
            if (bugSnap.myItems.empty()) {
                beginGroup();
                y += 8.0f;
                m_infoLines.push_back(
                    {L"Aún no has enviado reportes desde este equipo.", y, true,
                     true});
                y += 24.0f;
                endGroup();
            } else {
                const size_t maxMy = std::min<size_t>(bugSnap.myItems.size(), 20);
                for (size_t mi = 0; mi < maxMy; ++mi) {
                    const auto& mb = bugSnap.myItems[mi];
                    const bool resolved = (mb.status == L"resolved");
                    beginGroup();
                    y += 6.0f;
                    const std::wstring l1 =
                        L"#" + std::to_wstring(mb.seq) + L" [" + mb.category + L"] " +
                        (resolved ? L"✅ 已处理 · " : L"● 待处理 · ") + mb.title;
                    m_infoLines.push_back({l1, y, false, true});
                    y += 21.0f;
                    if (!mb.adminReply.empty()) {
                        const std::wstring repLine =
                            L"💬 开发者回复：" + mb.adminReply +
                            (mb.fixedVersion.empty() ? L"" : (L"（修复版本 v" + mb.fixedVersion + L"）")) +
                            (mb.repliedAt.empty() ? L"" : (L" · " + mb.repliedAt));
                        m_infoLines.push_back({repLine, y, false, true});
                        y += 21.0f;
                    } else {
                        m_infoLines.push_back({L"进度：已送达开发者看板，正在排查处理中 · 提交于 " + mb.createdAt,
                                               y, true, true});
                        y += 21.0f;
                    }
                    endGroup();
                }
            }
        }

#ifdef MACDOCK_DEV_ADMIN
        if (!bugSnap.isAdmin) {
            if (m_showAdminLoginBox) {
                addSection(L"Panel de administrador");
                beginGroup();
                addTextInput(kCtrlInputAdminKey, L"Clave de administrador", L"Ingresa clave de administrador", true);
                y += 4.0f;
                m_infoLines.push_back(
                    {L"• 安全说明：客户端不内置任何密钥；验证通过后使用 Windows DPAPI 绑定当前系统账户加密保存。",
                     y, true, true});
                y += 22.0f;
                endGroup();
                addSingleAction(kCtrlVerifyAdminKey, L"✓ 云端验证并激活本机管理员推送与完整清单", true);
            }
        } else {
            const std::wstring hdr =
                L"🛡 管理员专属 · 全量用户反馈清单（共 " + std::to_wstring(bugSnap.totalCount) +
                L" 条 · 待处理 " + std::to_wstring(bugSnap.openCount) + L" 条 · 后台实时推送已开启）";
            addSection(hdr.c_str());
            addActionPair(kCtrlRefreshBugs, L"↻ Actualizar lista", true,
                          kCtrlOpenBugWebAdmin, L"🌐 打开云端网页管理控制台", false);

            if (bugSnap.items.empty()) {
                beginGroup();
                y += 8.0f;
                m_infoLines.push_back({L"当前暂无用户提交的 Bug 反馈记录。新反馈到达时将自动向您弹出桌面横幅与灵动岛推送！",
                                       y, true, true});
                y += 24.0f;
                endGroup();
            } else {
                const size_t maxShow = std::min<size_t>(bugSnap.items.size(), 40);
                for (size_t bi = 0; bi < maxShow; ++bi) {
                    const auto& b = bugSnap.items[bi];
                    const bool resolved = (b.status == L"resolved");
                    beginGroup();
                    y += 6.0f;
                    const std::wstring line1 =
                        L"#" + std::to_wstring(b.seq) + L" [" + b.category + L"] " +
                        (resolved ? L"✓ 已解决 · " : L"● 待处理 · ") + b.title;
                    m_infoLines.push_back({line1, y, resolved, true});
                    y += 21.0f;

                    if (!b.description.empty() && b.description != b.title) {
                        std::wstring desc = b.description;
                        for (wchar_t& ch : desc) {
                            if (ch == L'\r' || ch == L'\n') ch = L' ';
                        }
                        if (desc.size() > 66) desc = desc.substr(0, 64) + L"…";
                        m_infoLines.push_back({L"详情：" + desc, y, true, true});
                        y += 20.0f;
                    }

                    const std::wstring meta =
                        (b.reporterTag.empty() ? L"" : (L"反馈人 " + b.reporterTag + L" · ")) +
                        L"v" + b.version + L" · " + b.osInfo +
                        (b.contact.empty() ? L"" : (L" · 联系：" + b.contact)) +
                        (b.images.empty() ? L"" : (L" · 📎 附 " + std::to_wstring(b.images.size()) + L" 张截图")) +
                        L" · " + b.createdAt;
                    m_infoLines.push_back({meta, y, true, true});
                    y += 21.0f;

                    if (!b.adminReply.empty()) {
                        const std::wstring repMeta =
                            L"💬 已回复反馈人：" + b.adminReply +
                            (b.fixedVersion.empty() ? L"" : (L" (v" + b.fixedVersion + L")")) +
                            (b.repliedAt.empty() ? L"" : (L" · " + b.repliedAt));
                        m_infoLines.push_back({repMeta, y, false, true});
                        y += 21.0f;
                    }
                    endGroup();

                    if (!b.images.empty()) {
                        addSingleAction(kCtrlBugViewImgBase + static_cast<int>(bi),
                                        L"🖼 查看用户提交的反馈截图 (" + std::to_wstring(b.images.size()) + L" 张)",
                                        false, b.id);
                    }
                    addSingleAction(kCtrlBugReplyFixedBase + static_cast<int>(bi),
                                    b.adminReply.empty() ? L"✅ 回复反馈人「BUG已修复」并标记已解决"
                                                         : L"✅ 重新发送「BUG已修复」回复给反馈人",
                                    !resolved, b.id);
                    addActionPair(kCtrlBugResolveBase + static_cast<int>(bi),
                                  resolved ? L"↺ 重新标记为待处理" : L"✓ 仅标记已解决", false,
                                  kCtrlBugDeleteBase + static_cast<int>(bi), L"🗑 删除此条反馈", false, b.id, b.id);
                }
            }
            addSingleAction(kCtrlLogoutAdmin, L"退出本机管理员身份（关闭实时推送与清单展示）", false);
        }
#endif
    }

    m_maxScrollDip = std::max(0.0f, (y + 24.0f) - m_panelH);
    m_scrollDip = mathx::Clamp(m_scrollDip, 0.0f, m_maxScrollDip);
}

bool SettingsWindow::UpdatePanelHeightForMonitor(HMONITOR mon) {
    if (!mon && m_hwnd) mon = MonitorFromWindow(m_hwnd, MONITOR_DEFAULTTONEAREST);
    if (!mon) {
        POINT pt{};
        GetCursorPos(&pt);
        mon = MonitorFromPoint(pt, MONITOR_DEFAULTTOPRIMARY);
    }
    MONITORINFO mi{};
    mi.cbSize = sizeof(mi);
    if (!mon || !GetMonitorInfoW(mon, &mi)) return false;
    const float dpi = panel_fit::Dpi(mon,m_dpiScale);
    const float next = panel_fit::Scale(mi.rcWork,dpi,{m_panelW,480.f,m_shadowPad});
    const float workHDip = static_cast<float>(mi.rcWork.bottom - mi.rcWork.top - 2) / next;
    const float targetH = std::floor(std::clamp(workHDip - 2*m_shadowPad - 4.f, 480.f, 724.f));
    const bool changed = std::fabs(targetH - m_panelH) > 0.5f || std::fabs(next-m_dpiScale) > 0.0001f;
    m_dpiScale=next;
    m_panelH=targetH;
    return changed;
}

void SettingsWindow::RecreateTextFormats() {
    m_titleFmt =
        m_glass.CreateTextFormat(13.5f, DWRITE_FONT_WEIGHT_SEMI_BOLD, DWRITE_TEXT_ALIGNMENT_LEADING, true);
    m_headerTitleFmt =
        m_glass.CreateTextFormat(16.0f, DWRITE_FONT_WEIGHT_SEMI_BOLD, DWRITE_TEXT_ALIGNMENT_LEADING, true);
    m_sectionFmt =
        m_glass.CreateTextFormat(13.6f, DWRITE_FONT_WEIGHT_SEMI_BOLD, DWRITE_TEXT_ALIGNMENT_LEADING, true);
    m_labelFmt =
        m_glass.CreateTextFormat(13.0f, DWRITE_FONT_WEIGHT_NORMAL, DWRITE_TEXT_ALIGNMENT_LEADING, true);
    m_editFmt =
        m_glass.CreateTextFormat(12.5f, DWRITE_FONT_WEIGHT_NORMAL, DWRITE_TEXT_ALIGNMENT_LEADING, false);
    m_subFmt =
        m_glass.CreateTextFormat(11.4f, DWRITE_FONT_WEIGHT_NORMAL, DWRITE_TEXT_ALIGNMENT_LEADING, true);
    m_valueFmt =
        m_glass.CreateTextFormat(12.0f, DWRITE_FONT_WEIGHT_MEDIUM, DWRITE_TEXT_ALIGNMENT_TRAILING, false);
    m_centerFmt =
        m_glass.CreateTextFormat(12.0f, DWRITE_FONT_WEIGHT_MEDIUM, DWRITE_TEXT_ALIGNMENT_CENTER, true);
    m_tabFmt =
        m_glass.CreateTextFormat(13.0f, DWRITE_FONT_WEIGHT_MEDIUM, DWRITE_TEXT_ALIGNMENT_LEADING, true);
    m_selectedTabFmt =
        m_glass.CreateTextFormat(13.0f, DWRITE_FONT_WEIGHT_SEMI_BOLD, DWRITE_TEXT_ALIGNMENT_LEADING, true);
    m_smallCenterFmt =
        m_glass.CreateTextFormat(10.5f, DWRITE_FONT_WEIGHT_SEMI_BOLD, DWRITE_TEXT_ALIGNMENT_CENTER, true);
}

void SettingsWindow::CenterOnCurrentMonitor() {
    if (!m_hwnd) return;
    POINT pt{};
    GetCursorPos(&pt);
    HMONITOR mon = MonitorFromPoint(pt, MONITOR_DEFAULTTOPRIMARY);
    MONITORINFO mi{};
    mi.cbSize = sizeof(mi);
    if (!GetMonitorInfoW(mon, &mi)) return;
    if (UpdatePanelHeightForMonitor(mon)) {
        BuildLayout();
        m_glass.ConfigureCard(m_panelW, m_panelH, m_shadowPad, kSettingsCorner, m_dpiScale, m_theme, 32.0f,
                              LiquidGlass::ContentTint(m_theme.dark));
        RecreateTextFormats();
        RedrawContent();
    }
    const int winW = m_glass.WindowWidthPx();
    const int winH = m_glass.WindowHeightPx();
    const int left = mi.rcWork.left + (mi.rcWork.right - mi.rcWork.left - winW) / 2;
    const int top = mi.rcWork.top + (mi.rcWork.bottom - mi.rcWork.top - winH) / 2;
    SetWindowPos(m_hwnd, HWND_NOTOPMOST, left, top, winW, winH, SWP_NOACTIVATE | SWP_SHOWWINDOW);
}

void SettingsWindow::RebuildPresentation(HMONITOR targetMon) {
    if (targetMon) {
        UINT dx = 96, dy = 96;
        if (SUCCEEDED(GetDpiForMonitor(targetMon, MDT_EFFECTIVE_DPI, &dx, &dy)) && dx > 0) {
            m_dpiScale = static_cast<float>(dx) / 96.0f;
        }
    }
    UpdatePanelHeightForMonitor(targetMon);

    BuildLayout();
    m_glass.ConfigureCard(m_panelW, m_panelH, m_shadowPad, kSettingsCorner, m_dpiScale, m_theme, 32.0f,
                          LiquidGlass::ContentTint(m_theme.dark));
    RecreateTextFormats();

    RedrawContent();

}

void SettingsWindow::RebuildAfterDeviceLoss(const Theme& theme) {
    m_theme = theme;
    if (!m_visible || !m_hwnd || IsIconic(m_hwnd) || !IsWindowVisible(m_hwnd)) return;
    RebuildPresentation(MonitorFromWindow(m_hwnd, MONITOR_DEFAULTTONEAREST));
}

void SettingsWindow::Show(const DockConfig& config, const Theme& theme, float dpiScale, int initialTab) {
    if (!m_hwnd) return;
    const bool alreadyOpen = m_visible;
    if (IsIconic(m_hwnd)) {
        ShowWindow(m_hwnd, SW_RESTORE);
    }
    if (!m_hwnd || IsIconic(m_hwnd)) return;

    const bool validTab = initialTab >= 0 && initialTab < kTabCount;
    const bool navigate = validTab && (initialTab != m_activeTab || !m_settingsSearchDraft.empty());
    if (!alreadyOpen || navigate) {
        // A deliberate navigation commits the focused edit before changing
        // the page. Merely waking the same editing session never flushes it.
        BlurTextInput();
        m_settingsSearchDraft.clear();
        m_searchHits.clear();
        m_hoverCtrl = -1;
        m_activeSliderCtrl = -1;
    }
    if (navigate) {
        m_activeTab = initialTab;
        m_scrollDip = 0.0f;
        m_recordingHotkeySlot = -1;
        m_hotkeyRecordHint.clear();
    }
    if (!alreadyOpen) {
        m_config = config;
        m_lookHistory.before.reset();
        m_back.clear();
        m_forward.clear();
        m_searchSelection=0;
        m_dpiScale = std::max(1.0f, dpiScale);
        m_weatherCityDraft = m_config.weatherCity;
        m_weatherSearchHint.clear();
        m_selectedEmailIdx = 0;
        LoadEmailDraftFromSelection();
        LoadAiQuotaDrafts();
    }
    m_theme = theme;
    m_autoStart = AutoStart::IsEnabled(true);
    if (!alreadyOpen || validTab) {
        if (m_activeTab == 3 && m_wallpaperMgr) {
            m_wallpaperMgr->RequestCatalog(m_config.customWallpaperDir, true);
        }
        if (m_activeTab == 9 && m_bugService) {
            m_bugService->RefreshMyBugsAsync();
            if (m_bugService->IsAdminUnlocked()) m_bugService->RefreshAdminListAsync();
        }
    }

    HMONITOR targetMon = nullptr;
    if (!alreadyOpen) {
        POINT pt{};
        GetCursorPos(&pt);
        targetMon = MonitorFromPoint(pt, MONITOR_DEFAULTTOPRIMARY);
    } else {
        targetMon = MonitorFromWindow(m_hwnd, MONITOR_DEFAULTTONEAREST);
    }
    RebuildPresentation(targetMon);

    if (!alreadyOpen) {
        CenterOnCurrentMonitor();
    } else {
        RECT wr{};
        GetWindowRect(m_hwnd, &wr);
        int targetLeft = wr.left;
        int targetTop = wr.top;
        MONITORINFO mi{};
        mi.cbSize = sizeof(mi);
        if (targetMon && GetMonitorInfoW(targetMon, &mi)) {
            const auto pos=panel_fit::Place(mi.rcWork,m_glass.WindowWidthPx(),m_glass.WindowHeightPx(),targetLeft,targetTop);
            targetLeft=pos.x;
            targetTop=pos.y;
        }
        SetWindowPos(m_hwnd, HWND_NOTOPMOST, targetLeft, targetTop, m_glass.WindowWidthPx(),
                     m_glass.WindowHeightPx(), SWP_NOACTIVATE | SWP_SHOWWINDOW);
    }

    if (!m_hwnd || !IsWindowVisible(m_hwnd) || IsIconic(m_hwnd)) return;
    m_visible = true;
    if (GetForegroundWindow() != m_hwnd) SetForegroundWindow(m_hwnd);
    if (m_hwnd && GetForegroundWindow() == m_hwnd && IsWindowVisible(m_hwnd) && !IsIconic(m_hwnd)) {
        SetFocus(m_hwnd);
    }
}


void SettingsWindow::Minimize() {
    if (!m_hwnd || !m_visible) return;
    if (m_callbacks.onMinimizeSettings) {
        m_callbacks.onMinimizeSettings(m_hwnd);
    } else {
        ShowWindow(m_hwnd, SW_MINIMIZE);
    }
}

void SettingsWindow::Hide() {
    m_press={};
    m_rightPress={};
    if (!m_settingsSearchDraft.empty()) EndSettingsSearch();
    if (m_hwnd) KillTimer(m_hwnd, kTimerLensTravel);
    m_lensTravel = {};
    if (!m_visible) return;
    m_visible = false;
    const bool sliderPending = m_activeSliderCtrl >= 0;
    m_activeSliderCtrl = -1;
    if (sliderPending && m_callbacks.onConfigChanged) m_callbacks.onConfigChanged(m_config, true);
    m_recordingHotkeySlot = -1;
    m_hotkeyRecordHint.clear();
    BlurTextInput();
    FlushPendingTextCommit();
    m_draggingWindow = false;
    m_draggingScrollbar = false;
    if (GetCapture() == m_hwnd) ReleaseCapture();
    ShowWindow(m_hwnd, SW_HIDE);
    ReleaseSurfaces();
    // 注意：不再调用 m_gfx->TrimMemory() 逐出全进程 DXGI 显存表面，避免关闭设置后下一次打开启动台发生显存换入卡顿！
}

void SettingsWindow::ApplyTheme(const Theme& theme) {
    m_theme = theme;
    if (!m_visible || !m_hwnd || IsIconic(m_hwnd)) return;
    m_glass.ApplyTheme(theme, LiquidGlass::ContentTint(theme.dark));
    RecreateTextFormats();
    BuildLayout();
    RedrawContent();
}

void SettingsWindow::SyncConfig(const DockConfig& config) {
    const bool preserveActiveInput =
        m_textInputDirty && m_focusedInputId != 0 &&
        (m_focusedInputId == kCtrlInputAiEndpoint || m_focusedInputId == kCtrlInputAiApiKey ||
         m_focusedInputId == kCtrlInputAiTotal || m_focusedInputId == kCtrlInputAiUsed ||
         m_focusedInputId == kCtrlInputIPhoneName || m_focusedInputId == kCtrlInputAndroidAddr ||
         m_focusedInputId == kCtrlInputHarmonyAddr || m_focusedInputId == kCtrlInputMenuBarCustomColor ||
         m_focusedInputId == kCtrlInputMbClockCustomFmt);
    std::wstring savedInputVal;
    const int savedAiIdx = m_selectedAiIdx;
    if (preserveActiveInput) {
        savedInputVal = GetTextInputValue(m_focusedInputId);
    }

    m_config = config;
    if (m_config.aiProviders.empty()) {
        m_config.aiProviders = DockConfig::DefaultAiProviders();
    }
    m_selectedAiIdx = std::clamp(m_selectedAiIdx, 0, static_cast<int>(m_config.aiProviders.size()) - 1);
    m_selectedEmailIdx = std::clamp(m_selectedEmailIdx, 0, static_cast<int>(m_config.emailAccounts.size()));

    if (preserveActiveInput) {
        switch (m_focusedInputId) {
            case kCtrlInputAiEndpoint:
                if (savedAiIdx >= 0 && static_cast<size_t>(savedAiIdx) < m_config.aiProviders.size()) {
                    m_config.aiProviders[savedAiIdx].endpoint = savedInputVal;
                }
                break;
            case kCtrlInputAiApiKey:
                if (savedAiIdx >= 0 && static_cast<size_t>(savedAiIdx) < m_config.aiProviders.size()) {
                    m_config.aiProviders[savedAiIdx].apiKey = savedInputVal;
                    m_config.aiProviders[savedAiIdx].apiKeyRawDpapi.clear();
                }
                break;
            case kCtrlInputAiTotal:
                if (savedAiIdx >= 0 && static_cast<size_t>(savedAiIdx) < m_config.aiProviders.size()) {
                    m_config.aiProviders[savedAiIdx].totalQuota =
                        std::clamp(_wtof(savedInputVal.c_str()), 0.0, 10000000.0);
                }
                break;
            case kCtrlInputAiUsed:
                if (savedAiIdx >= 0 && static_cast<size_t>(savedAiIdx) < m_config.aiProviders.size()) {
                    m_config.aiProviders[savedAiIdx].usedQuota =
                        std::clamp(_wtof(savedInputVal.c_str()), 0.0, 10000000.0);
                }
                break;
            case kCtrlInputIPhoneName:
                m_config.iphoneMirrorName = savedInputVal;
                break;
            case kCtrlInputAndroidAddr:
                m_config.androidWirelessAddr = savedInputVal;
                break;
            case kCtrlInputHarmonyAddr:
                m_config.harmonyWirelessAddr = savedInputVal;
                break;
            case kCtrlInputMenuBarCustomColor:
                m_config.menuBarCustomTextColor = savedInputVal;
                break;
            case kCtrlInputMbClockCustomFmt:
                m_config.menuBarClockCustomFormat = savedInputVal;
                break;
            default:
                break;
        }
    }

    const bool editingAiQuotaDraft =
        (m_focusedInputId == kCtrlInputAiTotal || m_focusedInputId == kCtrlInputAiUsed);
    if (!editingAiQuotaDraft) {
        LoadAiQuotaDrafts();
    }
    const bool editingEmailDraft =
        (m_focusedInputId == kCtrlInputEmailAddr || m_focusedInputId == kCtrlInputEmailHost ||
         m_focusedInputId == kCtrlInputEmailAuth);
    if (!editingEmailDraft) {
        LoadEmailDraftFromSelection();
    }
    if (m_focusedInputId != kCtrlInputWeatherCity) {
        m_weatherCityDraft = m_config.weatherCity;
    }

    if (m_visible && m_hwnd && !IsIconic(m_hwnd)) {
        BuildLayout();
        RedrawContent();
    }
}

void SettingsWindow::RefreshDynamicPanels() {
    if (m_visible && !IsIconic(m_hwnd)) {
        BuildLayout();
        RedrawContent();
    }
}

void SettingsWindow::PollInstallerStatus() {
    if (!m_visible || !m_hwnd || m_activeTab != 7 || !m_awaitingInstallerStatus ||
        !m_updateChecker || IsIconic(m_hwnd)) return;
    const auto now = GetTickCount64();
    if (m_lastInstallerStatusPoll && now - m_lastInstallerStatusPoll < 500) return;
    m_lastInstallerStatusPoll = now;
    if (!m_updateChecker->Status().waitingForInstaller) RefreshDynamicPanels();
}

float SettingsWindow::GetSliderValue(int id) const {
    switch (id) {
        case kCtrlIconSize: return m_config.iconSize;
        case kCtrlBottomMargin: return m_config.bottomMargin;
        case kCtrlMagnification: return m_config.magnification;
        case kCtrlCornerRadius: return m_config.cornerRadius;
        case kCtrlBlurRadius: return m_config.blurRadius;
        case kCtrlGlassOpacity: return m_config.glassOpacity;
        case kCtrlStageMaxGroups: return static_cast<float>(m_config.stageManagerMaxGroups);
        case kCtrlMenuBarOpacity: return m_config.menuBarOpacity;
        case kCtrlMenuBarScale: return m_config.menuBarScale;
        case kCtrlGenieDuration: return m_config.genieDurationSec;
        case kCtrlAiWarnPct: return m_config.aiLowQuotaWarnPct;
        case kCtrlLaunchpadOpacity: return m_config.launchpadGlassOpacity;
        case kCtrlLaunchpadBlur: return m_config.launchpadBlurRadius;
        case kCtrlWidgetOpacity: return m_config.widgetOpacity;
        case kCtrlMenuBarBlur: return m_config.menuBarBlurRadius;
        case kCtrlMenuBarBorderOpacity: return m_config.menuBarBorderOpacity;
        default: return 0.0f;
    }
}

void SettingsWindow::SetSliderValue(int id, float value, bool persist) {
    switch (id) {
        case kCtrlIconSize: m_config.iconSize = value; break;
        case kCtrlBottomMargin: m_config.bottomMargin = value; break;
        case kCtrlMagnification: m_config.magnification = value; break;
        case kCtrlCornerRadius: m_config.cornerRadius = value; break;
        case kCtrlBlurRadius: m_config.blurRadius = value; break;
        case kCtrlGlassOpacity: m_config.glassOpacity = value; break;
        case kCtrlStageMaxGroups: m_config.stageManagerMaxGroups = static_cast<int>(std::lround(value)); break;
        case kCtrlMenuBarOpacity:
            m_config.menuBarOpacity = value;
            // 拖动毛玻璃浓度滑块（包括拉到 0% 透明）时一律自动切换到 glass 模式，避免停留在 adaptive 被暗色窗口采样覆写成纯黑条
            if (m_config.menuBarStyle != L"glass") {
                m_config.menuBarStyle = L"glass";
            }
            break;
        case kCtrlMenuBarScale: m_config.menuBarScale = mathx::Clamp(value, 0.80f, 1.45f); break;
        case kCtrlGenieDuration: m_config.genieDurationSec = mathx::Clamp(value, 0.20f, 1.20f); break;
        case kCtrlAiWarnPct: m_config.aiLowQuotaWarnPct = value; break;
        case kCtrlLaunchpadOpacity:
            m_config.launchpadGlassOpacity = value;
            if (m_config.launchpadGlassStyle == L"zero_pure" && value > 0.005f) {
                m_config.launchpadGlassStyle = L"ios26_clear";
            }
            break;
        case kCtrlLaunchpadBlur: m_config.launchpadBlurRadius = value; break;
        case kCtrlWidgetOpacity:
            m_config.widgetOpacity = mathx::Clamp(value, 0.0f, 0.85f);
            if (m_config.widgetTransparent && m_config.widgetOpacity >= 0.02f) {
                m_config.widgetTransparent = false;
            }
            break;
        case kCtrlMenuBarBlur:
            m_config.menuBarBlurRadius = mathx::Clamp(value, 0.0f, 48.0f);
            break;
        case kCtrlMenuBarBorderOpacity:
            m_config.menuBarBorderOpacity = mathx::Clamp(value, 0.0f, 1.0f);
            break;
        default: return;
    }
    if (m_callbacks.onConfigChanged) m_callbacks.onConfigChanged(m_config, persist);
}

std::wstring SettingsWindow::FormatSliderValue(int id, float value) const {
    wchar_t buf[32]{};
    switch (id) {
        case kCtrlIconSize:
        case kCtrlBottomMargin:
        case kCtrlCornerRadius:
        case kCtrlBlurRadius:
        case kCtrlLaunchpadBlur:
        case kCtrlMenuBarBlur:
            swprintf_s(buf, L"%.0f px", value);
            break;
        case kCtrlMagnification:
            swprintf_s(buf, L"%.2fx", value);
            break;
        case kCtrlMenuBarScale:
            swprintf_s(buf, L"%.0f%%", value * 100.0f);
            break;
        case kCtrlGlassOpacity:
        case kCtrlMenuBarOpacity:
        case kCtrlMenuBarBorderOpacity:
        case kCtrlLaunchpadOpacity:
        case kCtrlWidgetOpacity:
            swprintf_s(buf, L"%.0f%%", value * 100.0f);
            break;
        case kCtrlStageMaxGroups:
            swprintf_s(buf, L"%.0f grupos", value);
            break;
        case kCtrlGenieDuration:
            swprintf_s(buf, L"%.2f s", value);
            break;
        case kCtrlAiWarnPct:
            swprintf_s(buf, L"%.0f%%", value);
            break;
        default:
            break;
    }
    return buf;
}

std::wstring SettingsWindow::GetTextInputValue(int id) const {
    const bool hasAi = !m_config.aiProviders.empty() &&
                       static_cast<size_t>(m_selectedAiIdx) < m_config.aiProviders.size();
    switch (id) {
        case kCtrlInputAiEndpoint: return hasAi ? m_config.aiProviders[m_selectedAiIdx].endpoint : L"";
        case kCtrlInputAiApiKey: return hasAi ? m_config.aiProviders[m_selectedAiIdx].apiKey : L"";
        case kCtrlInputAiTotal:
            return m_draftAiTotal;
        case kCtrlInputAiUsed:
            return m_draftAiUsed;
        case kCtrlInputEmailAddr: return m_draftEmailAddr;
        case kCtrlInputEmailHost: return m_draftEmailHost;
        case kCtrlInputEmailAuth: return m_draftEmailAuth;
        case kCtrlInputIPhoneName: return m_config.iphoneMirrorName;
        case kCtrlInputAndroidAddr: return m_config.androidWirelessAddr;
        case kCtrlInputHarmonyAddr: return m_config.harmonyWirelessAddr;
        case kCtrlInputBugTitle: return m_bugTitleDraft;
        case kCtrlInputBugDesc: return m_bugDescDraft;
        case kCtrlInputBugContact: return m_bugContactDraft;
        case kCtrlInputAdminKey: return m_adminKeyDraft;
        case kCtrlInputMuteApp: return m_muteAppDraft;
        case kCtrlInputSettingsSearch: return m_settingsSearchDraft;
        case kCtrlInputWeatherCity: return m_weatherCityDraft;
        case kCtrlInputMenuBarCustomColor: return m_config.menuBarCustomTextColor;
        case kCtrlInputMbClockCustomFmt: return m_config.menuBarClockCustomFormat;
        default: return L"";
    }
}

void SettingsWindow::SetTextInputValue(int id, const std::wstring& val, bool persist) {
    if (m_config.aiProviders.empty()) m_config.aiProviders = DockConfig::DefaultAiProviders();
    const size_t aiIdx = std::min(static_cast<size_t>(m_selectedAiIdx), m_config.aiProviders.size() - 1);

    switch (id) {
        case kCtrlInputAiEndpoint: m_config.aiProviders[aiIdx].endpoint = val; break;
        case kCtrlInputAiApiKey:
            m_config.aiProviders[aiIdx].apiKey = val;
            m_config.aiProviders[aiIdx].apiKeyRawDpapi.clear();
            break;
        case kCtrlInputAiTotal:
            m_draftAiTotal = val;
            m_config.aiProviders[aiIdx].totalQuota = std::clamp(_wtof(val.c_str()), 0.0, 10000000.0);
            break;
        case kCtrlInputAiUsed:
            m_draftAiUsed = val;
            m_config.aiProviders[aiIdx].usedQuota = std::clamp(_wtof(val.c_str()), 0.0, 10000000.0);
            break;
        case kCtrlInputEmailAddr:
            m_draftEmailAddr = val;
            return;  // 仅修改草稿，必须点击「确认绑定」通过二次确认后才正式保存与联网！
        case kCtrlInputEmailHost:
            m_draftEmailHost = val;
            return;
        case kCtrlInputEmailAuth:
            m_draftEmailAuth = val;
            return;
        case kCtrlInputBugTitle:
            m_bugTitleDraft = val;
            return;
        case kCtrlInputBugDesc:
            m_bugDescDraft = val;
            return;
        case kCtrlInputBugContact:
            m_bugContactDraft = val;
            return;
        case kCtrlInputAdminKey:
            m_adminKeyDraft = val;
            return;
        case kCtrlInputMuteApp:
            m_muteAppDraft = val;
            return;
        case kCtrlInputSettingsSearch:
            if (m_settingsSearchDraft.empty() && !val.empty()) m_beforeSearchScroll=m_scrollDip;
            m_settingsSearchDraft = val;
            m_searchSelection=0;
            m_scrollDip = val.empty()?m_beforeSearchScroll:0.f;
            BuildLayout();
            return;
        case kCtrlInputWeatherCity:
            m_weatherCityDraft = val;
            m_weatherSearchHint.clear();
            BuildLayout();
            return;
        case kCtrlInputIPhoneName: m_config.iphoneMirrorName = val; break;
        case kCtrlInputAndroidAddr: m_config.androidWirelessAddr = val; break;
        case kCtrlInputHarmonyAddr: m_config.harmonyWirelessAddr = val; break;
        case kCtrlInputMenuBarCustomColor: m_config.menuBarCustomTextColor = Str::Trim(val); break;
        case kCtrlInputMbClockCustomFmt:
            m_config.menuBarClockCustomFormat = menu_clock::SanitizeCustomClockFormat(val);
            BuildLayout();
            break;
        default: return;
    }
    if (persist) {
        if (m_hwnd) KillTimer(m_hwnd, kTimerTextCommitDebounce);
        m_textInputDirty = false;
        if (m_callbacks.onConfigChanged) m_callbacks.onConfigChanged(m_config, true);
    } else {
        m_textInputDirty = true;
        ScheduleTextCommitDebounce();
    }
}

bool SettingsWindow::IsWidgetTypeActive(const std::wstring& type) const {
    for (const auto& w : m_config.widgets) {
        if (w.type == type && w.enabled) return true;
    }
    return false;
}

void SettingsWindow::ToggleWidgetType(const std::wstring& type) {
    bool found = false;
    for (auto& w : m_config.widgets) {
        if (w.type == type) {
            w.enabled = !w.enabled;
            found = true;
            if (w.enabled) m_config.desktopWidgetsEnabled = true;
            break;
        }
    }
    if (!found) {
        WidgetConfig nw;
        nw.id = type + L"_1";
        nw.type = type;
        const auto dim = widget_layout::DimensionsForType(type);
        float wkW = 1920.0f;
        float wkH = 1000.0f;
        if (m_hwnd) {
            HMONITOR mon = MonitorFromWindow(m_hwnd, MONITOR_DEFAULTTONEAREST);
            MONITORINFO mi{sizeof(mi)};
            if (mon && GetMonitorInfoW(mon, &mi)) {
                wkW = std::max(640.0f, static_cast<float>(mi.rcWork.right - mi.rcMonitor.left) / m_dpiScale);
                wkH = std::max(480.0f, static_cast<float>(mi.rcWork.bottom - mi.rcMonitor.top) / m_dpiScale);
            }
        }
        auto overlapsAny = [&](float cx, float cy) -> bool {
            for (const auto& ex : m_config.widgets) {
                if (!ex.enabled) continue;
                const auto ed = widget_layout::DimensionsForType(ex.type);
                const bool ovX = (cx < ex.x + ed.width + 12.0f) && (cx + dim.width + 12.0f > ex.x);
                const bool ovY = (cy < ex.y + ed.height + 12.0f) && (cy + dim.height + 12.0f > ex.y);
                if (ovX && ovY) return true;
            }
            return false;
        };
        float chosenX = 36.0f;
        float chosenY = 56.0f;
        bool placed = false;
        for (int col = 0; col < 5 && !placed; ++col) {
            const float cx = 36.0f + static_cast<float>(col) * (widget_layout::kStandardWidgetWidthDip + 16.0f);
            if (cx + dim.width + 16.0f > wkW) break;
            for (float cy = 56.0f; cy + dim.height + 16.0f <= wkH; cy += 48.0f) {
                if (!overlapsAny(cx, cy)) {
                    chosenX = cx;
                    chosenY = cy;
                    placed = true;
                    break;
                }
            }
        }
        if (!placed) {
            chosenX = 36.0f + static_cast<float>(m_config.widgets.size() % 3) * 296.0f;
            chosenY = 56.0f + static_cast<float>(m_config.widgets.size() / 3) * 172.0f;
        }
        nw.x = chosenX;
        nw.y = chosenY;
        nw.enabled = true;
        m_config.widgets.push_back(std::move(nw));
        m_config.desktopWidgetsEnabled = true;
    }
}

namespace {
const wchar_t* MenuBarItemKeyForCtrl(int id) {
    static constexpr struct {
        int ctrlId;
        const wchar_t* key;
    } kTable[] = {
        {kCtrlMbShowNetSpeed, L"net_speed"},
        {kCtrlMbShowExternalDrive, L"external_drive"},
        {kCtrlMbShowWifi, L"wifi"},
        {kCtrlMbShowBluetooth, L"bluetooth"},
        {kCtrlMbShowDisplay, L"display"},
        {kCtrlMbShowVolume, L"volume"},
        {kCtrlMbShowBattery, L"battery"},
        {kCtrlMbShowIme, L"ime"},
        {kCtrlMbShowSearch, L"search"},
        {kCtrlMbShowTrayQuick, L"tray_quick"},
        {kCtrlMbShowControlCenter, L"control_center"},
        {kCtrlMbShowClock, L"clock"},
    };
    for (const auto& e : kTable) {
        if (e.ctrlId == id) return e.key;
    }
    return nullptr;
}

bool IsMenuBarItemVisible(const DockConfig& cfg, const wchar_t* key) {
    if (!key) return false;
    for (const auto& k : cfg.menuBarHiddenItems) {
        if (_wcsicmp(k.c_str(), key) == 0) return false;
    }
    return true;
}

void ToggleMenuBarItemVisible(DockConfig& cfg, const wchar_t* key) {
    if (!key) return;
    auto& hidden = cfg.menuBarHiddenItems;
    bool removed = false;
    for (auto it = hidden.begin(); it != hidden.end();) {
        if (_wcsicmp(it->c_str(), key) == 0) {
            it = hidden.erase(it);
            removed = true;
        } else {
            ++it;
        }
    }
    if (!removed) {
        hidden.emplace_back(key);
    }
}
}  // namespace

bool SettingsWindow::GetToggleValue(int id) const {
    const bool hasAi = !m_config.aiProviders.empty() &&
                       static_cast<size_t>(m_selectedAiIdx) < m_config.aiProviders.size();
    switch (id) {
        case kCtrlSmartHide: return m_config.smartHide;
        case kCtrlHideFullscreen: return m_config.hideOnFullscreen;
        case kCtrlShowUnpinned: return m_config.showRunningUnpinned;
        case kCtrlShowDownloads: return m_config.showDownloadsStack;
        case kCtrlShowRecycle: return m_config.showRecycleBin;
        case kCtrlWindowPreview: return m_config.enableWindowPreview;
        case kCtrlMinimizeAnim: return m_config.enableMinimizeAnim;
        case kCtrlRestoreAnim: return m_config.enableRestoreAnim;
        case kCtrlMinimizeToAppIcon: return m_config.minimizeToAppIcon;
        case kCtrlBounce: return m_config.enableBounce;
        case kCtrlTooltip: return m_config.enableTooltip;
        case kCtrlUseMacIcons: return m_config.useMacSystemIcons;
        case kCtrlIconReflections: return m_config.enableIconReflections;
        case kCtrlDockReserveWorkArea: return m_config.dockReserveWorkArea;
        case kCtrlDockPerMonitorApps: return m_config.dockPerMonitorApps;
        case kCtrlStageEnabled: return m_config.stageManagerEnabled;
        case kCtrlStageAutoHide: return m_config.stageManagerAutoHide;
        case kCtrlReplaceAltTab: return m_config.replaceAltTabWithStage;
        case kCtrlIslandEnabled: return m_config.dynamicIslandEnabled;
        case kCtrlIslandAutoCollapse: return m_config.islandAutoCollapse;
        case kCtrlIslandAutoLineMode: return m_config.islandAutoLineMode;
        case kCtrlIslandWeChat: return m_config.islandWeChatAlert;
        case kCtrlAiProviderEnabled: return hasAi ? m_config.aiProviders[m_selectedAiIdx].enabled : false;
        case kCtrlEmailEnabled:
            return (static_cast<size_t>(m_selectedEmailIdx) < m_config.emailAccounts.size())
                       ? m_config.emailAccounts[m_selectedEmailIdx].enabled
                       : m_config.emailEnabled;
        case kCtrlAttentionBounce: return m_config.attentionBounce;
        case kCtrlRelocateThirdParty: return m_config.relocateThirdPartyPopups;
        case kCtrlSuppressNativeToast: return m_config.suppressNativeToast;
        case kCtrlMenuBarEnabled: return m_config.menuBarEnabled;
        case kCtrlMenuBarAutoHide: return m_config.menuBarAutoHide;
        case kCtrlMenuBarReserve: return m_config.menuBarReserveTop;
        case kCtrlMbClock24Hour: return m_config.menuBarClockUse24Hour;
        case kCtrlMbClockShowSeconds: return m_config.menuBarClockShowSeconds;
        case kCtrlNotifBanners: return m_config.showNotificationBanners;
        case kCtrlNotifDnd: return m_config.notificationDndEnabled;
        case kCtrlNotifQuietEnabled: return m_config.notificationQuietHoursEnabled;
        case kCtrlShowLaunchpad: return m_config.showLaunchpadIcon;
        case kCtrlShowDockMusic: return m_config.showDockMusic;
        case kCtrlMusicLyrics: return m_config.musicShowLyrics;
        case kCtrlMusicEq: return m_config.musicShowEqualizer;
        case kCtrlDockGlassEnabled: return m_config.dockGlassEnabled;
        case kCtrlAlwaysAutoHide: return m_config.alwaysAutoHide;
        case kCtrlShowDockIPhone: return m_config.showDockIPhoneMirror;
        case kCtrlShowDockTray: return m_config.showDockTray;
        case kCtrlShowDockClock: return m_config.showDockClock;
        case kCtrlShowDockPower: return m_config.showDockPower;
        case kCtrlIPhoneAutoCrop: return m_config.iphoneMirrorAutoCrop;
        case kCtrlIPhoneAutoFold: return m_config.iphoneMirrorAutoFold;
        case kCtrlLaunchpadDualPane: return m_config.launchpadDualPane;
        case kCtrlLaunchpadHideNames: return m_config.launchpadHideAppNames;
        case kCtrlDesktopBoxes: return m_config.desktopBoxesEnabled;
        case kCtrlUseAppleFont: return m_config.useAppleFont;
        case kCtrlSyncSysFont: return m_config.syncSystemAppleFont;
        case kCtrlAndroidScreenOff: return m_config.androidTurnScreenOff;
        case kCtrlAndroidTopmost: return m_config.androidStayOnTop;
        case kCtrlHarmonyScreenOff: return m_config.harmonyTurnScreenOff;
        case kCtrlHarmonyTopmost: return m_config.harmonyStayOnTop;
        case kCtrlAutoCheckUpdates: return m_config.autoCheckUpdates;
        case kCtrlWidgetsEnabled: return m_config.desktopWidgetsEnabled;
        case kCtrlWidgetTransparent: return m_config.widgetTransparent;
        case kCtrlWidgetClock: return IsWidgetTypeActive(L"clock");
        case kCtrlWidgetWeather: return IsWidgetTypeActive(L"weather");
        case kCtrlWidgetCalendar: return IsWidgetTypeActive(L"calendar");
        case kCtrlWidgetSysmon: return IsWidgetTypeActive(L"sysmon");
        case kCtrlWidgetNote: return IsWidgetTypeActive(L"note");
        case kCtrlWidgetBattery: return IsWidgetTypeActive(L"battery");
        case kCtrlWidgetMusic: return IsWidgetTypeActive(L"music");
        case kCtrlWidgetPomodoro: return IsWidgetTypeActive(L"pomodoro");
        case kCtrlWidgetAi: return IsWidgetTypeActive(L"ai");
        case kCtrlWidgetDocs: return IsWidgetTypeActive(L"docs");
        case kCtrlWidgetClipboard: return IsWidgetTypeActive(L"clipboard");
        case kCtrlWidgetAviation: return IsWidgetTypeActive(L"aviation");
        case kCtrlWpRotateCustom: return m_config.wallpaperRotateSelectionCustom;
        case kCtrlGameMode: return m_config.gameModeAutoDetect;
        case kCtrlHideOnMaximized: return m_config.hideOnMaximized;
        case kCtrlDockHideOnMaximized: return m_config.dockHideOnMaximized;
        case kCtrlGlobalHotkeys: return m_config.enableGlobalHotkeys;
        case kCtrlDoubleCtrlSearch: return m_config.enableDoubleCtrlSearch;
        case kCtrlWinDigitHotkeys: return m_config.enableWinDigitHotkeys;
        case kCtrlMouseSideSnap: return m_config.enableMouseSideSnap;
        case kCtrlSnapHotkeys: return m_config.enableSnapHotkeys;
        case kCtrlHotCorners: return m_config.enableHotCorners;
        case kCtrlAutoStart: return m_autoStart;
        default:
            if (const wchar_t* mbKey = MenuBarItemKeyForCtrl(id)) {
                return IsMenuBarItemVisible(m_config, mbKey);
            }
            return false;
    }
}

void SettingsWindow::ToggleItem(int id) {
    if (id == kCtrlAutoStart) {
        const bool next = !m_autoStart;
        const bool ok = AutoStart::SetEnabled(next);
        m_autoStart = AutoStart::IsEnabled(true);
        // Item 24：同步写入并持久化 config.json 的 launchAtLogin 字段，确保配置文件与系统自启项严格一致！
        m_config.launchAtLogin = m_autoStart;
        m_config.launchAtLoginConfigured = true;
        if (m_callbacks.onConfigChanged) {
            m_callbacks.onConfigChanged(m_config, true);
        }
        if (!ok || m_autoStart != next) {
            MessageBoxW(
                m_hwnd,
                next ? L"No se pudo activar el inicio con Windows. Verifica los permisos o el antivirus."
                     : L"No se pudo desactivar el inicio con Windows. Si se instaló como tarea elevada, acepta el aviso de UAC.",
                L"MacDock · Inicio con Windows", MB_OK | MB_ICONWARNING);
        }
        RedrawContent();
        return;
    }
    if (m_config.aiProviders.empty()) m_config.aiProviders = DockConfig::DefaultAiProviders();
    const size_t aiIdx = std::min(static_cast<size_t>(m_selectedAiIdx), m_config.aiProviders.size() - 1);

    switch (id) {
        case kCtrlSmartHide: m_config.smartHide = !m_config.smartHide; break;
        case kCtrlHideFullscreen: m_config.hideOnFullscreen = !m_config.hideOnFullscreen; break;
        case kCtrlShowUnpinned: m_config.showRunningUnpinned = !m_config.showRunningUnpinned; break;
        case kCtrlShowDownloads: m_config.showDownloadsStack = !m_config.showDownloadsStack; break;
        case kCtrlShowRecycle: m_config.showRecycleBin = !m_config.showRecycleBin; break;
        case kCtrlWindowPreview: m_config.enableWindowPreview = !m_config.enableWindowPreview; break;
        case kCtrlMinimizeAnim: m_config.enableMinimizeAnim = !m_config.enableMinimizeAnim; break;
        case kCtrlRestoreAnim: m_config.enableRestoreAnim = !m_config.enableRestoreAnim; break;
        case kCtrlMinimizeToAppIcon: m_config.minimizeToAppIcon = !m_config.minimizeToAppIcon; break;
        case kCtrlBounce: m_config.enableBounce = !m_config.enableBounce; break;
        case kCtrlTooltip: m_config.enableTooltip = !m_config.enableTooltip; break;
        case kCtrlUseMacIcons: m_config.useMacSystemIcons = !m_config.useMacSystemIcons; break;
        case kCtrlIconReflections: m_config.enableIconReflections = !m_config.enableIconReflections; break;
        case kCtrlDockReserveWorkArea: m_config.dockReserveWorkArea = !m_config.dockReserveWorkArea; break;
        case kCtrlDockPerMonitorApps: m_config.dockPerMonitorApps = !m_config.dockPerMonitorApps; break;
        case kCtrlStageEnabled: m_config.stageManagerEnabled = !m_config.stageManagerEnabled; break;
        case kCtrlStageAutoHide: m_config.stageManagerAutoHide = !m_config.stageManagerAutoHide; break;
        case kCtrlReplaceAltTab: {
            auto edit = m_config;
            edit.replaceAltTabWithStage = !edit.replaceAltTabWithStage;
            CommitHotkeyEdit(std::move(edit), {}, kCtrlStageShortcut);
            return;
        }
        case kCtrlIslandEnabled: m_config.dynamicIslandEnabled = !m_config.dynamicIslandEnabled; break;
        case kCtrlIslandAutoCollapse: m_config.islandAutoCollapse = !m_config.islandAutoCollapse; break;
        case kCtrlIslandAutoLineMode: m_config.islandAutoLineMode = !m_config.islandAutoLineMode; break;
        case kCtrlIslandWeChat: m_config.islandWeChatAlert = !m_config.islandWeChatAlert; break;
        case kCtrlAiProviderEnabled:
            m_config.aiProviders[aiIdx].enabled = !m_config.aiProviders[aiIdx].enabled;
            BuildLayout();
            break;
        case kCtrlEmailEnabled:
            if (static_cast<size_t>(m_selectedEmailIdx) < m_config.emailAccounts.size()) {
                m_config.emailAccounts[m_selectedEmailIdx].enabled =
                    !m_config.emailAccounts[m_selectedEmailIdx].enabled;
                bool anyEn = false;
                for (const auto& a : m_config.emailAccounts) {
                    if (a.enabled && a.confirmed) anyEn = true;
                }
                m_config.emailEnabled = anyEn;
                BuildLayout();
            }
            break;
        case kCtrlAttentionBounce: m_config.attentionBounce = !m_config.attentionBounce; break;
        case kCtrlRelocateThirdParty: m_config.relocateThirdPartyPopups = !m_config.relocateThirdPartyPopups; break;
        case kCtrlSuppressNativeToast: m_config.suppressNativeToast = !m_config.suppressNativeToast; break;
        case kCtrlMenuBarEnabled: m_config.menuBarEnabled = !m_config.menuBarEnabled; break;
        case kCtrlMenuBarAutoHide: m_config.menuBarAutoHide = !m_config.menuBarAutoHide; break;
        case kCtrlMenuBarReserve: m_config.menuBarReserveTop = !m_config.menuBarReserveTop; break;
        case kCtrlMbClock24Hour:
            m_config.menuBarClockUse24Hour = !m_config.menuBarClockUse24Hour;
            BuildLayout();
            break;
        case kCtrlMbClockShowSeconds:
            m_config.menuBarClockShowSeconds = !m_config.menuBarClockShowSeconds;
            BuildLayout();
            break;
        case kCtrlNotifBanners: m_config.showNotificationBanners = !m_config.showNotificationBanners; break;
        case kCtrlNotifDnd: m_config.notificationDndEnabled = !m_config.notificationDndEnabled; break;
        case kCtrlNotifQuietEnabled:
            m_config.notificationQuietHoursEnabled = !m_config.notificationQuietHoursEnabled;
            break;
        case kCtrlShowLaunchpad: m_config.showLaunchpadIcon = !m_config.showLaunchpadIcon; break;
        case kCtrlShowDockMusic: m_config.showDockMusic = !m_config.showDockMusic; break;
        case kCtrlMusicLyrics: m_config.musicShowLyrics = !m_config.musicShowLyrics; break;
        case kCtrlMusicEq: m_config.musicShowEqualizer = !m_config.musicShowEqualizer; break;
        case kCtrlDockGlassEnabled: m_config.dockGlassEnabled = !m_config.dockGlassEnabled; break;
        case kCtrlAlwaysAutoHide: m_config.alwaysAutoHide = !m_config.alwaysAutoHide; break;
        case kCtrlShowDockIPhone: m_config.showDockIPhoneMirror = !m_config.showDockIPhoneMirror; break;
        case kCtrlShowDockTray: m_config.showDockTray = !m_config.showDockTray; break;
        case kCtrlShowDockClock: m_config.showDockClock = !m_config.showDockClock; break;
        case kCtrlShowDockPower: m_config.showDockPower = !m_config.showDockPower; break;
        case kCtrlIPhoneAutoCrop: m_config.iphoneMirrorAutoCrop = !m_config.iphoneMirrorAutoCrop; break;
        case kCtrlIPhoneAutoFold: m_config.iphoneMirrorAutoFold = !m_config.iphoneMirrorAutoFold; break;
        case kCtrlLaunchpadDualPane: m_config.launchpadDualPane = !m_config.launchpadDualPane; break;
        case kCtrlLaunchpadHideNames: m_config.launchpadHideAppNames = !m_config.launchpadHideAppNames; break;
        case kCtrlDesktopBoxes: m_config.desktopBoxesEnabled = !m_config.desktopBoxesEnabled; break;
        case kCtrlUseAppleFont: m_config.useAppleFont = !m_config.useAppleFont; break;
        case kCtrlSyncSysFont:
            m_config.syncSystemAppleFont = !m_config.syncSystemAppleFont;
            if (m_config.syncSystemAppleFont) m_config.useAppleFont = true;
            break;
        case kCtrlAndroidScreenOff: m_config.androidTurnScreenOff = !m_config.androidTurnScreenOff; break;
        case kCtrlAndroidTopmost: m_config.androidStayOnTop = !m_config.androidStayOnTop; break;
        case kCtrlHarmonyScreenOff: m_config.harmonyTurnScreenOff = !m_config.harmonyTurnScreenOff; break;
        case kCtrlHarmonyTopmost: m_config.harmonyStayOnTop = !m_config.harmonyStayOnTop; break;
        case kCtrlAutoCheckUpdates: m_config.autoCheckUpdates = !m_config.autoCheckUpdates; break;
        case kCtrlWidgetsEnabled: m_config.desktopWidgetsEnabled = !m_config.desktopWidgetsEnabled; break;
        case kCtrlWidgetTransparent:
            m_config.widgetTransparent = !m_config.widgetTransparent;
            if (!m_config.widgetTransparent && m_config.widgetOpacity < 0.02f) {
                m_config.widgetOpacity = 0.36f;
            }
            break;
        case kCtrlWidgetClock: ToggleWidgetType(L"clock"); break;
        case kCtrlWidgetWeather: ToggleWidgetType(L"weather"); break;
        case kCtrlWidgetCalendar: ToggleWidgetType(L"calendar"); break;
        case kCtrlWidgetSysmon: ToggleWidgetType(L"sysmon"); break;
        case kCtrlWidgetNote: ToggleWidgetType(L"note"); break;
        case kCtrlWidgetBattery: ToggleWidgetType(L"battery"); break;
        case kCtrlWidgetMusic: ToggleWidgetType(L"music"); break;
        case kCtrlWidgetPomodoro: ToggleWidgetType(L"pomodoro"); break;
        case kCtrlWidgetAi: ToggleWidgetType(L"ai"); break;
        case kCtrlWidgetDocs: ToggleWidgetType(L"docs"); break;
        case kCtrlWidgetClipboard: ToggleWidgetType(L"clipboard"); break;
        case kCtrlWidgetAviation: ToggleWidgetType(L"aviation"); break;
        case kCtrlWpRotateCustom:
            m_config.wallpaperRotateSelectionCustom = !m_config.wallpaperRotateSelectionCustom;
            BuildLayout();
            break;
        case kCtrlGameMode: m_config.gameModeAutoDetect = !m_config.gameModeAutoDetect; break;
        case kCtrlHideOnMaximized:
            m_config.hideOnMaximized = !m_config.hideOnMaximized;
            if (m_config.hideOnMaximized) m_config.dockHideOnMaximized = false;
            break;
        case kCtrlDockHideOnMaximized:
            m_config.dockHideOnMaximized = !m_config.dockHideOnMaximized;
            if (m_config.dockHideOnMaximized) m_config.hideOnMaximized = false;
            break;
        case kCtrlGlobalHotkeys:
        case kCtrlDoubleCtrlSearch:
        case kCtrlWinDigitHotkeys:
        case kCtrlMouseSideSnap:
        case kCtrlSnapHotkeys: {
            auto edit = m_config;
            if (id == kCtrlGlobalHotkeys) edit.enableGlobalHotkeys = !edit.enableGlobalHotkeys;
            if (id == kCtrlDoubleCtrlSearch) edit.enableDoubleCtrlSearch = !edit.enableDoubleCtrlSearch;
            if (id == kCtrlWinDigitHotkeys) edit.enableWinDigitHotkeys = !edit.enableWinDigitHotkeys;
            if (id == kCtrlMouseSideSnap) edit.enableMouseSideSnap = !edit.enableMouseSideSnap;
            if (id == kCtrlSnapHotkeys) edit.enableSnapHotkeys = !edit.enableSnapHotkeys;
            CommitHotkeyEdit(std::move(edit), {}, id == kCtrlDoubleCtrlSearch ? 7 : -1);
            return;
        }
        case kCtrlHotCorners: m_config.enableHotCorners = !m_config.enableHotCorners; break;
        default:
            if (const wchar_t* mbKey = MenuBarItemKeyForCtrl(id)) {
                ToggleMenuBarItemVisible(m_config, mbKey);
                break;
            }
            return;
    }
    if (m_callbacks.onConfigChanged) m_callbacks.onConfigChanged(m_config, true);
    RedrawContent();
}

int SettingsWindow::GetSegmentSelected(int id) const {
    if (id==kCtrlLooks) return dock_looks::Selected(m_config);
    if (id == kCtrlBugCategory) return std::clamp(m_bugCategoryIdx, 0, 3);
    if (id == kCtrlMenuBarPosition) {
        if (m_config.menuBarPosition == L"left") return 1;
        if (m_config.menuBarPosition == L"right") return 2;
        return 0;
    }
    if (id == kCtrlDockTheme) {
        if (m_config.dockTheme == L"lume_liquid") return 1;
        if (m_config.dockTheme == L"obsidian_noir") return 2;
        if (m_config.dockTheme == L"pearl_frost") return 3;
        if (m_config.dockTheme == L"aurora_neon") return 4;
        if (m_config.dockTheme == L"minimal_float") return 5;
        return 0;
    }
    if (id == kCtrlIndicatorStyle) {
        if (m_config.indicatorStyle == L"pill") return 1;
        if (m_config.indicatorStyle == L"none") return 2;
        return 0;
    }
    if (id == kCtrlIslandStyle) return (m_config.islandStyle == L"notch") ? 1 : 0;
    if (id == kCtrlLaunchpadMode) return m_config.launchpadWindowed ? 1 : 0;
    if (id == kCtrlLaunchpadGlassStyle) {
        if (m_config.launchpadGlassStyle == L"zero_pure") return 1;
        if (m_config.launchpadGlassStyle == L"aurora_prism") return 2;
        if (m_config.launchpadGlassStyle == L"frosted_silk") return 3;
        if (m_config.launchpadGlassStyle == L"sync_dock") return 4;
        return 0;
    }
    if (id == kCtrlDockPosition) {
        if (m_config.dockPosition == L"left") return 1;
        if (m_config.dockPosition == L"right") return 2;
        if (m_config.dockPosition == L"top") return 3;
        return 0;
    }
    if (id == kCtrlDockMonitorMode) {
        if (m_config.dockMonitorMode == L"secondary") return 1;
        if (m_config.dockMonitorMode == L"all") return 2;
        return 0;
    }
    if (id == kCtrlTaskbarMode) {
        if (m_config.taskbarMode == L"appbar") return 1;
        if (m_config.taskbarMode == L"hide") return 2;
        return 0;
    }
    if (id == kCtrlDockHidePreset) {
        if (m_config.alwaysAutoHide) return 1;
        if (m_config.smartHide) return 2;
        if (m_config.dockHideOnMaximized || m_config.hideOnMaximized) return 3;
        return 0;
    }
    if (id == kCtrlStageShortcut) {
        if (m_config.stageSwitcherHotkey == L"ctrl+alt+tab") return 1;
        if (m_config.stageSwitcherHotkey == L"alt+q") return 2;
        if (m_config.stageSwitcherHotkey == L"ctrl+alt+s") return 3;
        return 0;
    }
    if (id == kCtrlWeatherCity) {
        if (m_config.weatherCity.empty()) return 0;
        if (_wcsicmp(m_config.weatherCity.c_str(), L"Cali") == 0) return 1;
        if (_wcsicmp(m_config.weatherCity.c_str(), L"Bogotá") == 0 ||
            _wcsicmp(m_config.weatherCity.c_str(), L"Bogota") == 0) return 2;
        if (_wcsicmp(m_config.weatherCity.c_str(), L"Medellín") == 0 ||
            _wcsicmp(m_config.weatherCity.c_str(), L"Medellin") == 0) return 3;
        if (_wcsicmp(m_config.weatherCity.c_str(), L"Madrid") == 0) return 4;
        return -1;
    }
    if (id == kCtrlWallpaperMode) {
        if (m_config.wallpaperMode == L"fixed") return 1;
        if (m_config.wallpaperMode == L"rotate") return 2;
        return 0;
    }
    if (id == kCtrlWallpaperInterval) {
        if (m_config.wallpaperRotateMinutes <= 5) return 0;
        if (m_config.wallpaperRotateMinutes <= 15) return 1;
        if (m_config.wallpaperRotateMinutes <= 30) return 2;
        if (m_config.wallpaperRotateMinutes <= 60) return 3;
        if (m_config.wallpaperRotateMinutes <= 180) return 4;
        return 5;
    }
    if (id == kCtrlDockTintStyle) {
        if (m_config.dockTintStyle == L"frost_white") return 1;
        if (m_config.dockTintStyle == L"ocean_cyan") return 2;
        if (m_config.dockTintStyle == L"rose_quartz") return 3;
        if (m_config.dockTintStyle == L"obsidian_dark") return 4;
        if (m_config.dockTintStyle == L"auto") return 5;
        return 0;
    }
    if (id == kCtrlMusicSkin) {
        if (m_config.musicSkin == L"obsidian") return 1;
        if (m_config.musicSkin == L"album_tint") return 2;
        if (m_config.musicSkin == L"aurora") return 3;
        if (m_config.musicSkin == L"minimal_icon") return 4;
        return 0;
    }
    if (id == kCtrlMusicAccent) {
        if (m_config.musicAccent == L"emerald") return 1;
        if (m_config.musicAccent == L"pink") return 2;
        if (m_config.musicAccent == L"gold") return 3;
        if (m_config.musicAccent == L"white") return 4;
        return 0;
    }
    if (id == kCtrlMusicSize) {
        if (m_config.musicSizeMode == L"compact") return 0;
        if (m_config.musicSizeMode == L"wide") return 2;
        return 1;
    }
    if (id == kCtrlEmailAccountSel) return m_selectedEmailIdx;
    if (id == kCtrlAiProviderSel) return m_selectedAiIdx;
    if (id == kCtrlAiUnitSel) {
        if (!m_config.aiProviders.empty() && static_cast<size_t>(m_selectedAiIdx) < m_config.aiProviders.size()) {
            const auto& u = m_config.aiProviders[m_selectedAiIdx].unit;
            if (u == L"$") return 1;
            if (u == L"M Tok") return 2;
        }
        return 0;
    }
    if (id == kCtrlIPhoneMode) {
        if (m_config.iphoneMirrorMode == L"balanced") return 1;
        if (m_config.iphoneMirrorMode == L"performance") return 2;
        return 0;
    }
    if (id == kCtrlMenuBarStyle) {
        if (m_config.menuBarStyle == L"transparent") return 1;
        if (m_config.menuBarStyle == L"glass") return 2;
        return 0;
    }
    if (id == kCtrlMenuBarTextColorMode) {
        if (m_config.menuBarTextColorMode == L"dark") return 1;
        if (m_config.menuBarTextColorMode == L"light") return 2;
        if (m_config.menuBarTextColorMode == L"custom") return 3;
        return 0;
    }
    if (id == kCtrlWidgetSizePreset) {
        int smallCnt = 0, medCnt = 0, largeCnt = 0;
        for (const auto& w : m_config.widgets) {
            if (!w.enabled) continue;
            const std::wstring sz = widget_layout::NormalizeWidgetSize(w.size);
            if (sz == L"small") ++smallCnt;
            else if (sz == L"large") ++largeCnt;
            else ++medCnt;
        }
        if (smallCnt > 0 && medCnt == 0 && largeCnt == 0) return 0;
        if (largeCnt > 0 && smallCnt == 0 && medCnt == 0) return 2;
        if (medCnt > 0 && smallCnt == 0 && largeCnt == 0) return 1;
        return -1;
    }
    if (id == kCtrlPhoneMirrorTab) {
        if (m_config.phoneMirrorTab == L"android") return 1;
        if (m_config.phoneMirrorTab == L"harmony") return 2;
        return 0;
    }
    if (id == kCtrlAndroidMode) {
        if (m_config.androidMirrorMode == L"balanced") return 1;
        if (m_config.androidMirrorMode == L"performance") return 2;
        return 0;
    }
    if (id == kCtrlAndroidKeyboardMode) {
        return (m_config.androidKeyboardMode == L"sdk") ? 1 : 0;
    }
    if (id == kCtrlMbClockDateStyle) {
        if (m_config.menuBarClockDateStyle == L"ymd_cn") return 1;
        if (m_config.menuBarClockDateStyle == L"iso") return 2;
        if (m_config.menuBarClockDateStyle == L"slash") return 3;
        if (m_config.menuBarClockDateStyle == L"none") return 4;
        return 0;
    }
    if (id == kCtrlMbClockWeekdayStyle) {
        if (m_config.menuBarClockWeekdayStyle == L"xingqi") return 1;
        if (m_config.menuBarClockWeekdayStyle == L"en_short") return 2;
        if (m_config.menuBarClockWeekdayStyle == L"none") return 3;
        return 0;
    }
    if (id == kCtrlMbClockAmPmStyle) {
        if (m_config.menuBarClockAmPmStyle == L"cn_period") return 1;
        if (m_config.menuBarClockAmPmStyle == L"en") return 2;
        if (m_config.menuBarClockAmPmStyle == L"none") return 3;
        return 0;
    }
    if (id == kCtrlHarmonyMode) {
        if (m_config.harmonyMirrorMode == L"balanced") return 1;
        if (m_config.harmonyMirrorMode == L"performance") return 2;
        return 0;
    }
    if (id == kCtrlNotifQuietPreset) {
        if (m_config.notificationQuietStartMin == 22 * 60 && m_config.notificationQuietEndMin == 8 * 60) return 0;
        if (m_config.notificationQuietStartMin == 23 * 60 && m_config.notificationQuietEndMin == 7 * 60 + 30) return 1;
        if (m_config.notificationQuietStartMin == 12 * 60 && m_config.notificationQuietEndMin == 14 * 60) return 2;
        if (m_config.notificationQuietStartMin == 0 && m_config.notificationQuietEndMin == 7 * 60) return 3;
        return -1;
    }
    return 0;
}

void SettingsWindow::SelectSegment(int id, int segIndex) {
    if (id==kCtrlLooks) {
        if (m_lookHistory.Select(m_config,segIndex)) {
            if (m_callbacks.onConfigChanged) m_callbacks.onConfigChanged(m_config,true);
            BuildLayout();
            RedrawContent();
        }
        return;
    }
    if (id == kCtrlBugCategory) {
        m_bugCategoryIdx = std::clamp(segIndex, 0, 3);
        RedrawContent();
        return;
    }
    if (id == kCtrlMenuBarPosition) {
        static const wchar_t* kPos[] = {L"top", L"left", L"right"};
        m_config.menuBarPosition = kPos[std::clamp(segIndex, 0, 2)];
        if (m_callbacks.onConfigChanged) m_callbacks.onConfigChanged(m_config, true);
        RedrawContent();
        return;
    }
    if (id == kCtrlDockHidePreset) {
        const int idx = std::clamp(segIndex, 0, 3);
        // Both scopes light up the same segment. Re-selecting a highlighted
        // Maximize must not silently drop Finder from the user's choice.
        const bool keepBoth = idx == 3 && !m_config.alwaysAutoHide && !m_config.smartHide &&
                              m_config.hideOnMaximized && !m_config.dockHideOnMaximized;
        m_config.alwaysAutoHide = (idx == 1);
        m_config.smartHide = (idx == 2);
        m_config.dockHideOnMaximized = (idx == 3) && !keepBoth;
        m_config.hideOnMaximized = keepBoth;
        if (idx == 0) {
            m_config.dockReserveWorkArea = true;
        }
        if (m_callbacks.onConfigChanged) m_callbacks.onConfigChanged(m_config, true);
        RedrawContent();
        return;
    }
    if (id == kCtrlAiProviderSel) {
        m_selectedAiIdx = std::clamp(segIndex, 0, std::max(0, static_cast<int>(m_config.aiProviders.size()) - 1));
        BlurTextInput();
        LoadAiQuotaDrafts();
        RedrawContent();
        return;
    }
    if (id == kCtrlEmailAccountSel) {
        m_selectedEmailIdx = std::clamp(segIndex, 0, static_cast<int>(m_config.emailAccounts.size()));
        BlurTextInput();
        LoadEmailDraftFromSelection();
        BuildLayout();
        RedrawContent();
        return;
    }
    if (id == kCtrlDockTintStyle) {
        static const wchar_t* kTints[] = {L"ice_crystal", L"frost_white", L"ocean_cyan",
                                          L"rose_quartz", L"obsidian_dark", L"auto"};
        m_config.dockTintStyle = kTints[std::clamp(segIndex, 0, 5)];
        // 若此前选了「无底托悬浮」，切换色调时自动恢复为「冰晶玻璃」让色调立刻可见
        if (m_config.dockTheme == L"minimal_float") {
            m_config.dockTheme = L"sequoia_glass";
        }
    } else if (id == kCtrlMusicSkin) {
        static const wchar_t* kSkins[] = {L"frosted_glass", L"obsidian", L"album_tint", L"aurora",
                                          L"minimal_icon"};
        m_config.musicSkin = kSkins[std::clamp(segIndex, 0, 4)];
    } else if (id == kCtrlMusicAccent) {
        static const wchar_t* kAcc[] = {L"cyan", L"emerald", L"pink", L"gold", L"white"};
        m_config.musicAccent = kAcc[std::clamp(segIndex, 0, 4)];
    } else if (id == kCtrlMusicSize) {
        static const wchar_t* kSz[] = {L"compact", L"standard", L"wide"};
        m_config.musicSizeMode = kSz[std::clamp(segIndex, 0, 2)];
    } else if (id == kCtrlDockTheme) {
        static const wchar_t* kThemes[] = {L"sequoia_glass", L"lume_liquid", L"obsidian_noir",
                                           L"pearl_frost", L"aurora_neon", L"minimal_float"};
        m_config.dockTheme = kThemes[std::clamp(segIndex, 0, 5)];
        // 程序坞样式与色调双向协同：纯液态玻璃确保开启实时毛玻璃，黑曜石/凝霜白自动匹配默认色调
        if (m_config.dockTheme == L"lume_liquid") {
            m_config.dockGlassEnabled = true;
        } else if (m_config.dockTheme == L"obsidian_noir" &&
                   (m_config.dockTintStyle == L"frost_white" || m_config.dockTintStyle == L"ice_crystal")) {
            m_config.dockTintStyle = L"obsidian_dark";
        } else if (m_config.dockTheme == L"pearl_frost" && m_config.dockTintStyle == L"obsidian_dark") {
            m_config.dockTintStyle = L"frost_white";
        }
        BuildLayout();
    } else if (id == kCtrlIndicatorStyle) {
        static const wchar_t* kInds[] = {L"dot", L"pill", L"none"};
        m_config.indicatorStyle = kInds[std::clamp(segIndex, 0, 2)];
    } else if (id == kCtrlIslandStyle) {
        m_config.islandStyle = (segIndex == 1) ? L"notch" : L"capsule";
    } else if (id == kCtrlLaunchpadMode) {
        m_config.launchpadWindowed = (segIndex == 1);
    } else if (id == kCtrlLaunchpadGlassStyle) {
        static const wchar_t* kStyles[] = {L"ios26_clear", L"zero_pure", L"aurora_prism", L"frosted_silk",
                                           L"sync_dock"};
        m_config.launchpadGlassStyle = kStyles[std::clamp(segIndex, 0, 4)];
        if (segIndex == 0) { m_config.launchpadGlassOpacity = 0.22f; m_config.launchpadBlurRadius = 18.0f; }
        else if (segIndex == 1) { m_config.launchpadGlassOpacity = 0.0f; m_config.launchpadBlurRadius = 6.0f; }
        else if (segIndex == 2) { m_config.launchpadGlassOpacity = 0.16f; m_config.launchpadBlurRadius = 20.0f; }
        else if (segIndex == 3) { m_config.launchpadGlassOpacity = 0.34f; m_config.launchpadBlurRadius = 30.0f; }
    } else if (id == kCtrlDockPosition) {
        m_config.dockPosition =
            (segIndex == 1) ? L"left" : (segIndex == 2 ? L"right" : (segIndex == 3 ? L"top" : L"bottom"));
    } else if (id == kCtrlDockMonitorMode) {
        static const wchar_t* kModes[] = {L"primary", L"secondary", L"all"};
        m_config.dockMonitorMode = kModes[std::clamp(segIndex, 0, 2)];
        m_config.followMouseMonitor = false;
    } else if (id == kCtrlTaskbarMode) {
        m_config.taskbarMode = (segIndex == 1) ? L"appbar" : (segIndex == 2 ? L"hide" : L"keep");
    } else if (id == kCtrlStageShortcut) {
        static const wchar_t* kKeys[] = {L"alt+tab", L"ctrl+alt+tab", L"alt+q", L"ctrl+alt+s"};
        auto edit = m_config;
        edit.stageSwitcherHotkey = kKeys[std::clamp(segIndex, 0, 3)];
        CommitHotkeyEdit(std::move(edit), {}, kCtrlStageShortcut);
        return;
    } else if (id == kCtrlWeatherCity) {
        static const wchar_t* kCities[] = {L"", L"Cali", L"Bogotá", L"Medellín", L"Madrid"};
        m_config.weatherCity = kCities[std::clamp(segIndex, 0, 4)];
        m_weatherCityDraft = m_config.weatherCity;
        m_weatherSearchHint =
            m_config.weatherCity.empty() ? L"Cambiado a ubicación automática. Actualizando el clima…"
                                         : (L"Ciudad cambiada a «" + m_config.weatherCity + L"». Actualizando…");
        BuildLayout();
    } else if (id == kCtrlWallpaperMode) {
        static const wchar_t* kWm[] = {L"off", L"fixed", L"rotate"};
        m_config.wallpaperMode = kWm[std::clamp(segIndex, 0, 2)];
    } else if (id == kCtrlWallpaperInterval) {
        static const int kMins[] = {5, 15, 30, 60, 180, 1440};
        m_config.wallpaperRotateMinutes = kMins[std::clamp(segIndex, 0, 5)];
    } else if (id == kCtrlAiUnitSel) {
        if (!m_config.aiProviders.empty() && static_cast<size_t>(m_selectedAiIdx) < m_config.aiProviders.size()) {
            static const wchar_t* kUnits[] = {L"¥", L"$", L"M Tok"};
            m_config.aiProviders[m_selectedAiIdx].unit = kUnits[std::clamp(segIndex, 0, 2)];
        }
    } else if (id == kCtrlIPhoneMode) {
        static const wchar_t* kIm[] = {L"quality", L"balanced", L"performance"};
        m_config.iphoneMirrorMode = kIm[std::clamp(segIndex, 0, 2)];
    } else if (id == kCtrlMenuBarStyle) {
        static const wchar_t* kMs[] = {L"adaptive", L"transparent", L"glass"};
        m_config.menuBarStyle = kMs[std::clamp(segIndex, 0, 2)];
    } else if (id == kCtrlMenuBarTextColorMode) {
        static const wchar_t* kTm[] = {L"auto", L"dark", L"light", L"custom"};
        m_config.menuBarTextColorMode = kTm[std::clamp(segIndex, 0, 3)];
        if (m_config.menuBarTextColorMode == L"custom" && m_config.menuBarCustomTextColor.empty()) {
            m_config.menuBarCustomTextColor = L"#1D1D1F";
        }
        BuildLayout();
    } else if (id == kCtrlWidgetSizePreset) {
        static const wchar_t* kWs[] = {L"small", L"medium", L"large"};
        const std::wstring targetSz = kWs[std::clamp(segIndex, 0, 2)];
        for (auto& w : m_config.widgets) {
            w.size = targetSz;
        }
    } else if (id == kCtrlPhoneMirrorTab) {
        m_config.phoneMirrorTab = (segIndex == 1) ? L"android" : (segIndex == 2 ? L"harmony" : L"iphone");
    } else if (id == kCtrlAndroidMode) {
        static const wchar_t* kAm[] = {L"quality", L"balanced", L"performance"};
        m_config.androidMirrorMode = kAm[std::clamp(segIndex, 0, 2)];
    } else if (id == kCtrlAndroidKeyboardMode) {
        m_config.androidKeyboardMode = (segIndex == 1) ? L"sdk" : L"uhid";
    } else if (id == kCtrlMbClockDateStyle) {
        static const wchar_t* kDates[] = {L"month_day_cn", L"ymd_cn", L"iso", L"slash", L"none"};
        m_config.menuBarClockDateStyle = kDates[std::clamp(segIndex, 0, 4)];
        BuildLayout();
    } else if (id == kCtrlMbClockWeekdayStyle) {
        static const wchar_t* kWeeks[] = {L"zhou", L"xingqi", L"en_short", L"none"};
        m_config.menuBarClockWeekdayStyle = kWeeks[std::clamp(segIndex, 0, 3)];
        BuildLayout();
    } else if (id == kCtrlMbClockAmPmStyle) {
        static const wchar_t* kAmPms[] = {L"cn", L"cn_period", L"en", L"none"};
        m_config.menuBarClockAmPmStyle = kAmPms[std::clamp(segIndex, 0, 3)];
        BuildLayout();
    } else if (id == kCtrlHarmonyMode) {
        static const wchar_t* kHm[] = {L"quality", L"balanced", L"performance"};
        m_config.harmonyMirrorMode = kHm[std::clamp(segIndex, 0, 2)];
    } else if (id == kCtrlNotifQuietPreset) {
        static constexpr int kStarts[4] = {22 * 60, 23 * 60, 12 * 60, 0};
        static constexpr int kEnds[4] = {8 * 60, 7 * 60 + 30, 14 * 60, 7 * 60};
        const int idx = std::clamp(segIndex, 0, 3);
        m_config.notificationQuietStartMin = kStarts[idx];
        m_config.notificationQuietEndMin = kEnds[idx];
        m_config.notificationQuietHoursEnabled = true;
        if (m_callbacks.onConfigChanged) m_callbacks.onConfigChanged(m_config, true);
        BuildLayout();
        RedrawContent();
        return;
    } else {
        return;
    }
    if (m_callbacks.onConfigChanged) m_callbacks.onConfigChanged(m_config, true);
    if (id == kCtrlWeatherCity && m_callbacks.onRefreshWeather) m_callbacks.onRefreshWeather();
    RedrawContent();
}

std::wstring* SettingsWindow::HotkeyFieldForSlot(DockConfig& config, int slot) {
    switch (slot) {
        case 0: return &config.launchpadHotkey;
        case 1: return &config.spotlightHotkey;
        case 2: return &config.missionControlHotkey;
        case 3: return &config.stageManagerHotkey;
        case 4: return &config.controlCenterHotkey;
        case 5: return &config.notificationCenterHotkey;
        case 6: return &config.toggleTaskbarHotkey;
        case 7: return &config.quickSearchHotkey;
        default: return nullptr;
    }
}

void SettingsWindow::CommitHotkeyEdit(DockConfig proposed, std::wstring success, int slot) {
    m_recordingHotkeySlot = -1;
    m_hotkeyFeedbackSlot = slot;
    const auto failure = m_callbacks.onCommitHotkeys ? m_callbacks.onCommitHotkeys(proposed)
                                                     : L"No se pudo validar el atajo; se conservó el anterior.";
    if (failure.empty()) {
        m_config = std::move(proposed);
        m_hotkeyRecordHint = std::move(success);
    } else {
        m_hotkeyRecordHint = failure;
    }
    BuildLayout();
    RedrawContent();
}

bool SettingsWindow::NotifyHotkeyCollision() {
    // 已注册组合通常只生成 WM_HOTKEY，不保证录制窗能收到对应的 WM_KEYDOWN。
    if (m_recordingHotkeySlot < 0 || !m_visible || GetFocus() != m_hwnd) return false;
    m_hotkeyFeedbackSlot = m_recordingHotkeySlot;
    m_hotkeyRecordHint = L"Esa combinación ya está en uso en MacDock.";
    BuildLayout();
    RedrawContent();
    return true;
}

bool SettingsWindow::HandleHotkeyRecordKey(WPARAM wParam) {
    if (m_recordingHotkeySlot < 0 || m_recordingHotkeySlot >= kCustomHotkeySlotCount) return false;
    const UINT vk = static_cast<UINT>(wParam);
    if (vk == VK_CONTROL || vk == VK_LCONTROL || vk == VK_RCONTROL ||
        vk == VK_MENU || vk == VK_LMENU || vk == VK_RMENU ||
        vk == VK_SHIFT || vk == VK_LSHIFT || vk == VK_RSHIFT ||
        vk == VK_LWIN || vk == VK_RWIN || vk == VK_PROCESSKEY) {
        return true;
    }
    if (vk == VK_ESCAPE) {
        m_recordingHotkeySlot = -1;
        m_hotkeyRecordHint.clear();
        BuildLayout();
        RedrawContent();
        return true;
    }
    const bool ctrl = (GetKeyState(VK_CONTROL) & 0x8000) != 0;
    const bool alt = (GetKeyState(VK_MENU) & 0x8000) != 0;
    const bool shift = (GetKeyState(VK_SHIFT) & 0x8000) != 0;
    const bool win = ((GetKeyState(VK_LWIN) & 0x8000) != 0) || ((GetKeyState(VK_RWIN) & 0x8000) != 0);

    if (!ctrl && !alt && !win && (vk == VK_BACK || vk == VK_DELETE)) {
        auto edit = m_config;
        if (auto* field = HotkeyFieldForSlot(edit, m_recordingHotkeySlot)) *field = L"off";
        CommitHotkeyEdit(std::move(edit), L"Atajo desactivado", m_recordingHotkeySlot);
        return true;
    }

    UINT mods = 0;
    if (ctrl) mods |= MOD_CONTROL;
    if (alt) mods |= MOD_ALT;
    if (shift) mods |= MOD_SHIFT;
    if (win) mods |= MOD_WIN;

    const std::wstring canonical = hotkey_logic::FormatShortcutCanonical(mods, vk);
    if (canonical == L"off") {
        m_hotkeyRecordHint = L"Usa Ctrl / Alt / Win + tecla, o F1–F12.";
        BuildLayout();
        RedrawContent();
        return true;
    }

    const int recordedSlot = m_recordingHotkeySlot;
    for (int i = 0; i < kCustomHotkeySlotCount; ++i) {
        if (i == recordedSlot) continue;
        const auto* other = HotkeyFieldForSlot(m_config, i);
        if (other && hotkey_logic::NormalizeShortcutString(*other) == canonical) {
            m_hotkeyRecordHint = L"Esa combinación entra en conflicto con otro atajo.";
            BuildLayout();
            RedrawContent();
            return true;
        }
    }
    auto edit = m_config;
    if (auto* field = HotkeyFieldForSlot(edit, recordedSlot)) *field = canonical;
    if (recordedSlot == 7) edit.enableDoubleCtrlSearch = true;
    const auto display = hotkey_logic::FormatShortcutDisplay(canonical);
    auto feedback = (recordedSlot == 7 || edit.enableGlobalHotkeys)
                        ? L"Asignado: " + display
                        : L"Preajuste: " + display + L". Activa el interruptor general arriba para aplicarlo.";
    CommitHotkeyEdit(std::move(edit), std::move(feedback), recordedSlot);
    return true;
}

void SettingsWindow::UpdateSliderFromDipX(int controlIdx, float dipX, bool persist) {
    if (controlIdx < 0 || static_cast<size_t>(controlIdx) >= m_controls.size()) return;
    const auto& c = m_controls[controlIdx];
    const float ratio =
        mathx::Clamp((dipX - c.interactiveRect.x) / std::max(1.0f, c.interactiveRect.w), 0.0f, 1.0f);
    float val = c.minVal + ratio * (c.maxVal - c.minVal);
    if (c.step > 0.0f) val = std::round(val / c.step) * c.step;
    val = mathx::Clamp(val, c.minVal, c.maxVal);
    SetSliderValue(c.id, val, persist);
    RedrawContent();
}

int SettingsWindow::HitTestControl(float dipX, float dipY) const {
    const float lx = dipX - m_shadowPad;
    const float ly = dipY - m_shadowPad;
    if (lx < 0.0f || ly < 0.0f || lx > m_panelW || ly > m_panelH) return -1;

    // 逆序遍历确保内嵌按钮（如搜索框清除 ×）优先命中
    for (int i = static_cast<int>(m_controls.size()) - 1; i >= 0; --i) {
        const auto& c = m_controls[static_cast<size_t>(i)];
        if (c.disabled) continue;
        const float testY = c.fixedSidebar ? ly : (ly + m_scrollDip);
        if (!c.fixedSidebar && (ly < kSettingsHeaderH || ly > m_panelH - 6.0f)) continue;
        const RectF& hitRect =
            (c.kind == ControlKind::Toggle || c.kind == ControlKind::TextInput) ? c.rect : c.interactiveRect;
        if (hitRect.Contains(lx, testY)) return i;
    }
    return -1;
}

void SettingsWindow::RedrawContent() {
    const float s = m_dpiScale;
    const float wPx = m_glass.CardWidthPx();
    const float hPx = m_glass.CardHeightPx();
    const float rPx = std::round(kSettingsCorner * s);
    const float line = std::max(1.0f, std::round(1.0f * s));
    const float sidePx = m_sidebarW * s;
    const float headerPx = kSettingsHeaderH * s;
    const bool inSearchMode = !Str::Trim(m_settingsSearchDraft).empty();

    m_glass.DrawForeground([&](ID2D1DeviceContext* ctx) {
        ctx->SetTextAntialiasMode(D2D1_TEXT_ANTIALIAS_MODE_GRAYSCALE);

        winrt::com_ptr<ID2D1SolidColorBrush> outerB, sideBg, headerBg, sepB, divB, cardBg,
            textB, secB, accentB, whiteB, trackB, redB, yellowB, greenB, symB, btnBg, btnHover, inputBg, darkPillB;
        ctx->CreateSolidColorBrush(m_theme.outerBorder.ToD2D(), outerB.put());
        ctx->CreateSolidColorBrush(
            m_theme.dark ? D2D1::ColorF(0x171a22,.64f) : D2D1::ColorF(0xe6eaf3,.44f),
            sideBg.put());
        ctx->CreateSolidColorBrush(
            m_theme.dark ? D2D1::ColorF(0x323339,.60f) : D2D1::ColorF(0xffffff,.72f),
            headerBg.put());
        ctx->CreateSolidColorBrush(
            m_theme.dark ? D2D1::ColorF(1.0f, 1.0f, 1.0f, 0.10f) : D2D1::ColorF(0.0f, 0.0f, 0.0f, 0.09f), sepB.put());
        ctx->CreateSolidColorBrush(
            m_theme.dark ? D2D1::ColorF(1.0f, 1.0f, 1.0f, 0.075f) : D2D1::ColorF(0.0f, 0.0f, 0.0f, 0.065f),
            divB.put());
        ctx->CreateSolidColorBrush(
            m_theme.dark ? D2D1::ColorF(1.0f, 1.0f, 1.0f, 0.068f) : D2D1::ColorF(1.0f, 1.0f, 1.0f, 0.66f),
            cardBg.put());
        ctx->CreateSolidColorBrush(m_theme.tooltipText.ToD2D(), textB.put());
        D2D1_COLOR_F sc = m_theme.tooltipText.ToD2D();
        sc.a *= m_theme.transparency ? 0.72f : 0.86f;
        ctx->CreateSolidColorBrush(sc, secB.put());
        ctx->CreateSolidColorBrush(D2D1::ColorF(m_theme.dark?0x62b4ff:0x0065d1), accentB.put());
        ctx->CreateSolidColorBrush(D2D1::ColorF(1, 1, 1, 1), whiteB.put());
        ctx->CreateSolidColorBrush(
            m_theme.dark ? D2D1::ColorF(1, 1, 1, 0.18f) : D2D1::ColorF(0, 0, 0, 0.14f), trackB.put());
        ctx->CreateSolidColorBrush(D2D1::ColorF(1.0f, 95 / 255.0f, 86 / 255.0f, 1.0f), redB.put());
        ctx->CreateSolidColorBrush(D2D1::ColorF(1.0f, 189 / 255.0f, 46 / 255.0f, 1.0f), yellowB.put());
        ctx->CreateSolidColorBrush(D2D1::ColorF(39 / 255.0f, 201 / 255.0f, 63 / 255.0f, 1.0f), greenB.put());
        ctx->CreateSolidColorBrush(D2D1::ColorF(0.14f, 0.08f, 0.04f, 0.86f), symB.put());
        ctx->CreateSolidColorBrush(
            m_theme.dark ? D2D1::ColorF(1, 1, 1, 0.09f) : D2D1::ColorF(0, 0, 0, 0.045f), btnBg.put());
        ctx->CreateSolidColorBrush(
            m_theme.dark ? D2D1::ColorF(1, 1, 1, 0.16f) : D2D1::ColorF(0, 0, 0, 0.09f), btnHover.put());
        ctx->CreateSolidColorBrush(
            m_theme.dark ? D2D1::ColorF(0.05f, 0.07f, 0.11f, 0.56f) : D2D1::ColorF(1, 1, 1, 0.78f), inputBg.put());
        ctx->CreateSolidColorBrush(D2D1::ColorF(0.04f, 0.05f, 0.08f, 0.74f), darkPillB.put());
        const auto now = GetTickCount64();
        const bool animating = m_lensTravel.Running(now) && !mac_hig::a11y::ReducedMotion();
        const bool holding = (GetKeyState(VK_LBUTTON) & 0x8000) != 0;
        const auto blue = D2D1::ColorF(m_theme.dark ? 0x0a84ff : 0x006beb);

        // 使用与外层毛玻璃完全同心的抗锯齿圆角几何层裁剪前景内容，杜绝左侧栏直角在左上角/左下角漏出圆角边框外
        winrt::com_ptr<ID2D1Factory> d2dFactory;
        ctx->GetFactory(d2dFactory.put());
        winrt::com_ptr<ID2D1RoundedRectangleGeometry> shellClipGeo;
        bool pushedShellClip = false;
        if (d2dFactory) {
            const float clipInset = 0.5f;
            const D2D1_ROUNDED_RECT clipRR = D2D1::RoundedRect(
                D2D1::RectF(clipInset, clipInset, std::max(clipInset + 1.0f, wPx - clipInset),
                            std::max(clipInset + 1.0f, hPx - clipInset)),
                std::max(1.0f, rPx - clipInset), std::max(1.0f, rPx - clipInset));
            if (SUCCEEDED(d2dFactory->CreateRoundedRectangleGeometry(clipRR, shellClipGeo.put())) && shellClipGeo) {
                ctx->PushLayer(D2D1::LayerParameters1(D2D1::InfiniteRect(), shellClipGeo.get(),
                                                      D2D1_ANTIALIAS_MODE_PER_PRIMITIVE),
                               nullptr);
                pushedShellClip = true;
            }
        }

        // Keep the sidebar flush with the window. Reading rows share a calm
        // solid surface and the toolbar retains the same material across pages.
        ctx->FillRectangle(D2D1::RectF(0.0f, 0.0f, sidePx, hPx), sideBg.get());
        {
            const auto paper=m_theme.dark ? D2D1::ColorF(0x212226,.93f) : D2D1::ColorF(0xfafafd,.94f);
            LiquidGlass::lens::Fill(ctx,D2D1::RectF(sidePx,0,wPx,hPx),0.f,paper);
        }
        ctx->FillRectangle(D2D1::RectF(sidePx, 0.0f, wPx, headerPx), headerBg.get());
        ctx->DrawLine(D2D1::Point2F(sidePx, 0.0f), D2D1::Point2F(sidePx, hPx), sepB.get(), line);
        ctx->DrawLine(D2D1::Point2F(sidePx, headerPx), D2D1::Point2F(wPx, headerPx), sepB.get(), line);

        // 左侧顶部品牌名 + 版本胶囊
        if (m_titleFmt) {
            const wchar_t* brand = L"MacDock";
            ctx->DrawTextW(brand, static_cast<UINT32>(wcslen(brand)), m_titleFmt.get(),
                           D2D1::RectF(82.0f * s, 11.5f * s, 152.0f * s, 32.0f * s), textB.get());
        }
        {
            const std::wstring ver = std::wstring(L"v") + kMacDockVersionW;
            const D2D1_RECT_F vRc = D2D1::RectF(152.0f * s, 13.5f * s, (m_sidebarW - 12.0f) * s, 30.5f * s);
            ctx->FillRoundedRectangle(D2D1::RoundedRect(vRc, 6.0f * s, 6.0f * s), btnBg.get());
            if (m_smallCenterFmt) {
                ctx->DrawTextW(ver.c_str(), static_cast<UINT32>(ver.size()), m_smallCenterFmt.get(), vRc, secB.get());
            }
        }

        // 左侧栏逻辑分组发丝隔断（在 Tab 2→3 与 Tab 6→7 间）
        {
            const float g1Y = (84.0f + 3.0f * 34.5f + 3.5f) * s;
            const float g2Y = (84.0f + 7.0f * 34.5f + 13.5f) * s;
            ctx->DrawLine(D2D1::Point2F(16.0f * s, g1Y), D2D1::Point2F((m_sidebarW - 16.0f) * s, g1Y), divB.get(),
                          line);
            ctx->DrawLine(D2D1::Point2F(16.0f * s, g2Y), D2D1::Point2F((m_sidebarW - 16.0f) * s, g2Y), divB.get(),
                          line);
        }

        {
            const auto& meta=GetTabMeta(m_activeTab);
            const std::wstring title=inSearchMode ? L"Resultados" : meta.title;
            const std::wstring sub=inSearchMode ? L"↑ ↓ elegir · Enter abrir · Esc volver" : meta.subtitle;
            const float labelX=sidePx+90*s;
            if (m_headerTitleFmt)
                ctx->DrawTextW(title.data(),static_cast<UINT32>(title.size()),m_headerTitleFmt.get(),
                    D2D1::RectF(labelX,7*s,wPx-22*s,32*s),textB.get(),D2D1_DRAW_TEXT_OPTIONS_CLIP);
            if (m_subFmt)
                ctx->DrawTextW(sub.data(),static_cast<UINT32>(sub.size()),m_subFmt.get(),
                    D2D1::RectF(labelX,30*s,wPx-22*s,50*s),secB.get(),D2D1_DRAW_TEXT_OPTIONS_CLIP);
        }

        if (m_subFmt) {
            const wchar_t* dev = L"MIT · MacDock v2";
            ctx->DrawTextW(dev, static_cast<UINT32>(wcslen(dev)), m_subFmt.get(),
                           D2D1::RectF(16.0f * s, (m_panelH - 28.0f) * s, (m_sidebarW - 12.0f) * s,
                                       (m_panelH - 10.0f) * s),
                           secB.get());
        }

        // 2. 左侧固定控件（三色灯、搜索框、清除 ×、10 分类 Tab）
        for (size_t i = 0; i < m_controls.size(); ++i) {
            const auto& c = m_controls[i];
            if (!c.fixedSidebar) continue;
            const bool hov = (static_cast<int>(i) == m_hoverCtrl);

            if (c.kind == ControlKind::TrafficBtn) {
                const float cx = (c.rect.x + c.rect.w * 0.5f) * s;
                const float cy = (c.rect.y + c.rect.h * 0.5f) * s;
                const float rad = 6.0f * s;
                ID2D1SolidColorBrush* fill =
                    (c.segmentIndex == 0) ? redB.get() : (c.segmentIndex == 1 ? yellowB.get() : greenB.get());
                ctx->FillEllipse(D2D1::Ellipse(D2D1::Point2F(cx, cy), rad, rad), fill);
                if (m_hoverTrafficGroup || hov) {
                    if (c.segmentIndex == 0) {
                        const float d = 2.5f * s;
                        ctx->DrawLine(D2D1::Point2F(cx - d, cy - d), D2D1::Point2F(cx + d, cy + d), symB.get(),
                                      1.25f * s);
                        ctx->DrawLine(D2D1::Point2F(cx + d, cy - d), D2D1::Point2F(cx - d, cy + d), symB.get(),
                                      1.25f * s);
                    } else if (c.segmentIndex == 1) {
                        ctx->DrawLine(D2D1::Point2F(cx - 3.2f * s, cy), D2D1::Point2F(cx + 3.2f * s, cy),
                                      symB.get(), 1.35f * s);
                    } else {
                        ctx->DrawLine(D2D1::Point2F(cx - 2.9f * s, cy), D2D1::Point2F(cx + 2.9f * s, cy),
                                      symB.get(), 1.25f * s);
                        ctx->DrawLine(D2D1::Point2F(cx, cy - 2.9f * s), D2D1::Point2F(cx, cy + 2.9f * s),
                                      symB.get(), 1.25f * s);
                    }
                }
            } else if (c.id==kCtrlNavBack || c.id==kCtrlNavForward) {
                const float x=(c.rect.x+c.rect.w*.5f)*s, y=(c.rect.y+c.rect.h*.5f)*s;
                const float dx=(c.id==kCtrlNavBack ? 2.4f : -2.4f)*s;
                if (!c.disabled && hov)
                    ctx->FillRoundedRectangle(D2D1::RoundedRect(D2D1::RectF(x-14*s,y-14*s,x+14*s,y+14*s),
                                              9*s,9*s),holding?btnHover.get():btnBg.get());
                auto* stroke=c.disabled ? trackB.get() : textB.get();
                ctx->DrawLine({x+dx,y-5*s},{x-dx,y},stroke,1.8f*s);
                ctx->DrawLine({x-dx,y},{x+dx,y+5*s},stroke,1.8f*s);
            } else if (c.kind == ControlKind::TextInput && c.id == kCtrlInputSettingsSearch) {
                const bool focused = (m_focusedInputId == c.id);
                const D2D1_RECT_F boxRc = D2D1::RectF(c.rect.x * s, c.rect.y * s, (c.rect.x + c.rect.w) * s,
                                                      (c.rect.y + c.rect.h) * s);
                ctx->FillRoundedRectangle(D2D1::RoundedRect(boxRc, 8.0f * s, 8.0f * s), inputBg.get());
                if (focused) ctx->DrawRoundedRectangle(D2D1::RoundedRect(boxRc, 8.0f * s, 8.0f * s),
                                                        accentB.get(), 1.5f * s);
                DrawSearchMagnifier(ctx, boxRc.left + 13.5f * s, (boxRc.top + boxRc.bottom) * 0.5f, 4.3f * s,
                                    focused ? accentB.get() : secB.get(), s);
                const std::wstring rawVal = GetTextInputValue(c.id);
                if (!focused && rawVal.empty() && m_smallCenterFmt) {
                    const auto key=D2D1::RectF(boxRc.right-47*s,boxRc.top+5*s,boxRc.right-6*s,boxRc.bottom-5*s);
                    ctx->FillRoundedRectangle(D2D1::RoundedRect(key,5*s,5*s),btnBg.get());
                    ctx->DrawTextW(L"Ctrl F", static_cast<UINT32>(wcslen(L"Ctrl F")),m_smallCenterFmt.get(),key,secB.get());
                }
                IDWriteTextFormat* drawFmt = m_editFmt ? m_editFmt.get() : m_labelFmt.get();
                if (drawFmt && m_gfx && m_gfx->DWriteFactory()) {
                    const float rightPad = rawVal.empty() ? 8.0f * s : 26.0f * s;
                    const D2D1_RECT_F txtRc = D2D1::RectF(boxRc.left + 25.0f * s, boxRc.top + 2.0f * s,
                                                          boxRc.right - rightPad, boxRc.bottom - 2.0f * s);
                    if (focused) {
                        m_lastCaretRes = text_edit::DrawEditableText(
                            ctx, m_gfx->DWriteFactory(), drawFmt, txtRc, rawVal, c.placeholder, m_editState, true,
                            m_caretBlinkOn, false, m_theme.dark, s, textB.get(), secB.get());
                    } else {
                        text_edit::TextEditState idleSt{};
                        text_edit::DrawEditableText(ctx, m_gfx->DWriteFactory(), drawFmt, txtRc, rawVal,
                                                    c.placeholder, idleSt, false, false, false, m_theme.dark, s,
                                                    textB.get(), secB.get());
                    }
                }
            } else if (c.kind == ControlKind::ActionBtn && c.id == kCtrlClearSettingsSearch) {
                const D2D1_RECT_F br = D2D1::RectF(c.rect.x * s, c.rect.y * s, (c.rect.x + c.rect.w) * s,
                                                   (c.rect.y + c.rect.h) * s);
                if (hov) {
                    ctx->FillEllipse(D2D1::Ellipse(D2D1::Point2F((br.left + br.right) * 0.5f, (br.top + br.bottom) * 0.5f),
                                                   7.5f * s, 7.5f * s),
                                     btnHover.get());
                }
                if (m_smallCenterFmt) {
                    ctx->DrawTextW(L"×", static_cast<UINT32>(wcslen(L"×")), m_smallCenterFmt.get(), br, secB.get());
                }
            } else if (c.kind == ControlKind::TabBtn) {
                const int tabIdx = c.id - kCtrlTabBase;
                const bool active = (!inSearchMode && tabIdx == m_activeTab);
                const D2D1_RECT_F tr = D2D1::RectF(c.rect.x * s, c.rect.y * s, (c.rect.x + c.rect.w) * s,
                                                   (c.rect.y + c.rect.h) * s);
                if (active || hov) {
                    LiquidGlass::lens::Fill(ctx,tr,8.5f*s,active ?
                        D2D1::ColorF(m_theme.dark ? 0x126bd3 : 0x0869dc) :
                        D2D1::ColorF(m_theme.dark?0xffffff:0x273354,holding?.14f:.065f));
                }
                const float iconSz = 21.0f * s;
                const float iconX = tr.left + 8.0f * s;
                const float iconY = (tr.top + tr.bottom - iconSz) * 0.5f;
                DrawMacSettingsBadgeIcon(ctx, tabIdx,
                                         D2D1::RectF(iconX, iconY, iconX + iconSz, iconY + iconSz), s);
                auto* tabFmt = active && m_selectedTabFmt ? m_selectedTabFmt.get() : m_tabFmt.get();
                if (tabFmt) {
                    ctx->DrawTextW(c.label.c_str(), static_cast<UINT32>(c.label.size()), tabFmt,
                                   D2D1::RectF(iconX + iconSz + 9.0f * s, tr.top, tr.right - 6.0f * s, tr.bottom),
                                   active ? whiteB.get() : textB.get(), D2D1_DRAW_TEXT_OPTIONS_CLIP);
                }
            }
        }

        // 3. 右侧可滚动内容区（严格裁剪在固定 Sticky Header 之下）
        ctx->PushAxisAlignedClip(D2D1::RectF(sidePx + line, headerPx + line, wPx - 4.0f * s, hPx - 6.0f * s),
                                 D2D1_ANTIALIAS_MODE_PER_PRIMITIVE);
        const float yOff = -m_scrollDip;

        // Separate rows by one physical pixel, independent of the display scale.
        for (const auto& dv : m_rowDividers) {
            const float yVis = dv.yDip + yOff;
            if (yVis < kSettingsHeaderH - 4.0f || yVis > m_panelH + 4.0f) continue;
            const float py = std::round(yVis * s) + 0.5f;
            ctx->DrawLine(D2D1::Point2F(dv.x1 * s, py), D2D1::Point2F(dv.x2 * s, py), divB.get(), 1.0f);
        }

        // 3.3 分组标题
        for (const auto& [title, yDip] : m_sectionHeaders) {
            const float yVis = yDip + yOff;
            if (yVis + 22.0f < kSettingsHeaderH || yVis + 26.0f > m_panelH) continue;
            if (m_sectionFmt) {
                ctx->DrawTextW(title.c_str(), static_cast<UINT32>(title.size()), m_sectionFmt.get(),
                               D2D1::RectF((m_sidebarW + 26.0f) * s, yVis * s, (m_panelW - 22.0f) * s,
                                           (yVis + 19.0f) * s),
                               textB.get());
            }
        }

        // 3.4 信息行与行内小标签
        for (const auto& info : m_infoLines) {
            const float yVis = info.yDip + yOff;
            if (yVis + 24.0f < kSettingsHeaderH || yVis > m_panelH) continue;
            IDWriteTextFormat* fmt = (info.insideCard && m_subFmt) ? m_subFmt.get() : m_labelFmt.get();
            if (fmt) {
                const float leftX = (info.insideCard ? (m_sidebarW + 36.0f) : (m_sidebarW + 26.0f)) * s;
                const float rightX = (info.insideCard ? (m_panelW - 36.0f) : (m_panelW - 24.0f)) * s;
                ctx->DrawTextW(info.text.c_str(), static_cast<UINT32>(info.text.size()), fmt,
                               D2D1::RectF(leftX, yVis * s, rightX, (yVis + 20.0f) * s),
                               info.dim ? secB.get() : textB.get());
            }
        }

        const auto bmpProps = D2D1::BitmapProperties1(
            D2D1_BITMAP_OPTIONS_NONE,
            D2D1::PixelFormat(DXGI_FORMAT_B8G8R8A8_UNORM, D2D1_ALPHA_MODE_PREMULTIPLIED));

        // Tab 8: 并排居中高清绘制微信支付与支付宝收款二维码卡片
        if (!inSearchMode && m_activeTab == 8 && m_donateQrYDip > 0.0f) {
            if (!m_wechatQrGpu && !m_wechatQrBmp.Empty()) {
                ctx->CreateBitmap(D2D1::SizeU(static_cast<UINT32>(m_wechatQrBmp.width),
                                              static_cast<UINT32>(m_wechatQrBmp.height)),
                                  m_wechatQrBmp.bgra.data(), static_cast<UINT32>(m_wechatQrBmp.width) * 4,
                                  bmpProps, m_wechatQrGpu.put());
            }
            if (!m_alipayQrGpu && !m_alipayQrBmp.Empty()) {
                ctx->CreateBitmap(D2D1::SizeU(static_cast<UINT32>(m_alipayQrBmp.width),
                                              static_cast<UINT32>(m_alipayQrBmp.height)),
                                  m_alipayQrBmp.bgra.data(), static_cast<UINT32>(m_alipayQrBmp.width) * 4,
                                  bmpProps, m_alipayQrGpu.put());
            }

            const float cardW = 216.0f;
            const float cardH = 256.0f;
            const float gap = 36.0f;
            const float contentW = m_panelW - (m_sidebarW + 22.0f) - 24.0f;
            const float baseX = m_sidebarW + 22.0f + std::max(14.0f, (contentW - (cardW * 2.0f + gap)) * 0.5f);

            auto drawQrCard = [&](float xDip, ID2D1Bitmap1* bmp, const wchar_t* title,
                                  ID2D1SolidColorBrush* headerBrush) {
                const D2D1_RECT_F rc =
                    D2D1::RectF(xDip * s, (m_donateQrYDip + yOff) * s, (xDip + cardW) * s,
                                (m_donateQrYDip + cardH + yOff) * s);
                ctx->FillRoundedRectangle(D2D1::RoundedRect(rc, 14.0f * s, 14.0f * s), whiteB.get());
                if (bmp) {
                    const D2D1_RECT_F imgDst = D2D1::RectF(rc.left + 8.0f * s, rc.top + 8.0f * s,
                                                           rc.right - 8.0f * s, rc.bottom - 28.0f * s);
                    ctx->DrawBitmap(bmp, &imgDst, 1.0f, D2D1_INTERPOLATION_MODE_HIGH_QUALITY_CUBIC);
                }
                const D2D1_RECT_F badgeRc =
                    D2D1::RectF(rc.left + 14.0f * s, rc.bottom - 25.0f * s, rc.right - 14.0f * s,
                                rc.bottom - 5.0f * s);
                ctx->FillRoundedRectangle(D2D1::RoundedRect(badgeRc, 6.0f * s, 6.0f * s), headerBrush);
                if (m_smallCenterFmt) {
                    ctx->DrawTextW(title, static_cast<UINT32>(wcslen(title)), m_smallCenterFmt.get(), badgeRc,
                                   whiteB.get());
                }
            };

            drawQrCard(baseX, m_wechatQrGpu.get(), L"Soporte del autor original (WeChat)", greenB.get());
            drawQrCard(baseX + cardW + gap, m_alipayQrGpu.get(), L"Soporte del autor original (Alipay)", accentB.get());
        }

        // Tab 9 问题反馈已选截图缩略图实时预览（支持文件选择 & Ctrl+V 粘贴，最多 3 张）
        if (!inSearchMode && m_activeTab == 9 && m_bugThumbYDip >= 0.0f && !m_bugAttachments.empty()) {
            if (m_bugAttachGpus.size() != m_bugAttachments.size()) {
                m_bugAttachGpus.resize(m_bugAttachments.size());
            }
            const auto attBmpProps = D2D1::BitmapProperties1(
                D2D1_BITMAP_OPTIONS_NONE,
                D2D1::PixelFormat(DXGI_FORMAT_B8G8R8A8_UNORM, D2D1_ALPHA_MODE_PREMULTIPLIED));
            const float thumbW = 126.0f * s;
            const float thumbH = 78.0f * s;
            const float gap = 12.0f * s;
            const float startX = (m_sidebarW + 36.0f) * s;
            const float topY = (m_bugThumbYDip + yOff) * s;
            for (size_t ai = 0; ai < m_bugAttachments.size() && ai < 3; ++ai) {
                const auto& att = m_bugAttachments[ai];
                if (!m_bugAttachGpus[ai] && !att.preview.Empty()) {
                    ctx->CreateBitmap(D2D1::SizeU(static_cast<UINT32>(att.preview.width),
                                                  static_cast<UINT32>(att.preview.height)),
                                      att.preview.bgra.data(), static_cast<UINT32>(att.preview.width) * 4,
                                      attBmpProps, m_bugAttachGpus[ai].put());
                }
                const float tx = startX + static_cast<float>(ai) * (thumbW + gap);
                const D2D1_RECT_F rc = D2D1::RectF(tx, topY, tx + thumbW, topY + thumbH);
                ctx->FillRoundedRectangle(D2D1::RoundedRect(rc, 10.0f * s, 10.0f * s), trackB.get());
                if (m_bugAttachGpus[ai]) {
                    const D2D1_RECT_F imgDst =
                        D2D1::RectF(rc.left + 4.0f * s, rc.top + 4.0f * s, rc.right - 4.0f * s, rc.bottom - 18.0f * s);
                    ctx->DrawBitmap(m_bugAttachGpus[ai].get(), &imgDst, 1.0f,
                                    D2D1_INTERPOLATION_MODE_HIGH_QUALITY_CUBIC);
                }
                ctx->DrawRoundedRectangle(D2D1::RoundedRect(rc, 10.0f * s, 10.0f * s), accentB.get(), 1.2f * s);
                if (m_smallCenterFmt) {
                    const D2D1_RECT_F capRc =
                        D2D1::RectF(rc.left + 4.0f * s, rc.bottom - 17.0f * s, rc.right - 4.0f * s, rc.bottom - 2.0f * s);
                    ctx->DrawTextW(att.name.c_str(), static_cast<UINT32>(att.name.size()), m_smallCenterFmt.get(),
                                   capRc, secB.get(), D2D1_DRAW_TEXT_OPTIONS_CLIP);
                }
            }
        }

        std::vector<WallpaperEntry> wpEntriesCache;
        for (size_t i = 0; i < m_controls.size(); ++i) {
            const auto& c = m_controls[i];
            if (c.fixedSidebar) continue;
            const float ctrlTopVis = c.rect.y + yOff;
            const float ctrlBotVis = c.rect.y + c.rect.h + yOff;
            if (ctrlBotVis < kSettingsHeaderH - 24.0f || ctrlTopVis > m_panelH + 24.0f) continue;
            const bool hov = (static_cast<int>(i) == m_hoverCtrl);

            if (c.kind == ControlKind::Slider) {
                const float val = GetSliderValue(c.id);
                const float ratio =
                    mathx::Clamp((val - c.minVal) / std::max(0.0001f, c.maxVal - c.minVal), 0.0f, 1.0f);
                if (m_labelFmt) {
                    ctx->DrawTextW(c.label.c_str(), static_cast<UINT32>(c.label.size()), m_labelFmt.get(),
                                   D2D1::RectF((c.rect.x + 14.0f) * s, (c.rect.y + yOff) * s,
                                               (c.interactiveRect.x - 6.0f) * s,
                                               (c.rect.y + c.rect.h + yOff) * s),
                                   textB.get());
                }
                const float tx0 = c.interactiveRect.x * s;
                const float tx1 = (c.interactiveRect.x + c.interactiveRect.w) * s;
                const float ty2 = (c.rect.y + c.rect.h * 0.5f + yOff) * s;
                LiquidGlass::DrawGlassSlider(ctx, tx0, tx1, ty2, ratio, blue, m_theme.dark, s,
                                             hov, static_cast<int>(i) == m_activeSliderCtrl);
                if (m_valueFmt) {
                    const std::wstring vtxt = FormatSliderValue(c.id, val);
                    ctx->DrawTextW(vtxt.c_str(), static_cast<UINT32>(vtxt.size()), m_valueFmt.get(),
                                   D2D1::RectF(tx1 + 4.0f * s, (c.rect.y + yOff) * s,
                                               (c.rect.x + c.rect.w - 14.0f) * s,
                                               (c.rect.y + c.rect.h + yOff) * s),
                                   secB.get());
                }
            } else if (c.kind == ControlKind::Toggle) {
                const bool on = GetToggleValue(c.id);
                if (hov) {
                    const D2D1_RECT_F rowBg = D2D1::RectF(
                        (c.rect.x + 5.0f) * s, (c.rect.y + 2.0f + yOff) * s,
                        (c.rect.x + c.rect.w - 5.0f) * s, (c.rect.y + c.rect.h - 2.0f + yOff) * s);
                    ctx->FillRoundedRectangle(D2D1::RoundedRect(rowBg, 8.0f * s, 8.0f * s), btnBg.get());
                }
                if (m_labelFmt) {
                    if (!c.subtitle.empty()) {
                        ctx->DrawTextW(c.label.c_str(), static_cast<UINT32>(c.label.size()), m_labelFmt.get(),
                                       D2D1::RectF((c.rect.x + 14.0f) * s, (c.rect.y + 5.0f + yOff) * s,
                                                   (c.interactiveRect.x - 12.0f) * s,
                                                   (c.rect.y + 25.0f + yOff) * s),
                                       textB.get());
                        IDWriteTextFormat* subFmt = m_subFmt ? m_subFmt.get() : m_labelFmt.get();
                        ctx->DrawTextW(c.subtitle.c_str(), static_cast<UINT32>(c.subtitle.size()), subFmt,
                                       D2D1::RectF((c.rect.x + 14.0f) * s, (c.rect.y + 24.5f + yOff) * s,
                                                   (c.interactiveRect.x - 12.0f) * s,
                                                   (c.rect.y + c.rect.h - 3.0f + yOff) * s),
                                       secB.get());
                    } else {
                        ctx->DrawTextW(c.label.c_str(), static_cast<UINT32>(c.label.size()), m_labelFmt.get(),
                                       D2D1::RectF((c.rect.x + 14.0f) * s, (c.rect.y + yOff) * s,
                                                   (c.interactiveRect.x - 12.0f) * s,
                                                   (c.rect.y + c.rect.h + yOff) * s),
                                       textB.get());
                    }
                }
                const float sx = c.interactiveRect.x * s;
                const float sy = (c.interactiveRect.y + yOff) * s;
                const float sw = c.interactiveRect.w * s;
                const float sh = c.interactiveRect.h * s;
                const bool moving = animating && !m_lensIsTab && m_lensTravel.id == c.id &&
                                    (m_lensTravel.to > 0.5f) == on;
                LiquidGlass::DrawGlassSwitch(ctx, D2D1::RectF(sx, sy, sx + sw, sy + sh), on, hov, blue,
                                             m_theme.dark, s, moving ? m_lensTravel.At(now) : -2.0f);
            } else if (c.kind == ControlKind::Segment) {
                if (c.id==kCtrlLooks) {
                    const auto rc=D2D1::RectF(c.rect.x*s,ctrlTopVis*s,(c.rect.x+c.rect.w)*s,ctrlBotVis*s);
                    if (c.segmentIndex<3) {
                        dock_looks::Draw(ctx,rc,s,c.segmentIndex,GetSegmentSelected(c.id)==c.segmentIndex,
                                         hov,m_centerFmt.get(),textB.get(),m_theme.dark);
                    } else if (m_centerFmt) {
                        if (hov) LiquidGlass::lens::Fill(ctx,rc,9*s,D2D1::ColorF(0x007aff,.09f));
                        ctx->DrawTextW(c.label.c_str(),static_cast<UINT32>(c.label.size()),m_centerFmt.get(),rc,accentB.get());
                    }
                    continue;
                }
                const bool isRowFirst =
                    (i == 0) ||
                    (m_controls[i - 1].kind != ControlKind::Segment) ||
                    (m_controls[i - 1].id != c.id) ||
                    (std::fabs(m_controls[i - 1].rect.y - c.rect.y) > 0.5f);
                if (isRowFirst) {
                    float maxRight = c.rect.x + c.rect.w;
                    for (size_t j = i + 1; j < m_controls.size(); ++j) {
                        if (m_controls[j].kind == ControlKind::Segment && m_controls[j].id == c.id &&
                            std::fabs(m_controls[j].rect.y - c.rect.y) <= 0.5f) {
                            maxRight = std::max(maxRight, m_controls[j].rect.x + m_controls[j].rect.w);
                        } else {
                            break;
                        }
                    }
                    const auto strip=D2D1::RectF(c.rect.x*s,(c.rect.y+yOff)*s,maxRight*s,(c.rect.y+c.rect.h+yOff)*s);
                    LiquidGlass::lens::Fill(ctx,strip,8.5f*s,m_theme.dark ? D2D1::ColorF(0xffffff,.085f)
                                                                        : D2D1::ColorF(0x2e3852,.065f));
                    const int selected = GetSegmentSelected(c.id);
                    // Paint the moving selection below all labels, including the ones it crosses.
                    for (size_t j = i; j < m_controls.size(); ++j) {
                        const auto& item = m_controls[j];
                        if (item.kind != ControlKind::Segment || item.id != c.id ||
                            std::fabs(item.rect.y - c.rect.y) > 0.5f) break;
                        if (item.segmentIndex != selected) continue;
                        const bool moving = animating && m_lensIsTab && m_lensTravel.id == c.id &&
                                            std::fabs(m_lensTravel.to - item.rect.x) < 0.5f;
                        const float pos = moving ? std::clamp(m_lensTravel.At(now), c.rect.x,
                                              std::max(c.rect.x, maxRight - item.rect.w)) : item.rect.x;
                        const auto selectedRc = D2D1::RectF((pos + 1.5f) * s, (item.rect.y + yOff) * s,
                            (pos + item.rect.w - 1.5f) * s, (item.rect.y + item.rect.h + yOff) * s);
                        const auto face=D2D1::RectF(selectedRc.left,selectedRc.top+1.6f*s,
                                                   selectedRc.right,selectedRc.bottom-1.6f*s);
                        LiquidGlass::lens::Fill(ctx,LiquidGlass::lens::Expand(face,.6f*s,.7f*s),7.8f*s,
                                                D2D1::ColorF(0x181d2f,.13f));
                        LiquidGlass::lens::Fill(ctx,face,7.25f*s,m_theme.dark ? D2D1::ColorF(0x62646c)
                                                                             : D2D1::ColorF(0xffffff));
                        break;
                    }
                }
                const bool sel = (GetSegmentSelected(c.id) == c.segmentIndex);
                const D2D1_RECT_F sr =
                    D2D1::RectF((c.rect.x + 1.5f) * s, (c.rect.y + yOff) * s, (c.rect.x + c.rect.w - 1.5f) * s,
                                (c.rect.y + c.rect.h + yOff) * s);
                if (!sel && hov) {
                    LiquidGlass::lens::Fill(ctx, sr, 11.0f * s, m_theme.dark ? D2D1::ColorF(1, 1, 1, 0.11f)
                                                                             : D2D1::ColorF(0.1f, 0.2f, 0.3f, 0.07f));
                }
                if (m_centerFmt) {
                    ID2D1SolidColorBrush* lblBr = (sel && m_theme.dark) ? whiteB.get() : textB.get();
                    ctx->DrawTextW(c.label.c_str(), static_cast<UINT32>(c.label.size()), m_centerFmt.get(), sr, lblBr);
                }
            } else if (c.kind == ControlKind::TextInput) {
                const bool focused = (m_focusedInputId == c.id);
                if (m_labelFmt) {
                    const D2D1_RECT_F lblRc =
                        c.multiline
                            ? D2D1::RectF((c.rect.x + 14.0f) * s, (c.rect.y + 8.0f + yOff) * s,
                                          (c.interactiveRect.x - 6.0f) * s, (c.rect.y + 34.0f + yOff) * s)
                            : D2D1::RectF((c.rect.x + 14.0f) * s, (c.rect.y + yOff) * s,
                                          (c.interactiveRect.x - 6.0f) * s, (c.rect.y + c.rect.h + yOff) * s);
                    ctx->DrawTextW(c.label.c_str(), static_cast<UINT32>(c.label.size()), m_labelFmt.get(),
                                   lblRc, textB.get());
                }
                const D2D1_RECT_F boxRc = D2D1::RectF(
                    c.interactiveRect.x * s, (c.interactiveRect.y + yOff) * s,
                    (c.interactiveRect.x + c.interactiveRect.w) * s,
                    (c.interactiveRect.y + c.interactiveRect.h + yOff) * s);
                ctx->FillRoundedRectangle(D2D1::RoundedRect(boxRc, 7.5f * s, 7.5f * s), inputBg.get());
                if (focused) ctx->DrawRoundedRectangle(D2D1::RoundedRect(boxRc, 7.5f * s, 7.5f * s),
                                                        accentB.get(), 1.5f * s);
                const std::wstring rawVal = GetTextInputValue(c.id);
                IDWriteTextFormat* drawFmt = m_editFmt ? m_editFmt.get() : m_labelFmt.get();
                if (drawFmt && m_gfx && m_gfx->DWriteFactory()) {
                    const float padV = c.multiline ? (6.0f * s) : (2.0f * s);
                    const D2D1_RECT_F txtRc = D2D1::RectF(
                        boxRc.left + 9.0f * s, boxRc.top + padV, boxRc.right - 9.0f * s, boxRc.bottom - padV);
                    if (focused) {
                        const std::wstring dispVal =
                            c.secretMask ? std::wstring(rawVal.size(), L'•') : rawVal;
                        m_lastCaretRes = text_edit::DrawEditableText(
                            ctx, m_gfx->DWriteFactory(), drawFmt, txtRc, dispVal, c.placeholder, m_editState,
                            true, m_caretBlinkOn, c.multiline, m_theme.dark, s, textB.get(), secB.get());
                    } else {
                        text_edit::TextEditState idleSt{};
                        std::wstring shown = rawVal;
                        if (c.secretMask && !shown.empty()) {
                            shown.assign(std::min<size_t>(shown.size(), 18), L'•');
                        }
                        text_edit::DrawEditableText(
                            ctx, m_gfx->DWriteFactory(), drawFmt, txtRc, shown, c.placeholder, idleSt,
                            false, false, c.multiline, m_theme.dark, s, textB.get(), secB.get());
                    }
                }
            } else if (c.kind == ControlKind::WallpaperTile && m_wallpaperMgr) {
                const float tileTopVis = c.rect.y + yOff;
                const float tileBotVis = c.rect.y + c.rect.h + yOff;
                if (tileBotVis < kSettingsHeaderH - 16.0f || tileTopVis > m_panelH + 16.0f) continue;

                const D2D1_RECT_F tr =
                    D2D1::RectF(c.rect.x * s, tileTopVis * s, (c.rect.x + c.rect.w) * s, tileBotVis * s);
                const D2D1_ROUNDED_RECT trr = D2D1::RoundedRect(tr, 12.0f * s, 12.0f * s);
                ctx->FillRoundedRectangle(trr, cardBg.get());

                if (wpEntriesCache.empty()) {
                    wpEntriesCache = m_wallpaperMgr->EntriesMeta();
                }
                const bool validWp =
                    (c.segmentIndex >= 0 && static_cast<size_t>(c.segmentIndex) < wpEntriesCache.size());
                const bool fixed = m_config.wallpaperMode == L"fixed" && !m_config.fixedWallpaperPath.empty();
                const bool sel = validWp && m_config.wallpaperMode != L"off" &&
                    (fixed ? _wcsicmp(m_config.fixedWallpaperPath.c_str(), wpEntriesCache[c.segmentIndex].path.c_str()) == 0
                           : m_config.wallpaperIndex == c.segmentIndex);
                const bool isCloud = validWp && wpEntriesCache[c.segmentIndex].isCloud;
                const bool isDl = validWp && wpEntriesCache[c.segmentIndex].isDownloaded;
                const bool isIng = validWp && wpEntriesCache[c.segmentIndex].isDownloading;
                const bool isNewWp = validWp && wpEntriesCache[c.segmentIndex].isNew;
                const int dlPct = validWp ? wpEntriesCache[c.segmentIndex].downloadProgress : 0;
                const std::wstring wpId = validWp ? wpEntriesCache[c.segmentIndex].id : c.subtitle;

                ID2D1Bitmap1* cachedGpuBmp = nullptr;
                const std::wstring cacheKey = validWp && !wpEntriesCache[c.segmentIndex].path.empty()
                    ? wpEntriesCache[c.segmentIndex].path : (wpId.empty() ? std::to_wstring(c.segmentIndex) : wpId);
                auto itCache = m_wpThumbGpuCache.find(cacheKey);
                if (itCache != m_wpThumbGpuCache.end() && itCache->second) {
                    cachedGpuBmp = itCache->second.get();
                } else {
                    IconBitmap thumb = m_wallpaperMgr->GetThumbnail(static_cast<size_t>(c.segmentIndex));
                    if (!thumb.Empty()) {
                        winrt::com_ptr<ID2D1Bitmap1> tbmp;
                        if (SUCCEEDED(ctx->CreateBitmap(D2D1::SizeU(static_cast<UINT32>(thumb.width),
                                                                    static_cast<UINT32>(thumb.height)),
                                                        thumb.bgra.data(), static_cast<UINT32>(thumb.width) * 4,
                                                        bmpProps, tbmp.put())) &&
                            tbmp) {
                            cachedGpuBmp = tbmp.get();
                            m_wpThumbGpuCache[cacheKey] = std::move(tbmp);
                        }
                    }
                }
                if (cachedGpuBmp) {
                    const D2D1_SIZE_U bsz = cachedGpuBmp->GetPixelSize();
                    if (bsz.width > 0 && bsz.height > 0) {
                        winrt::com_ptr<ID2D1BitmapBrush1> bb;
                        if (SUCCEEDED(ctx->CreateBitmapBrush(cachedGpuBmp, bb.put())) && bb) {
                            bb->SetTransform(
                                D2D1::Matrix3x2F::Scale((tr.right - tr.left) / static_cast<float>(bsz.width),
                                                        (tr.bottom - tr.top) / static_cast<float>(bsz.height)) *
                                D2D1::Matrix3x2F::Translation(tr.left, tr.top));
                            bb->SetInterpolationMode1(D2D1_INTERPOLATION_MODE_HIGH_QUALITY_CUBIC);
                            ctx->FillRoundedRectangle(trr, bb.get());
                        }
                    }
                }

                const D2D1_RECT_F capRc =
                    D2D1::RectF(tr.left + 4.0f * s, tr.bottom - 24.0f * s, tr.right - 4.0f * s,
                                tr.bottom - 4.0f * s);
                ctx->FillRoundedRectangle(D2D1::RoundedRect(capRc, 7.0f * s, 7.0f * s), darkPillB.get());
                if (m_smallCenterFmt) {
                    ctx->DrawTextW(c.label.c_str(), static_cast<UINT32>(c.label.size()), m_smallCenterFmt.get(),
                                   capRc, whiteB.get());
                }

                if (isIng) {
                    const D2D1_RECT_F barBg =
                        D2D1::RectF(tr.left + 6.0f * s, capRc.top - 7.0f * s, tr.right - 6.0f * s,
                                    capRc.top - 2.5f * s);
                    ctx->FillRoundedRectangle(D2D1::RoundedRect(barBg, 2.2f * s, 2.2f * s), darkPillB.get());
                    const float fw = std::max(8.0f * s, (barBg.right - barBg.left) *
                                                            mathx::Clamp(dlPct / 100.0f, 0.04f, 1.0f));
                    const D2D1_RECT_F barFg = D2D1::RectF(barBg.left, barBg.top, barBg.left + fw, barBg.bottom);
                    ctx->FillRoundedRectangle(D2D1::RoundedRect(barFg, 2.2f * s, 2.2f * s), accentB.get());
                }

                {
                    float badgeX = tr.left + 6.0f * s;
                    if (isNewWp) {
                        const D2D1_RECT_F newRc =
                            D2D1::RectF(badgeX, tr.top + 6.0f * s, badgeX + 38.0f * s, tr.top + 23.0f * s);
                        ctx->FillRoundedRectangle(D2D1::RoundedRect(newRc, 6.0f * s, 6.0f * s), redB.get());
                        if (m_smallCenterFmt) {
                            const wchar_t* newTxt = L"Nuevo";
                            ctx->DrawTextW(newTxt, static_cast<UINT32>(wcslen(newTxt)), m_smallCenterFmt.get(), newRc, whiteB.get());
                        }
                        badgeX += 42.0f * s;
                    }
                    std::wstring stLabel;
                    if (isIng) stLabel = L"↓ " + std::to_wstring(dlPct) + L"%";
                    else if (isCloud) stLabel = isDl ? L"✓ 4K listo" : L"☁ Descargar 4K";
                    else stLabel = L"Fondos locales";
                    const float stW = (isIng ? 52.0f : 64.0f) * s;
                    const D2D1_RECT_F stRc =
                        D2D1::RectF(badgeX, tr.top + 6.0f * s, badgeX + stW, tr.top + 23.0f * s);
                    ctx->FillRoundedRectangle(
                        D2D1::RoundedRect(stRc, 6.0f * s, 6.0f * s),
                        isIng ? accentB.get() : (isDl ? greenB.get() : darkPillB.get()));
                    if (m_smallCenterFmt) {
                        ctx->DrawTextW(stLabel.c_str(), static_cast<UINT32>(stLabel.size()),
                                       m_smallCenterFmt.get(), stRc, whiteB.get());
                    }
                }

                const bool rotChecked =
                    !wpId.empty() &&
                    std::find(m_config.wallpaperRotateSelectedIds.begin(),
                              m_config.wallpaperRotateSelectedIds.end(), wpId) !=
                        m_config.wallpaperRotateSelectedIds.end();
                const D2D1_RECT_F tagRc =
                    D2D1::RectF(tr.right - 58.0f * s, tr.top + 6.0f * s,
                                tr.right - 6.0f * s, tr.top + 23.0f * s);
                ctx->FillRoundedRectangle(D2D1::RoundedRect(tagRc, 6.0f * s, 6.0f * s),
                                          rotChecked ? accentB.get() : darkPillB.get());
                if (m_smallCenterFmt) {
                    const wchar_t* tagTxt = rotChecked ? L"☑ Rotar" : L"☐ Rotar";
                    ctx->DrawTextW(tagTxt, static_cast<UINT32>(wcslen(tagTxt)), m_smallCenterFmt.get(),
                                   tagRc, whiteB.get());
                }
                ctx->DrawRoundedRectangle(trr, sel ? accentB.get() : (hov ? whiteB.get() : outerB.get()),
                                          (sel ? 2.6f : (hov ? 1.6f : 1.0f)) * s);
            } else if (c.kind == ControlKind::ActionBtn) {
                const D2D1_RECT_F br =
                    D2D1::RectF(c.rect.x * s, (c.rect.y + yOff) * s, (c.rect.x + c.rect.w) * s,
                                (c.rect.y + c.rect.h + yOff) * s);
                if (c.id >= kCtrlSearchHitBase && c.id < kCtrlSearchHitBase + 64) {
                    if (m_focusedInputId==kCtrlInputSettingsSearch && c.id==kCtrlSearchHitBase+m_searchSelection) {
                        LiquidGlass::lens::Fill(ctx,br,9*s,D2D1::ColorF(0x0879ec,m_theme.dark?.27f:.10f));
                        LiquidGlass::lens::Fill(ctx,D2D1::RectF(br.left+1*s,br.top+11*s,br.left+4*s,br.bottom-11*s),
                                                1.5f*s,blue);
                    } else if (hov) {
                        ctx->FillRoundedRectangle(D2D1::RoundedRect(br, 8.0f * s, 8.0f * s), btnHover.get());
                    }
                    const float iSz = 24.0f * s;
                    const float ix = br.left + 10.0f * s;
                    const float iy = (br.top + br.bottom - iSz) * 0.5f;
                    DrawMacSettingsBadgeIcon(ctx, c.segmentIndex, D2D1::RectF(ix, iy, ix + iSz, iy + iSz), s);
                    if (m_labelFmt) {
                        ctx->DrawTextW(c.label.c_str(), static_cast<UINT32>(c.label.size()), m_labelFmt.get(),
                                       D2D1::RectF(ix + iSz + 12.0f * s, br.top + 4.0f * s, br.right - 28.0f * s,
                                                   br.top + 24.0f * s),
                                       textB.get());
                    }
                    if (m_subFmt && !c.subtitle.empty()) {
                        ctx->DrawTextW(c.subtitle.c_str(), static_cast<UINT32>(c.subtitle.size()), m_subFmt.get(),
                                       D2D1::RectF(ix + iSz + 12.0f * s, br.top + 23.0f * s, br.right - 28.0f * s,
                                                   br.bottom - 3.0f * s),
                                       secB.get());
                    }
                    if (m_centerFmt) {
                        ctx->DrawTextW(L"›", static_cast<UINT32>(wcslen(L"›")), m_centerFmt.get(),
                                       D2D1::RectF(br.right - 24.0f * s, br.top, br.right - 6.0f * s, br.bottom),
                                       secB.get());
                    }
                } else {
                    LiquidGlass::DrawGlassPill(ctx,br,std::min(10.f*s,(br.bottom-br.top)*.42f),hov,c.primary,
                                               blue,m_theme.dark,s,hov && holding);
                    if (m_centerFmt) {
                        ctx->DrawTextW(c.label.c_str(), static_cast<UINT32>(c.label.size()), m_centerFmt.get(), br,
                                       c.disabled ? secB.get() : (c.primary ? whiteB.get() : textB.get()));
                    }
                }
            }
        }

        if (m_maxScrollDip > 2.0f) {
            const float trackTop = (kSettingsHeaderH + 10.0f) * s;
            const float trackH = std::max(1.0f * s, hPx - (kSettingsHeaderH + 22.0f) * s);
            const float viewH = std::max(100.0f, m_panelH - kSettingsHeaderH);
            const float thumbRatio = viewH / (viewH + m_maxScrollDip);
            const float thumbH = std::max(36.0f * s, trackH * thumbRatio);
            const float thumbY =
                trackTop + (trackH - thumbH) * mathx::Clamp(m_scrollDip / m_maxScrollDip, 0.0f, 1.0f);
            const float thumbW = m_draggingScrollbar ? 6.0f * s : 5.0f * s;
            ctx->FillRoundedRectangle(
                D2D1::RoundedRect(
                    D2D1::RectF(wPx - (4.5f * s + thumbW), thumbY, wPx - 4.5f * s, thumbY + thumbH),
                    thumbW * 0.5f, thumbW * 0.5f),
                m_draggingScrollbar ? secB.get() : trackB.get());
        }

        ctx->PopAxisAlignedClip();
        if (pushedShellClip) {
            ctx->PopLayer();
        }
        LiquidGlass::DrawGlassShell(ctx, D2D1::RectF(0.0f, 0.0f, wPx, hPx), rPx, m_theme.dark, s);
    });
}

static float ComputeSettingsScrollFromLocalY(float ly, float panelH, float maxScrollDip) {
    if (maxScrollDip <= 2.0f) return 0.0f;
    const float trackTop = kSettingsHeaderH + 10.0f;
    const float trackH = std::max(1.0f, panelH - (kSettingsHeaderH + 22.0f));
    const float viewH = std::max(100.0f, panelH - kSettingsHeaderH);
    const float thumbRatio = viewH / (viewH + maxScrollDip);
    const float thumbH = std::max(36.0f, trackH * thumbRatio);
    const float span = std::max(1.0f, trackH - thumbH);
    const float t = mathx::Clamp((ly - trackTop - thumbH * 0.5f) / span, 0.0f, 1.0f);
    return t * maxScrollDip;
}

LRESULT CALLBACK SettingsWindow::WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    SettingsWindow* self = nullptr;
    if (msg == WM_NCCREATE) {
        auto* cs = reinterpret_cast<CREATESTRUCTW*>(lParam);
        self = static_cast<SettingsWindow*>(cs->lpCreateParams);
        SetWindowLongPtrW(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(self));
    } else {
        self = reinterpret_cast<SettingsWindow*>(GetWindowLongPtrW(hwnd, GWLP_USERDATA));
    }
    return self ? self->HandleMessage(hwnd, msg, wParam, lParam) : DefWindowProcW(hwnd, msg, wParam, lParam);
}

LRESULT SettingsWindow::HandleMessage(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    if (msg == kMsgSettingsAsyncResult) {
        DrainUiTasks();
        return 0;
    }

    switch (msg) {
        // 关键防卡死修复：拦截 WM_CLOSE 与系统菜单关闭/最小化指令，防止 DefWindowProc 销毁 m_hwnd 导致窗口永久失灵！
        case WM_CLOSE:
            Hide();
            return 0;

        case WM_SYSCOMMAND:
            if ((wParam & 0xFFF0) == SC_CLOSE) {
                Hide();
                return 0;
            }
            if ((wParam & 0xFFF0) == SC_MINIMIZE) {
                Minimize();
                return 0;
            }
            break;

        case WM_NCDESTROY:
            if (m_asyncBridge) {
                std::lock_guard<std::mutex> lk(m_asyncBridge->mu);
                m_asyncBridge->hwnd = nullptr;
            }
            m_hwnd = nullptr;
            return 0;

        case WM_SIZE:
            if (wParam == SIZE_RESTORED && m_visible) {
                const bool refit=UpdatePanelHeightForMonitor(MonitorFromWindow(hwnd, MONITOR_DEFAULTTONEAREST));
                BuildLayout();
                m_glass.ConfigureCard(m_panelW, m_panelH, m_shadowPad, kSettingsCorner, m_dpiScale, m_theme, 32.0f,
                                      LiquidGlass::ContentTint(m_theme.dark));
                if (refit) RecreateTextFormats();
                RedrawContent();
            }
            break;

        case WM_SETTINGCHANGE:
            if (wParam!=SPI_SETWORKAREA) break;
            [[fallthrough]];
        case WM_DISPLAYCHANGE:
        case WM_DPICHANGED: {
            if (!m_visible || IsIconic(hwnd)) break;
            const RECT* suggested=msg==WM_DPICHANGED ? reinterpret_cast<const RECT*>(lParam) : nullptr;
            RECT wr{};
            GetWindowRect(hwnd,&wr);
            if (suggested) wr=*suggested;
            const HMONITOR mon=MonitorFromRect(&wr,MONITOR_DEFAULTTONEAREST);
            const auto mi=panel_fit::Monitor(mon);
            RebuildPresentation(mon);
            const auto pos=panel_fit::Place(mi.rcWork,m_glass.WindowWidthPx(),m_glass.WindowHeightPx(),wr.left,wr.top);
            SetWindowPos(hwnd,nullptr,pos.x,pos.y,m_glass.WindowWidthPx(),m_glass.WindowHeightPx(),
                         SWP_NOACTIVATE | SWP_NOZORDER);
            return 0;
        }

        case WM_CANCELMODE:
            if (GetCapture()==hwnd) ReleaseCapture();
            [[fallthrough]];
        case WM_CAPTURECHANGED: {
            m_press={};
            m_rightPress={};
            const bool hadCaptureState =
                m_draggingWindow || m_draggingScrollbar || (m_activeSliderCtrl >= 0) || m_selectingText;
            const bool wasSlider = (m_activeSliderCtrl >= 0);
            m_draggingWindow = false;
            m_draggingScrollbar = false;
            m_activeSliderCtrl = -1;
            m_selectingText = false;
            if (wasSlider && m_callbacks.onConfigChanged) {
                m_callbacks.onConfigChanged(m_config, true);
            }
            if (hadCaptureState && m_visible && !IsIconic(hwnd)) {
                RedrawContent();
            }
            return 0;
        }

        case WM_SETFOCUS:
            if (m_focusedInputId != 0) {
                ResetCaretBlink();
                RedrawContent();
            }
            return 0;

        case WM_KILLFOCUS:
            m_press={};
            m_rightPress={};
            m_pendingHighSurrogate = 0;
            FlushPendingTextCommit();
            if (m_recordingHotkeySlot >= 0) {
                m_recordingHotkeySlot = -1;
                BuildLayout();
                RedrawContent();
            }
            if (m_focusedInputId != 0) {
                m_editState.imeComp.clear();
                m_selectingText = false;
                m_caretBlinkOn = false;
                KillTimer(hwnd, kTimerSettingsCaret);
                RedrawContent();
            }
            return 0;

        case WM_TIMER:
            if (wParam == kTimerLensTravel) {
                const bool visible = m_visible && !IsIconic(hwnd);
                if (!visible || !m_lensTravel.Running(GetTickCount64()) || mac_hig::a11y::ReducedMotion()) {
                    KillTimer(hwnd, kTimerLensTravel);
                    m_lensTravel = {};
                }
                if (visible) RedrawContent();
                return 0;
            }
            if (wParam == kTimerTextCommitDebounce) {
                FlushPendingTextCommit();
                return 0;
            }
            if (wParam == kTimerSettingsCaret && m_visible && m_focusedInputId != 0) {
                m_caretBlinkOn = !m_caretBlinkOn;
                RedrawContent();
                return 0;
            }
            break;

        case WM_IME_SETCONTEXT:
            return DefWindowProcW(hwnd,msg,wParam,query_ime::InlineContext(lParam));

        case WM_IME_STARTCOMPOSITION: {
            SyncFocusedImePos();
            if (m_focusedInputId != 0) return 0;
            break;
        }

        case WM_IME_COMPOSITION: {
            if (m_focusedInputId != 0) {
                if (HIMC himc = ImmGetContext(hwnd)) {
                    if (lParam & GCS_COMPSTR) {
                        const LONG bytes = ImmGetCompositionStringW(himc, GCS_COMPSTR, nullptr, 0);
                        if (bytes > 0) {
                            std::wstring comp(static_cast<size_t>(bytes) / sizeof(wchar_t), L'\0');
                            ImmGetCompositionStringW(himc, GCS_COMPSTR, comp.data(), static_cast<DWORD>(bytes));
                            while (!comp.empty() && comp.back() == L'\0') comp.pop_back();
                            m_editState.imeComp = std::move(comp);
                        } else {
                            m_editState.imeComp.clear();
                        }
                        ResetCaretBlink();
                        RedrawContent();
                        SyncFocusedImePos();
                    }
                    if (lParam & GCS_RESULTSTR) {
                        m_editState.imeComp.clear();
                    }
                    ImmReleaseContext(hwnd, himc);
                }
            }
            break;
        }

        case WM_IME_ENDCOMPOSITION: {
            if (m_focusedInputId != 0 && !m_editState.imeComp.empty()) {
                m_editState.imeComp.clear();
                RedrawContent();
            }
            break;
        }

        case WM_SYSKEYDOWN: {
            if (m_recordingHotkeySlot<0 && (lParam&(1LL<<29)) && (wParam==VK_LEFT || wParam==VK_RIGHT) &&
                (!m_focusedInputId || m_editState.imeComp.empty())) {
                BrowseSettings(wParam==VK_RIGHT);
                return 0;
            }
            if (m_recordingHotkeySlot >= 0) {
                HandleHotkeyRecordKey(wParam);
                return 0;
            }
            break;
        }

        case WM_SYSCHAR: {
            if (m_recordingHotkeySlot >= 0) {
                return 0;
            }
            break;
        }

        case WM_KEYDOWN: {
            if (m_recordingHotkeySlot >= 0) {
                HandleHotkeyRecordKey(wParam);
                return 0;
            }
            const bool ctrl = (GetKeyState(VK_CONTROL) & 0x8000) != 0;
            const bool shift = (GetKeyState(VK_SHIFT) & 0x8000) != 0;
            if (m_focusedInputId && !m_editState.imeComp.empty()) break;
            if (ctrl && wParam=='F') {
                FocusTextInput(kCtrlInputSettingsSearch,true);
                text_edit::SelectAll(m_settingsSearchDraft,m_editState);
                RedrawContent();
                SyncFocusedImePos();
                return 0;
            }
            if (ctrl && wParam>='0' && wParam<='9') {
                NavigateSettings(wParam=='0'?9:static_cast<int>(wParam-'1'));
                return 0;
            }
            if (ctrl && wParam==VK_TAB) {
                NavigateSettings((m_activeTab+(shift?kTabCount-1:1))%kTabCount);
                return 0;
            }
            if (m_focusedInputId==kCtrlInputSettingsSearch && !m_searchHits.empty() &&
                (wParam==VK_UP || wParam==VK_DOWN)) {
                HighlightSearchResult(m_searchSelection+(wParam==VK_UP?-1:1));
                return 0;
            }
            if (!m_focusedInputId && (wParam==VK_HOME || wParam==VK_END || wParam==VK_PRIOR || wParam==VK_NEXT ||
                                      wParam==VK_UP || wParam==VK_DOWN)) {
                const float step=(wParam==VK_PRIOR || wParam==VK_NEXT) ? m_panelH-kSettingsHeaderH-36.f : 42.f;
                m_scrollDip=(wParam==VK_HOME)?0.f:(wParam==VK_END)?m_maxScrollDip:
                    std::clamp(m_scrollDip+((wParam==VK_PRIOR || wParam==VK_UP)?-step:step),0.f,m_maxScrollDip);
                RedrawContent();
                return 0;
            }
            if (wParam == VK_ESCAPE) {
                if (!m_settingsSearchDraft.empty()) {
                    EndSettingsSearch();
                    BuildLayout();
                    RedrawContent();
                } else if (m_focusedInputId != 0) {
                    BlurTextInput();
                    RedrawContent();
                } else {
                    Hide();
                }
                return 0;
            }
            if (wParam == 'V' && ctrl && m_activeTab == 9 &&
                (IsClipboardFormatAvailable(CF_BITMAP) || IsClipboardFormatAvailable(CF_HDROP))) {
                const bool hasText = IsClipboardFormatAvailable(CF_UNICODETEXT) != FALSE;
                const bool preferTextPaste = (m_focusedInputId != 0 && hasText);
                if (!preferTextPaste) {
                    if (m_bugAttachments.size() >= 3) {
                        m_bugLocalHint = L"最多支持附带 3 张截图（可先清空再添加）";
                        BuildLayout();
                        RedrawContent();
                        return 0;
                    }
                    BugImageAttachment att;
                    if (BugReportService::LoadImageAttachmentFromClipboard(att)) {
                        m_bugAttachments.push_back(std::move(att));
                        m_bugAttachGpus.clear();
                        m_bugLocalHint = L"✅ 已从剪贴板粘贴截图 (" +
                                         std::to_wstring(m_bugAttachments.size()) + L"/3)";
                        BuildLayout();
                        RedrawContent();
                        return 0;
                    }
                    // 非有效图片附件时回落到下方焦点文本框粘贴逻辑
                }
            }
            if (m_focusedInputId != 0) {
                const ControlItem* focusedCtrl = FindControlById(m_focusedInputId);
                const bool isMultiline = (focusedCtrl && focusedCtrl->multiline);
                const size_t maxLen = (m_focusedInputId == kCtrlInputBugDesc) ? 1600 : 220;
                std::wstring cur = GetTextInputValue(m_focusedInputId);
                m_editState.Clamp(cur.size());

                if (wParam == VK_TAB) {
                    // Tab 顺次切换同页下一个输入框（Shift+Tab 切换上一个）
                    std::vector<int> inputIds;
                    for (const auto& it : m_controls) {
                        if (it.kind == ControlKind::TextInput) inputIds.push_back(it.id);
                    }
                    if (inputIds.size() > 1) {
                        auto itPos = std::find(inputIds.begin(), inputIds.end(), m_focusedInputId);
                        if (itPos != inputIds.end()) {
                            size_t idx = static_cast<size_t>(itPos - inputIds.begin());
                            idx = shift ? ((idx + inputIds.size() - 1) % inputIds.size())
                                        : ((idx + 1) % inputIds.size());
                            FocusTextInput(inputIds[idx], false);
                            RedrawContent();
                            SyncFocusedImePos();
                            return 0;
                        }
                    }
                    BlurTextInput();
                    RedrawContent();
                    return 0;
                }
                if (wParam == VK_RETURN) {
                    if (isMultiline) {
                        if (text_edit::InsertText(cur, m_editState, L"\n", maxLen)) {
                            SetTextInputValue(m_focusedInputId, cur, false);
                        }
                        ResetCaretBlink();
                        RedrawContent();
                        SyncFocusedImePos();
                    } else if (m_focusedInputId == kCtrlInputWeatherCity) {
                        const std::wstring targetCity = m_weatherCityDraft;
                        BlurTextInput();
                        ApplyWeatherCitySearch(targetCity);
                    } else if (m_focusedInputId == kCtrlInputSettingsSearch) {
                        if (!m_searchHits.empty()) {
                            JumpToSearchResult(m_searchHits[static_cast<size_t>(m_searchSelection)]);
                        } else {
                            BlurTextInput();
                            RedrawContent();
                        }
                    } else if (m_focusedInputId == kCtrlInputMuteApp) {
                        const std::wstring item = Str::Trim(m_muteAppDraft);
                        BlurTextInput();
                        if (!item.empty()) {
                            if (!notif_layout::MatchesMutedNotificationApp(item, item, item,
                                                                           m_config.notificationMutedApps)) {
                                m_config.notificationMutedApps.push_back(item);
                            }
                            m_muteAppDraft.clear();
                            if (m_callbacks.onConfigChanged) m_callbacks.onConfigChanged(m_config, true);
                            BuildLayout();
                        }
                        RedrawContent();
                    } else {
                        BlurTextInput();
                        RedrawContent();
                    }
                    return 0;
                }
                if (ctrl && wParam == 'A') {
                    text_edit::SelectAll(cur, m_editState);
                    ResetCaretBlink();
                    RedrawContent();
                    return 0;
                }
                if (ctrl && (wParam == 'C' || wParam == 'X')) {
                    if (focusedCtrl && focusedCtrl->secretMask) {
                        return 0;
                    }
                    if (m_editState.HasSelection()) {
                        const std::wstring sel = text_edit::GetSelectedText(cur, m_editState);
                        if (sel.empty() || !clipboard_io::WriteText(hwnd, sel)) {
                            MessageBeep(MB_ICONWARNING);
                            return 0;
                        }
                        if (wParam == 'X' && text_edit::DeleteSelection(cur, m_editState)) {
                            SetTextInputValue(m_focusedInputId, cur, false);
                            ResetCaretBlink();
                            RedrawContent();
                            SyncFocusedImePos();
                        }
                    }
                    return 0;
                }
                if (wParam == VK_LEFT) {
                    text_edit::MoveLeft(cur, m_editState, shift);
                    ResetCaretBlink();
                    RedrawContent();
                    SyncFocusedImePos();
                    return 0;
                }
                if (wParam == VK_RIGHT) {
                    text_edit::MoveRight(cur, m_editState, shift);
                    ResetCaretBlink();
                    RedrawContent();
                    SyncFocusedImePos();
                    return 0;
                }
                if ((wParam == VK_UP || wParam == VK_DOWN) && isMultiline && focusedCtrl) {
                    IDWriteTextFormat* drawFmt = m_editFmt ? m_editFmt.get() : m_labelFmt.get();
                    if (m_gfx && m_gfx->DWriteFactory() && drawFmt) {
                        const float layoutW = std::max(24.0f, (focusedCtrl->interactiveRect.w - 18.0f) * m_dpiScale);
                        text_edit::MoveVertical(m_gfx->DWriteFactory(), drawFmt, cur, m_editState, layoutW,
                                                wParam == VK_UP ? -1 : 1, shift);
                    }
                    ResetCaretBlink();
                    RedrawContent();
                    SyncFocusedImePos();
                    return 0;
                }
                if (wParam == VK_HOME) {
                    text_edit::MoveHome(cur, m_editState, shift, isMultiline);
                    ResetCaretBlink();
                    RedrawContent();
                    SyncFocusedImePos();
                    return 0;
                }
                if (wParam == VK_END) {
                    text_edit::MoveEnd(cur, m_editState, shift, isMultiline);
                    ResetCaretBlink();
                    RedrawContent();
                    SyncFocusedImePos();
                    return 0;
                }
                if (wParam == VK_DELETE) {
                    if (text_edit::DeleteForward(cur, m_editState)) {
                        SetTextInputValue(m_focusedInputId, cur, false);
                    }
                    ResetCaretBlink();
                    RedrawContent();
                    SyncFocusedImePos();
                    return 0;
                }
                if (wParam == VK_BACK) {
                    if (ctrl) {
                        // Ctrl+Backspace：删除光标前一个词段（不再无提示清空整框）
                        if (m_editState.HasSelection()) {
                            text_edit::DeleteSelection(cur, m_editState);
                        } else if (m_editState.caret > 0) {
                            size_t p = m_editState.caret;
                            while (p > 0 && (cur[p - 1] == L' ' || cur[p - 1] == L'\n')) --p;
                            while (p > 0 && cur[p - 1] != L' ' && cur[p - 1] != L'\n') --p;
                            cur.erase(p, m_editState.caret - p);
                            m_editState.caret = p;
                            m_editState.anchor = p;
                        }
                        SetTextInputValue(m_focusedInputId, cur, false);
                    } else if (text_edit::Backspace(cur, m_editState)) {
                        SetTextInputValue(m_focusedInputId, cur, false);
                    }
                    ResetCaretBlink();
                    RedrawContent();
                    SyncFocusedImePos();
                    return 0;
                }
                if (wParam == 'V' && ctrl) {
                    {
                        const auto piece = clipboard_io::ReadText(hwnd, maxLen, isMultiline ? clipboard_io::TextMode::Multiline : clipboard_io::TextMode::Spaces);
                        if (!piece.empty() && text_edit::InsertText(cur, m_editState, piece, maxLen)) {
                            SetTextInputValue(m_focusedInputId, cur, false);
                            ResetCaretBlink();
                            RedrawContent();
                            SyncFocusedImePos();
                        }
                    }
                    return 0;
                }
            }
            break;
        }

        case WM_CHAR: {
            if (m_focusedInputId != 0) {
                const wchar_t ch = static_cast<wchar_t>(wParam);
                const size_t maxLen = (m_focusedInputId == kCtrlInputBugDesc) ? 1600 : 220;
                if (text_edit::IsHighSurrogate(ch)) {
                    m_pendingHighSurrogate = ch;
                    return 0;
                }
                std::wstring piece;
                if (text_edit::IsLowSurrogate(ch)) {
                    if (m_pendingHighSurrogate != 0) {
                        piece.push_back(m_pendingHighSurrogate);
                        piece.push_back(ch);
                        m_pendingHighSurrogate = 0;
                    } else {
                        return 0;
                    }
                } else {
                    m_pendingHighSurrogate = 0;
                    if (ch >= 32 && ch != 127) {
                        piece.push_back(ch);
                    }
                }
                if (!piece.empty()) {
                    m_editState.imeComp.clear();
                    std::wstring cur = GetTextInputValue(m_focusedInputId);
                    if (text_edit::InsertText(cur, m_editState, piece, maxLen)) {
                        SetTextInputValue(m_focusedInputId, cur, false);
                        ResetCaretBlink();
                        RedrawContent();
                        SyncFocusedImePos();
                    }
                }
                return 0;
            }
            m_pendingHighSurrogate = 0;
            break;
        }

        case WM_MOUSEWHEEL: {
            if (m_activeSliderCtrl>=0 || m_draggingScrollbar || m_draggingWindow || m_selectingText) return 0;
            if (m_maxScrollDip > 0.5f) {
                m_press={};
                m_rightPress={};
                if (GetCapture()==hwnd) ReleaseCapture();
                const int delta = GET_WHEEL_DELTA_WPARAM(wParam);
                m_scrollDip = mathx::Clamp(m_scrollDip - static_cast<float>(delta) * 0.45f, 0.0f, m_maxScrollDip);
                RedrawContent();
            }
            return 0;
        }

        case WM_MOUSEMOVE: {
            const float dipX = static_cast<float>(GET_X_LPARAM(lParam)) / m_dpiScale;
            const float dipY = static_cast<float>(GET_Y_LPARAM(lParam)) / m_dpiScale;
            if (m_selectingText && m_focusedInputId != 0) {
                if (const ControlItem* ci = FindControlById(m_focusedInputId)) {
                    IDWriteTextFormat* drawFmt = m_editFmt ? m_editFmt.get() : m_labelFmt.get();
                    if (drawFmt && m_gfx && m_gfx->DWriteFactory()) {
                        const float lx = dipX - m_shadowPad;
                        const float ly = dipY - m_shadowPad + (ci->fixedSidebar ? 0.0f : m_scrollDip);
                        const float padV = ci->multiline ? 6.0f : 2.0f;
                        const float padL = (ci->id == kCtrlInputSettingsSearch) ? 25.0f : 9.0f;
                        const float padR = (ci->id == kCtrlInputSettingsSearch) ? 26.0f : 9.0f;
                        const float relX = std::max(0.0f, (lx - (ci->interactiveRect.x + padL)) * m_dpiScale +
                                                              (ci->multiline ? 0.0f : m_editState.scrollX));
                        const float relY = std::max(0.0f, (ly - (ci->interactiveRect.y + padV)) * m_dpiScale +
                                                              (ci->multiline ? m_editState.scrollY : 0.0f));
                        const std::wstring cur = GetTextInputValue(m_focusedInputId);
                        const std::wstring hitText =
                            ci->secretMask ? std::wstring(cur.size(), L'•') : cur;
                        m_editState.caret = text_edit::HitTestCaretIndex(
                            m_gfx->DWriteFactory(), drawFmt, hitText,
                            std::max(16.0f, (ci->interactiveRect.w - padL - padR) * m_dpiScale),
                            std::max(16.0f, (ci->interactiveRect.h - padV * 2.0f) * m_dpiScale),
                            relX, relY, ci->multiline);
                        ResetCaretBlink();
                        RedrawContent();
                    }
                }
                SetCursor(LoadCursorW(nullptr, IDC_IBEAM));
                return 0;
            }
            if (m_draggingScrollbar) {
                if (m_maxScrollDip > 2.0f) {
                    m_scrollDip = ComputeSettingsScrollFromLocalY(dipY - m_shadowPad, m_panelH, m_maxScrollDip);
                    RedrawContent();
                }
                return 0;
            }
            if (m_draggingWindow) {
                POINT pt{};
                GetCursorPos(&pt);
                SetWindowPos(hwnd, HWND_NOTOPMOST, pt.x - m_dragWindowOffset.x, pt.y - m_dragWindowOffset.y,
                             0, 0, SWP_NOSIZE);
                return 0;
            }
            if (m_activeSliderCtrl >= 0) {
                UpdateSliderFromDipX(m_activeSliderCtrl, dipX - m_shadowPad, false);
                return 0;
            }
            TRACKMOUSEEVENT tme{sizeof(tme), TME_LEAVE, hwnd, 0};
            TrackMouseEvent(&tme);
            const float lx = dipX - m_shadowPad;
            const float ly = dipY - m_shadowPad;
            const bool inTraffic = (lx >= 8.0f && lx <= 76.0f && ly >= 8.0f && ly <= 34.0f);
            const int hit = HitTestControl(dipX, dipY);
            if (hit >= 0 && m_controls[hit].kind == ControlKind::TextInput) {
                SetCursor(LoadCursorW(nullptr, IDC_IBEAM));
            } else {
                const bool onScrollbar = (m_maxScrollDip > 2.0f && lx >= m_panelW - 18.0f &&
                                          lx <= m_panelW && ly >= kSettingsHeaderH + 4.0f && ly <= m_panelH - 10.0f);
                SetCursor(LoadCursorW(nullptr, (hit >= 0 || onScrollbar) ? IDC_HAND : IDC_ARROW));
            }
            if (hit != m_hoverCtrl || inTraffic != m_hoverTrafficGroup) {
                m_hoverCtrl = hit;
                m_hoverTrafficGroup = inTraffic;
                RedrawContent();
            }
            return 0;
        }

        case WM_MOUSELEAVE:
            if (m_hoverCtrl != -1 || m_hoverTrafficGroup) {
                m_hoverCtrl = -1;
                m_hoverTrafficGroup = false;
                RedrawContent();
            }
            return 0;

        case WM_RBUTTONDOWN: {
            m_rightPress={};
            m_press={};
            const int index=HitTestControl(static_cast<float>(GET_X_LPARAM(lParam))/m_dpiScale,
                                           static_cast<float>(GET_Y_LPARAM(lParam))/m_dpiScale);
            if (index>=0 && m_controls[index].kind==ControlKind::WallpaperTile) {
                const auto& item=m_controls[index];
                m_rightPress={item.id,item.segmentIndex,item.payload,item.subtitle};
                SetCapture(hwnd);
            }
            return 0;
        }
        case WM_RBUTTONUP: {
            const Press down=std::move(m_rightPress);
            m_rightPress={};
            if (down.id<0) return 0;
            if (GetCapture()==hwnd) ReleaseCapture();
            const float dipX = static_cast<float>(GET_X_LPARAM(lParam)) / m_dpiScale;
            const float dipY = static_cast<float>(GET_Y_LPARAM(lParam)) / m_dpiScale;
            const int hit = HitTestControl(dipX, dipY);
            if (hit >= 0 && m_controls[hit].kind == ControlKind::WallpaperTile &&
                down.id==m_controls[hit].id && down.label==m_controls[hit].subtitle &&
                down.payload==m_controls[hit].payload && !m_controls[hit].subtitle.empty()) {
                const std::wstring wpId = m_controls[hit].subtitle;
                auto& selVec = m_config.wallpaperRotateSelectedIds;
                auto it = std::find(selVec.begin(), selVec.end(), wpId);
                if (it != selVec.end()) selVec.erase(it);
                else {
                    selVec.push_back(wpId);
                    m_config.wallpaperRotateSelectionCustom = true;
                }
                if (m_callbacks.onConfigChanged) m_callbacks.onConfigChanged(m_config, true);
                BuildLayout();
                RedrawContent();
            }
            return 0;
        }

        case WM_LBUTTONDOWN: {
            m_press={};
            m_rightPress={};
            if (wParam&MK_RBUTTON) return 0;
            SetFocus(hwnd);
            const float dipX = static_cast<float>(GET_X_LPARAM(lParam)) / m_dpiScale;
            const float dipY = static_cast<float>(GET_Y_LPARAM(lParam)) / m_dpiScale;
            const float lx = dipX - m_shadowPad;
            const float ly = dipY - m_shadowPad;
            if (m_maxScrollDip > 2.0f && lx >= m_panelW - 18.0f && lx <= m_panelW &&
                ly >= kSettingsHeaderH + 4.0f && ly <= m_panelH - 10.0f) {
                BlurTextInput();
                m_draggingScrollbar = true;
                SetCapture(hwnd);
                m_scrollDip = ComputeSettingsScrollFromLocalY(ly, m_panelH, m_maxScrollDip);
                RedrawContent();
                return 0;
            }
            const int hit = HitTestControl(dipX, dipY);
            if (hit>=0 && m_controls[hit].kind!=ControlKind::Slider && m_controls[hit].kind!=ControlKind::TextInput) {
                const auto& item=m_controls[hit];
                m_press={item.id,item.segmentIndex,item.payload,item.label};
                SetCapture(hwnd);
            }
            if (hit >= 0 && (m_controls[hit].kind == ControlKind::ActionBtn ||
                             m_controls[hit].kind == ControlKind::TabBtn)) {
                m_hoverCtrl = hit;
                RedrawContent();
            }
            if (hit >= 0 && m_controls[hit].kind == ControlKind::Slider) {
                BlurTextInput();
                m_activeSliderCtrl = hit;
                SetCapture(hwnd);
                UpdateSliderFromDipX(hit, dipX - m_shadowPad, false);
                return 0;
            }
            if (hit >= 0 && m_controls[hit].kind == ControlKind::TextInput) {
                const auto ci = m_controls[hit];
                const bool wasSame = (m_focusedInputId == ci.id);
                FocusTextInput(ci.id, false);
                IDWriteTextFormat* drawFmt = m_editFmt ? m_editFmt.get() : m_labelFmt.get();
                if (drawFmt && m_gfx && m_gfx->DWriteFactory()) {
                    const float testY = ci.fixedSidebar ? ly : (ly + m_scrollDip);
                    const float padV = ci.multiline ? 6.0f : 2.0f;
                    const float padL = (ci.id == kCtrlInputSettingsSearch) ? 25.0f : 9.0f;
                    const float padR = (ci.id == kCtrlInputSettingsSearch) ? 26.0f : 9.0f;
                    const float relX = std::max(0.0f, (lx - (ci.interactiveRect.x + padL)) * m_dpiScale +
                                                          ((wasSame && !ci.multiline) ? m_editState.scrollX : 0.0f));
                    const float relY = std::max(0.0f, (testY - (ci.interactiveRect.y + padV)) * m_dpiScale +
                                                          ((wasSame && ci.multiline) ? m_editState.scrollY : 0.0f));
                    const std::wstring cur = GetTextInputValue(ci.id);
                    const std::wstring hitText =
                        ci.secretMask ? std::wstring(cur.size(), L'•') : cur;
                    const size_t idx = text_edit::HitTestCaretIndex(
                        m_gfx->DWriteFactory(), drawFmt, hitText,
                        std::max(16.0f, (ci.interactiveRect.w - padL - padR) * m_dpiScale),
                        std::max(16.0f, (ci.interactiveRect.h - padV * 2.0f) * m_dpiScale),
                        relX, relY, ci.multiline);
                    m_editState.caret = idx;
                    if ((GetKeyState(VK_SHIFT) & 0x8000) == 0) m_editState.anchor = idx;
                    m_selectingText = true;
                    SetCapture(hwnd);
                }
                RedrawContent();
                SyncFocusedImePos();
                return 0;
            }
            if (m_focusedInputId != 0) {
                BlurTextInput();
                RedrawContent();
            }
            if (hit < 0 && dipY >= m_shadowPad && (ly <= kSettingsHeaderH || lx <= m_sidebarW)) {
                m_draggingWindow = true;
                SetCapture(hwnd);
                POINT pt{};
                GetCursorPos(&pt);
                RECT wr{};
                GetWindowRect(hwnd, &wr);
                m_dragWindowOffset = {pt.x - wr.left, pt.y - wr.top};
                return 0;
            }
            return 0;
        }

        case WM_LBUTTONUP: {
            if (m_hoverCtrl >= 0 && static_cast<size_t>(m_hoverCtrl) < m_controls.size() &&
                m_controls[m_hoverCtrl].kind == ControlKind::ActionBtn) RedrawContent();
            const float dipX = static_cast<float>(GET_X_LPARAM(lParam)) / m_dpiScale;
            const float dipY = static_cast<float>(GET_Y_LPARAM(lParam)) / m_dpiScale;
            if (m_selectingText) {
                m_selectingText = false;
                if (GetCapture() == hwnd) ReleaseCapture();
                return 0;
            }
            if (m_draggingScrollbar) {
                m_draggingScrollbar = false;
                if (GetCapture() == hwnd) ReleaseCapture();
                RedrawContent();
                return 0;
            }
            if (m_draggingWindow) {
                m_draggingWindow = false;
                if (GetCapture() == hwnd) ReleaseCapture();
                return 0;
            }
            if (m_activeSliderCtrl >= 0) {
                const int sliderIdx = m_activeSliderCtrl;
                m_activeSliderCtrl = -1;
                if (GetCapture() == hwnd) ReleaseCapture();
                UpdateSliderFromDipX(sliderIdx, dipX - m_shadowPad, true);
                return 0;
            }

            const Press down=std::move(m_press);
            m_press={};
            if (GetCapture()==hwnd) ReleaseCapture();
            const int hit = HitTestControl(dipX, dipY);
            if (hit < 0 || down.id<0) return 0;
            // A blur, async update or modal callback may have rebuilt m_controls.
            const auto c = m_controls[hit];
            if (down.id!=c.id || down.segment!=c.segmentIndex || down.payload!=c.payload || down.label!=c.label) return 0;
            if (c.kind == ControlKind::TrafficBtn) {
                if (c.id == kCtrlClose) Hide();
                else if (c.id == kCtrlMinimize) Minimize();
                else if (c.id == kCtrlZoomCenter) CenterOnCurrentMonitor();
            } else if (c.kind == ControlKind::TabBtn) {
                NavigateSettings(c.id-kCtrlTabBase);
            } else if (c.kind == ControlKind::Toggle) {
                const int key = c.id;
                const bool before = GetToggleValue(key);
                if (!mac_hig::a11y::ReducedMotion() && SetTimer(hwnd, kTimerLensTravel, 16, nullptr)) {
                    m_lensIsTab = false;
                    m_lensTravel.Begin(key, before ? 1.0f : 0.0f, before ? 0.0f : 1.0f, GetTickCount64());
                }
                ToggleItem(key);
            } else if (c.kind == ControlKind::Segment) {
                const int key = c.id, selected = c.segmentIndex;
                const int before = GetSegmentSelected(key);
                // Never send the travelling lens through an unrelated row in a wrapped group.
                if (key!=kCtrlLooks && selected != before && !mac_hig::a11y::ReducedMotion()) {
                    for (const auto& old : m_controls) {
                        if (old.kind != ControlKind::Segment || old.id != key || old.segmentIndex != before ||
                            std::fabs(old.rect.y - c.rect.y) > 0.5f) continue;
                        if (SetTimer(hwnd, kTimerLensTravel, 16, nullptr)) {
                            m_lensIsTab = true;
                            m_lensTravel.Begin(key, old.rect.x, c.rect.x, GetTickCount64());
                        }
                        break;
                    }
                }
                SelectSegment(key, selected);
            } else if (c.kind == ControlKind::WallpaperTile) {
                const float lx = dipX - m_shadowPad;
                const float testY = dipY - m_shadowPad + m_scrollDip;
                const bool hitCheckTag =
                    !c.subtitle.empty() && lx >= (c.rect.x + c.rect.w - 66.0f) &&
                    testY >= c.rect.y && testY <= (c.rect.y + 28.0f);
                if (hitCheckTag) {
                    const std::wstring wpId = c.subtitle;
                    auto& selVec = m_config.wallpaperRotateSelectedIds;
                    auto it = std::find(selVec.begin(), selVec.end(), wpId);
                    if (it != selVec.end()) {
                        selVec.erase(it);
                    } else {
                        selVec.push_back(wpId);
                        m_config.wallpaperRotateSelectionCustom = true;
                    }
                    if (m_callbacks.onConfigChanged) m_callbacks.onConfigChanged(m_config, true);
                    BuildLayout();
                    RedrawContent();
                } else {
                    if (m_callbacks.onSelectWallpaper) m_callbacks.onSelectWallpaper(c.segmentIndex);
                }
            } else if (c.kind == ControlKind::ActionBtn) {
#ifdef MACDOCK_DEV_ADMIN
                auto findBugById = [&](const BugServiceSnapshot& snap, const std::wstring& bid)
                    -> const BugReportEntry* {
                    for (const auto& it : snap.items) {
                        if (!bid.empty() && it.id == bid) return &it;
                    }
                    return nullptr;
                };
#endif

                if (c.id==kCtrlNavBack || c.id==kCtrlNavForward) {
                    BrowseSettings(c.id==kCtrlNavForward);
                    return 0;
                }
                if (c.id == kCtrlClearSettingsSearch) {
                    EndSettingsSearch();
                    BuildLayout();
                    RedrawContent();
                    return 0;
                }
                if (c.id >= kCtrlSearchHitBase && c.id < kCtrlSearchHitBase + 64) {
                    const size_t hi = static_cast<size_t>(c.id - kCtrlSearchHitBase);
                    if (hi < m_searchHits.size()) {
                        const auto hitCopy = m_searchHits[hi];
                        JumpToSearchResult(hitCopy);
                    }
                    return 0;
                }
                if (c.id >= kCtrlWeatherSuggestBase && c.id < kCtrlWeatherSuggestBase + 16) {
                    const std::wstring city = c.payload;
                    BlurTextInput();
                    ApplyWeatherCitySearch(city);
                    return 0;
                }
                if (c.id == kCtrlApplyWeatherCity) {
                    const std::wstring city = m_weatherCityDraft;
                    BlurTextInput();
                    ApplyWeatherCitySearch(city);
                    return 0;
                }
                if (c.id == kCtrlAutoWeatherCity) {
                    BlurTextInput();
                    ApplyWeatherCitySearch(L"");
                    return 0;
                }
                if (c.id == kCtrlResetQuickSearchDoubleCtrl) {
                    auto edit = m_config;
                    edit.quickSearchHotkey = L"double_ctrl";
                    edit.enableDoubleCtrlSearch = true;
                    CommitHotkeyEdit(std::move(edit), L"Configurado a doble Ctrl", 7);
                    return 0;
                }

                if (c.id >= kCtrlHkRecordBase && c.id < kCtrlHkRecordBase + kCustomHotkeySlotCount) {
                    const int slot = c.id - kCtrlHkRecordBase;
                    BlurTextInput();
                    if (m_recordingHotkeySlot == slot) {
                        m_recordingHotkeySlot = -1;
                        m_hotkeyRecordHint.clear();
                    } else {
                        m_recordingHotkeySlot = slot;
                        m_hotkeyFeedbackSlot = slot;
                        m_hotkeyRecordHint = L"Pulsa una combinación de teclas (Esc cancelar, Retroceso desactivar).";
                        SetFocus(hwnd);
                    }
                    BuildLayout();
                    RedrawContent();
                    return 0;
                }
                if (c.id >= kCtrlHkClearBase && c.id < kCtrlHkClearBase + kCustomHotkeySlotCount) {
                    const int slot = c.id - kCtrlHkClearBase;
                    auto edit = m_config;
                    if (auto* field = HotkeyFieldForSlot(edit, slot)) *field = L"off";
                    CommitHotkeyEdit(std::move(edit), L"Atajo desactivado", slot);
                    return 0;
                }
                if (c.id == kCtrlClearAllHotkeys) {
                    auto edit = m_config;
                    edit.enableGlobalHotkeys = false;
                    edit.enableDoubleCtrlSearch = false;
                    edit.enableWinDigitHotkeys = false;
                    edit.enableMouseSideSnap = false;
                    edit.enableSnapHotkeys = false;
                    edit.replaceAltTabWithStage = false;
                    for (int i = 0; i < kCustomHotkeySlotCount; ++i) {
                        if (auto* field = HotkeyFieldForSlot(edit, i)) *field = L"off";
                    }
                    CommitHotkeyEdit(std::move(edit), L"Se desactivaron todos los atajos y ganchos globales.");
                    return 0;
                }

                if (c.id >= kCtrlRemoveGameBase && c.id < kCtrlRemoveGameBase + 200) {
                    const std::wstring rmTok = workarea_logic::NormalizeGameExeToken(c.payload);
                    auto& apps = m_config.gameModeApps;
                    apps.erase(std::remove_if(apps.begin(), apps.end(),
                                              [&](const std::wstring& s) {
                                                  return workarea_logic::NormalizeGameExeToken(s) == rmTok ||
                                                         _wcsicmp(s.c_str(), c.payload.c_str()) == 0;
                                              }),
                               apps.end());
                    if (m_callbacks.onConfigChanged) m_callbacks.onConfigChanged(m_config, true);
                    BuildLayout();
                    RedrawContent();
                    return 0;
                }

                if (c.id >= kCtrlQuickMuteAppBase && c.id < kCtrlQuickMuteAppBase + 80) {
                    const std::wstring appName = Str::Trim(c.payload);
                    if (!appName.empty()) {
                        const std::wstring tok = notif_layout::NormalizeMuteAppToken(appName);
                        auto& list = m_config.notificationMutedApps;
                        const bool already =
                            notif_layout::MatchesMutedNotificationApp(appName, L"", L"", list);
                        if (already) {
                            list.erase(std::remove_if(list.begin(), list.end(),
                                                      [&](const std::wstring& s) {
                                                          return notif_layout::NormalizeMuteAppToken(s) == tok ||
                                                                 notif_layout::MatchesMutedNotificationApp(
                                                                     appName, L"", L"", {s});
                                                      }),
                                       list.end());
                        } else {
                            list.push_back(appName);
                        }
                        if (m_callbacks.onConfigChanged) m_callbacks.onConfigChanged(m_config, true);
                        BuildLayout();
                        RedrawContent();
                    }
                    return 0;
                }

                if (c.id >= kCtrlRemoveMuteAppBase && c.id < kCtrlRemoveMuteAppBase + 200) {
                    const std::wstring rmTok = notif_layout::NormalizeMuteAppToken(c.payload);
                    auto& list = m_config.notificationMutedApps;
                    list.erase(std::remove_if(list.begin(), list.end(),
                                              [&](const std::wstring& s) {
                                                  return notif_layout::NormalizeMuteAppToken(s) == rmTok ||
                                                         _wcsicmp(s.c_str(), c.payload.c_str()) == 0;
                                              }),
                               list.end());
                    if (m_callbacks.onConfigChanged) m_callbacks.onConfigChanged(m_config, true);
                    BuildLayout();
                    RedrawContent();
                    return 0;
                }

#ifdef MACDOCK_DEV_ADMIN
                if (c.id >= kCtrlBugReplyFixedBase && c.id < kCtrlBugReplyFixedBase + 200 && m_bugService) {
                    const auto snap = m_bugService->Snapshot();
                    const BugReportEntry* item = findBugById(snap, c.payload);
                    if (item) {
                        const std::wstring targetId = item->id;
                        const int64_t seq = item->seq;
                        const std::wstring tag = item->reporterTag;
                        m_bugLocalHint = L"正在向反馈人 " + (tag.empty() ? L"" : tag) + L" (#" +
                                         std::to_wstring(seq) + L") 发送「BUG已修复」回复…";
                        BuildLayout();
                        RedrawContent();
                        auto bridge = m_asyncBridge;
                        SettingsWindow* self = this;
                        m_bugService->PerformAdminActionAsync(
                            L"reply_fixed", targetId, L"BUG已修复", kMacDockVersionW,
                            [bridge, self](bool /*ok*/, const std::wstring& msg) {
                                PostUiTaskToBridge(bridge, [bridge, self, msg]() {
                                    if (!bridge->alive.load(std::memory_order_acquire)) return;
                                    self->m_bugLocalHint = msg;
                                    if (self->m_visible && self->m_hwnd && !IsIconic(self->m_hwnd)) {
                                        self->BuildLayout();
                                        self->RedrawContent();
                                    }
                                });
                            });
                    }
                    return 0;
                }
                if (c.id >= kCtrlBugResolveBase && c.id < kCtrlBugDeleteBase && m_bugService) {
                    const auto snap = m_bugService->Snapshot();
                    const BugReportEntry* item = findBugById(snap, c.payload);
                    if (item) {
                        auto bridge = m_asyncBridge;
                        SettingsWindow* self = this;
                        m_bugService->PerformAdminActionAsync(
                            item->status == L"resolved" ? L"reopen" : L"resolve", item->id, L"", L"",
                            [bridge, self](bool /*ok*/, const std::wstring& msg) {
                                PostUiTaskToBridge(bridge, [bridge, self, msg]() {
                                    if (!bridge->alive.load(std::memory_order_acquire)) return;
                                    self->m_bugLocalHint = msg;
                                    if (self->m_visible && self->m_hwnd && !IsIconic(self->m_hwnd)) {
                                        self->BuildLayout();
                                        self->RedrawContent();
                                    }
                                });
                            });
                    }
                    return 0;
                }
                if (c.id >= kCtrlBugViewImgBase && c.id < kCtrlBugViewImgBase + 200 && m_bugService) {
                    const auto snap = m_bugService->Snapshot();
                    const BugReportEntry* item = findBugById(snap, c.payload);
                    if (item) {
                        m_bugLocalHint = L"正在下载反馈 #" + std::to_wstring(item->seq) + L" 的截图…";
                        BuildLayout();
                        RedrawContent();
                        auto bridge = m_asyncBridge;
                        SettingsWindow* self = this;
                        for (const auto& imgId : item->images) {
                            m_bugService->OpenAdminImageAsync(
                                imgId, [bridge, self](bool /*ok*/, const std::wstring& msg) {
                                    PostUiTaskToBridge(bridge, [bridge, self, msg]() {
                                        if (!bridge->alive.load(std::memory_order_acquire)) return;
                                        self->m_bugLocalHint = msg;
                                        if (self->m_visible && self->m_hwnd && !IsIconic(self->m_hwnd)) {
                                            self->BuildLayout();
                                            self->RedrawContent();
                                        }
                                    });
                                });
                        }
                    }
                    return 0;
                }
                if (c.id >= kCtrlBugDeleteBase && c.id < kCtrlBugDeleteBase + 200 && m_bugService) {
                    const auto snap = m_bugService->Snapshot();
                    const BugReportEntry* item = findBugById(snap, c.payload);
                    if (item) {
                        const std::wstring targetId = item->id;
                        const std::wstring confirmTxt = L"确定要永久删除反馈 #" + std::to_wstring(item->seq) +
                                                        L"「" + item->title + L"」吗？";
                        if (MessageBoxW(hwnd, confirmTxt.c_str(), L"确认删除反馈",
                                        MB_OKCANCEL | MB_ICONWARNING) == IDOK) {
                            auto bridge = m_asyncBridge;
                            SettingsWindow* self = this;
                            m_bugService->PerformAdminActionAsync(
                                L"delete", targetId, L"", L"", [bridge, self](bool /*ok*/, const std::wstring& msg) {
                                    PostUiTaskToBridge(bridge, [bridge, self, msg]() {
                                        if (!bridge->alive.load(std::memory_order_acquire)) return;
                                        self->m_bugLocalHint = msg;
                                        if (self->m_visible && self->m_hwnd && !IsIconic(self->m_hwnd)) {
                                            self->BuildLayout();
                                            self->RedrawContent();
                                        }
                                    });
                                });
                        }
                    }
                    return 0;
                }
#endif

                switch (c.id) {
                    case kCtrlOpenControlCenter:
                        if (m_callbacks.onOpenControlCenter) m_callbacks.onOpenControlCenter();
                        break;
                    case kCtrlOpenNotifCenter:
                        if (m_callbacks.onOpenNotificationCenter) m_callbacks.onOpenNotificationCenter();
                        break;
                    case kCtrlOpenWifiSettings: {
                        const auto hasWifiHw = SystemAudio::CachedWifiHardware();
                        Launcher::Launch(!hasWifiHw.has_value() ? L"ms-settings:network-status" :
                                         *hasWifiHw ? L"ms-settings:network-wifi" : L"ms-settings:network-ethernet");
                        break;
                    }
                    case kCtrlOpenLaunchpad:
                        if (m_callbacks.onOpenLaunchpad) m_callbacks.onOpenLaunchpad();
                        break;
                    case kCtrlOpenMissionControl:
                        if (m_callbacks.onOpenMissionControl) m_callbacks.onOpenMissionControl();
                        break;
                    case kCtrlOpenConfig:
                        if (m_callbacks.onOpenConfigFile) m_callbacks.onOpenConfigFile();
                        break;
                    case kCtrlOpenOnboarding:
                        if (m_callbacks.onOpenOnboarding) m_callbacks.onOpenOnboarding();
                        break;
                    case kCtrlRestoreDefaults: {
                        // Item 22：明确界定配置重置范围并在确认后立即全界面热刷新 + 持久化配置文件
                        const wchar_t* confirmResetMsg =
                            L"¿Restablecer toda la configuración de MacDock v2?\n\n"
                            L"【重置范围】：\n"
                            L"• 外观与材质：程序坞液态玻璃主题、尺寸比例、顶部 Finder 菜单栏字体颜色/模糊度与苹果字体开关；\n"
                            L"• 布局与组件：程序坞默认固定栏与右侧模块、桌面小组件默认尺寸与位置、壁纸自动轮换开关；\n"
                            L"• 行为与热键：自动隐藏、台前调度、自定义游戏名单、通知免打扰及全部全局快捷键（恢复默认零占用）。\n\n"
                            L"• 个人数据也会重置，包括便签、邮箱账户和 AI 服务配置。请先备份需要保留的内容。\n\n"
                            L"【安全保留】：\n"
                            L"• 桌面文件收纳筐内已存放的用户文件将 100% 保留在原目录，绝不删除或丢失。";
                        if (MessageBoxW(hwnd, confirmResetMsg, L"Restablecer ajustes predeterminados",
                                        MB_OKCANCEL | MB_ICONQUESTION | MB_DEFBUTTON2) == IDOK) {
                            BlurTextInput();
                            m_recordingHotkeySlot = -1;
                            m_hotkeyRecordHint.clear();
                            if (m_callbacks.onRestoreDefaults) m_callbacks.onRestoreDefaults();
                            m_autoStart = AutoStart::IsEnabled(true);
                            m_scrollDip = 0.0f;
                            BuildLayout();
                            RedrawContent();
                        }
                        break;
                    }
                    case kCtrlRestoreTaskbar:
                        if (m_callbacks.onRestoreSystemTaskbar) m_callbacks.onRestoreSystemTaskbar();
                        break;
                    case kCtrlRestoreNativeAltTab: {
                        auto edit = m_config;
                        edit.replaceAltTabWithStage = false;
                        edit.stageSwitcherHotkey = L"alt+tab";
                        CommitHotkeyEdit(std::move(edit), {}, kCtrlStageShortcut);
                        return 0;
                    }
                    case kCtrlResetWidgets:
                        m_config.widgets = DockConfig::DefaultWidgets();
                        m_config.desktopWidgetsEnabled = true;
                        if (m_callbacks.onConfigChanged) m_callbacks.onConfigChanged(m_config, true);
                        BuildLayout();
                        RedrawContent();
                        break;
                    case kCtrlRefreshWeather:
                        if (m_callbacks.onRefreshWeather) m_callbacks.onRefreshWeather();
                        break;
                    case kCtrlAddDockItem:
                        if (m_callbacks.onAddDockItem) m_callbacks.onAddDockItem();
                        break;
                    case kCtrlChooseMusicApp:
                        if (m_callbacks.onChooseMusicApp) m_callbacks.onChooseMusicApp();
                        break;
                    case kCtrlResetMusicApp:
                        if (m_callbacks.onResetMusicApp) m_callbacks.onResetMusicApp();
                        break;
                    case kCtrlSyncIslandHub:
                        FlushPendingTextCommit();
                        if (m_callbacks.onSyncIslandHub) m_callbacks.onSyncIslandHub();
                        break;
                    case kCtrlImportWallpapers:
                        if (m_callbacks.onImportWallpapers) m_callbacks.onImportWallpapers();
                        break;
                    case kCtrlNextWallpaper:
                        if (m_callbacks.onNextWallpaper) m_callbacks.onNextWallpaper();
                        break;
                    case kCtrlOpenWallpaperFolder:
                        Launcher::Launch(WallpaperManager::CloudCacheDir());
                        break;
                    case kCtrlReloadDynWallpaper:
                        if (m_callbacks.onReloadDynamicWallpaper) m_callbacks.onReloadDynamicWallpaper();
                        else if (m_wallpaperMgr) m_wallpaperMgr->ReloadDynamicWallpaper();
                        BuildLayout();
                        RedrawContent();
                        break;
                    case kCtrlRefreshMyBugs:
                        if (m_bugService) {
                            m_bugLocalHint = L"正在从云端同步您的反馈处理与修复回复…";
                            m_bugService->RefreshMyBugsAsync();
                            BuildLayout();
                            RedrawContent();
                        }
                        break;
                    case kCtrlOpenIPhoneMirror:
                        FlushPendingTextCommit();
                        m_config.phoneMirrorTab = L"iphone";
                        if (m_callbacks.onConfigChanged) m_callbacks.onConfigChanged(m_config, true);
                        if (m_callbacks.onOpenIPhoneMirror) m_callbacks.onOpenIPhoneMirror();
                        RedrawContent();
                        break;
                    case kCtrlOpenAndroidMirror:
                        FlushPendingTextCommit();
                        m_config.phoneMirrorTab = L"android";
                        if (m_callbacks.onConfigChanged) m_callbacks.onConfigChanged(m_config, true);
                        if (m_callbacks.onOpenIPhoneMirror) m_callbacks.onOpenIPhoneMirror();
                        RedrawContent();
                        break;
                    case kCtrlOpenHarmonyMirror:
                        FlushPendingTextCommit();
                        m_config.phoneMirrorTab = L"harmony";
                        if (m_callbacks.onConfigChanged) m_callbacks.onConfigChanged(m_config, true);
                        if (m_callbacks.onOpenIPhoneMirror) m_callbacks.onOpenIPhoneMirror();
                        RedrawContent();
                        break;
                    case kCtrlHarmonyWirelessDisplay:
                        IPhoneMirrorWindow::LaunchWindowsWirelessDisplayReceiver();
                        break;
                    case kCtrlInstallAppleUsb: {
                        const std::wstring script =
                            Str::ResolveBundledPath(L"tools\\MirrorDock\\install_apple_usb_support.cmd");
                        if (!script.empty()) {
                            ShellExecuteW(hwnd, L"runas", L"cmd.exe", (L"/c \"" + script + L"\"").c_str(),
                                          Str::ParentDirectory(script).c_str(), SW_SHOWNORMAL);
                        } else {
                            MessageBoxW(hwnd, L"未找到 USB 镜像驱动脚本 tools\\MirrorDock\\install_apple_usb_support.cmd，请确认已完整安装 MacDock。",
                                        L"USB 镜像驱动提示", MB_OK | MB_ICONINFORMATION);
                        }
                        break;
                    }
                    case kCtrlConfirmBindEmail: {
                        const std::wstring addr = Str::Trim(m_draftEmailAddr);
                        const std::wstring auth = Str::Trim(m_draftEmailAuth);
                        std::wstring host = Str::Trim(m_draftEmailHost);
                        if (addr.empty() || addr.find(L'@') == std::wstring::npos || auth.empty()) {
                            MessageBoxW(hwnd, L"请先完整填写有效的邮箱地址（含 @）与 IMAP 客户端授权码！",
                                        L"邮箱绑定提示", MB_OK | MB_ICONINFORMATION);
                            break;
                        }
                        const std::wstring dispHost =
                            host.empty() ? IslandHubService::InferImapHost(addr) : host;
                        const std::wstring confirmMsg =
                            L"请确认是否绑定并启用以下邮箱接收新邮件提醒？\n\n"
                            L"• 邮箱账号：" + addr + L"\n"
                            L"• IMAP 服务器：" + dispHost + L" (SSL 993)\n\n"
                            L"提示：您的授权码仅加密/安全保存在本机本地配置中，绝不上传第三方服务器。";
                        if (MessageBoxW(hwnd, confirmMsg.c_str(), L"二次确认绑定邮箱",
                                        MB_OKCANCEL | MB_ICONQUESTION) == IDOK) {
                            EmailAccountConfig acc;
                            acc.address = addr;
                            acc.imapHost = host;
                            acc.imapPort = 993;
                            acc.authCode = auth;
                            acc.authCodeRawDpapi.clear();
                            acc.enabled = true;
                            acc.confirmed = true;

                            if (static_cast<size_t>(m_selectedEmailIdx) < m_config.emailAccounts.size()) {
                                acc.id = m_config.emailAccounts[m_selectedEmailIdx].id;
                                m_config.emailAccounts[m_selectedEmailIdx] = std::move(acc);
                            } else {
                                int maxMailNum = 0;
                                for (const auto& existing : m_config.emailAccounts) {
                                    if (existing.id.rfind(L"mail_", 0) == 0) {
                                        const wchar_t* numStr = existing.id.c_str() + 5;
                                        wchar_t* endPtr = nullptr;
                                        const long val = wcstol(numStr, &endPtr, 10);
                                        if (endPtr && endPtr != numStr && *endPtr == L'\0' && val > maxMailNum) {
                                            maxMailNum = static_cast<int>(val);
                                        }
                                    }
                                }
                                acc.id = L"mail_" + std::to_wstring(maxMailNum + 1);
                                m_config.emailAccounts.push_back(std::move(acc));
                                m_selectedEmailIdx = static_cast<int>(m_config.emailAccounts.size()) - 1;
                            }
                            m_config.emailEnabled = true;
                            m_config.emailAddress = m_config.emailAccounts.front().address;
                            m_config.emailImapHost = m_config.emailAccounts.front().imapHost;
                            m_config.emailAuthCode = m_config.emailAccounts.front().authCode;
                            m_config.emailAuthCodeRawDpapi = m_config.emailAccounts.front().authCodeRawDpapi;

                            if (m_callbacks.onConfigChanged) m_callbacks.onConfigChanged(m_config, true);
                            if (m_callbacks.onSyncIslandHub) m_callbacks.onSyncIslandHub();
                            LoadEmailDraftFromSelection();
                            BuildLayout();
                            RedrawContent();
                        }
                        break;
                    }
                    case kCtrlUnbindEmail: {
                        if (static_cast<size_t>(m_selectedEmailIdx) >= m_config.emailAccounts.size()) {
                            m_draftEmailAddr.clear();
                            m_draftEmailHost.clear();
                            m_draftEmailAuth.clear();
                            RedrawContent();
                            break;
                        }
                        const std::wstring targetAddr = m_config.emailAccounts[m_selectedEmailIdx].address;
                        const std::wstring msgTxt =
                            L"确定要解除绑定邮箱「" + targetAddr + L"」吗？";
                        if (MessageBoxW(hwnd, msgTxt.c_str(), L"确认解除绑定",
                                        MB_OKCANCEL | MB_ICONWARNING) == IDOK) {
                            m_config.emailAccounts.erase(m_config.emailAccounts.begin() + m_selectedEmailIdx);
                            m_selectedEmailIdx = std::clamp(
                                m_selectedEmailIdx, 0, static_cast<int>(m_config.emailAccounts.size()));
                            bool anyEn = false;
                            for (const auto& a : m_config.emailAccounts) {
                                if (a.enabled && a.confirmed) {
                                    anyEn = true;
                                    break;
                                }
                            }
                            m_config.emailEnabled = anyEn;
                            if (!m_config.emailAccounts.empty()) {
                                m_config.emailAddress = m_config.emailAccounts.front().address;
                                m_config.emailImapHost = m_config.emailAccounts.front().imapHost;
                                m_config.emailAuthCode = m_config.emailAccounts.front().authCode;
                                m_config.emailAuthCodeRawDpapi = m_config.emailAccounts.front().authCodeRawDpapi;
                            } else {
                                m_config.emailAddress.clear();
                                m_config.emailImapHost.clear();
                                m_config.emailAuthCode.clear();
                                m_config.emailAuthCodeRawDpapi.clear();
                            }
                            LoadEmailDraftFromSelection();
                            if (m_callbacks.onConfigChanged) m_callbacks.onConfigChanged(m_config, true);
                            BuildLayout();
                            RedrawContent();
                        }
                        break;
                    }
                    case kCtrlStackAllWidgets: {
                        int order = 0;
                        float anchorX = 36.0f;
                        float anchorY = 56.0f;
                        bool gotAnchor = false;
                        for (auto& w : m_config.widgets) {
                            if (!w.enabled) continue;
                            if (!gotAnchor) {
                                anchorX = w.x;
                                anchorY = w.y;
                                gotAnchor = true;
                            }
                            w.stackId = L"stack_main";
                            w.stackOrder = order++;
                            w.x = anchorX;
                            w.y = anchorY;
                        }
                        m_config.desktopWidgetsEnabled = true;
                        if (m_callbacks.onConfigChanged) m_callbacks.onConfigChanged(m_config, true);
                        RedrawContent();
                        break;
                    }
                    case kCtrlUnstackAllWidgets: {
                        auto arranged = m_config.widgets;
                        for (auto& w : arranged) {
                            w.stackId.clear();
                            w.stackOrder = 0;
                        }
                        HMONITOR mon = MonitorFromWindow(hwnd, MONITOR_DEFAULTTONEAREST);
                        MONITORINFO mi{sizeof(mi)};
                        float wkL = 0.0f, wkT = 36.0f, wkR = 1920.0f, wkB = 980.0f;
                        if (mon && GetMonitorInfoW(mon, &mi)) {
                            wkL = static_cast<float>(mi.rcWork.left - mi.rcMonitor.left) / m_dpiScale;
                            wkT = static_cast<float>(mi.rcWork.top - mi.rcMonitor.top) / m_dpiScale;
                            wkR = static_cast<float>(mi.rcWork.right - mi.rcMonitor.left) / m_dpiScale;
                            wkB = static_cast<float>(mi.rcWork.bottom - mi.rcMonitor.top) / m_dpiScale;
                        }
                        if (!widget_layout::AutoArrangeWidgets(arranged, wkL, wkT, wkR, wkB, true, 16.0f, 20.0f)) {
                            MessageBoxW(hwnd, L"当前工作区放不下展开后的组件，已保留原堆叠。请缩小或减少组件后重试。",
                                        L"无法解除全部堆叠", MB_OK | MB_ICONINFORMATION);
                            break;
                        }
                        m_config.widgets = std::move(arranged);
                        if (m_callbacks.onConfigChanged) m_callbacks.onConfigChanged(m_config, true);
                        RedrawContent();
                        break;
                    }
                    case kCtrlCheckUpdates:
                        if (m_callbacks.onCheckUpdates) m_callbacks.onCheckUpdates();
                        RedrawContent();
                        break;
                    case kCtrlUpgradeNow:
                        if (m_updateChecker) {
                            const auto st = m_updateChecker->Status();
                            if (st.checking || st.downloading || st.waitingForInstaller || st.installationUnconfirmed) break;
                        }
                        if (m_callbacks.onUpgradeNow) m_callbacks.onUpgradeNow();
                        RedrawContent();
                        break;
                    case kCtrlOpenQuarkDownload:
                    case kCtrlOpenBaiduDownload:
                    case kCtrlOpenGitHubRelease:
                        if (personal_repo::IsConfigured()) {
                            const std::wstring url = personal_repo::ReleasesPageUrl();
                            ShellExecuteW(nullptr, L"open", url.c_str(), nullptr, nullptr, SW_SHOWNORMAL);
                        } else {
                            MessageBoxW(
                                hwnd,
                                L"Tu repositorio personal de GitHub aún no está configurado.\n\n"
                                L"Edita src\\app\\PersonalRepoConfig.h con tu usuario y repositorio, "
                                L"y consulta PERSONAL_GITHUB_SETUP.md para conectarlo.",
                                L"MacDock · Repositorio personal", MB_OK | MB_ICONINFORMATION);
                        }
                        break;
                    case kCtrlOpenGitHubIssues:
                        if (personal_repo::IsConfigured()) {
                            const std::wstring url = personal_repo::IssuesPageUrl();
                            ShellExecuteW(nullptr, L"open", url.c_str(), nullptr, nullptr, SW_SHOWNORMAL);
                        } else {
                            MessageBoxW(
                                hwnd,
                                L"Tu repositorio personal de GitHub aún no está configurado.\n\n"
                                L"Edita src\\app\\PersonalRepoConfig.h para habilitar GitHub Issues.",
                                L"MacDock · Repositorio personal", MB_OK | MB_ICONINFORMATION);
                        }
                        break;
                    case kCtrlExportPreset: {
                        wchar_t fileBuf[MAX_PATH * 4] = L"MacDock-Preset.macdock.json";
                        OPENFILENAMEW ofn{};
                        ofn.lStructSize = sizeof(ofn);
                        ofn.hwndOwner = hwnd;
                        ofn.lpstrFilter =
                            L"Perfil MacDock (*.macdock.json;*.json)\0*.macdock.json;*.json\0Todos (*.*)\0*.*\0";
                        ofn.lpstrFile = fileBuf;
                        ofn.nMaxFile = ARRAYSIZE(fileBuf);
                        ofn.lpstrDefExt = L"json";
                        ofn.lpstrTitle = L"Exporta tema y diseño sin incluir datos privados";
                        ofn.Flags = OFN_OVERWRITEPROMPT | OFN_PATHMUSTEXIST | OFN_NOCHANGEDIR;
                        if (GetSaveFileNameW(&ofn)) {
                            std::wstring err;
                            if (m_config.ExportSanitizedToFile(fileBuf, err)) {
                                MessageBoxW(hwnd,
                                            (L"已成功导出脱敏主题与布局预设：\n" + std::wstring(fileBuf) +
                                             L"\n\n安全说明：已自动剥离全部邮箱授权码、AI Key、本机固定应用路径与个人便签，可放心分享给社区或跨机迁移。")
                                                .c_str(),
                                            L"Perfil exportado correctamente", MB_OK | MB_ICONINFORMATION);
                            } else {
                                MessageBoxW(hwnd, (L"导出预设失败：" + err).c_str(), L"Exportar perfil",
                                            MB_OK | MB_ICONWARNING);
                            }
                        }
                        break;
                    }
                    case kCtrlImportPreset: {
                        wchar_t fileBuf[MAX_PATH * 4]{};
                        OPENFILENAMEW ofn{};
                        ofn.lStructSize = sizeof(ofn);
                        ofn.hwndOwner = hwnd;
                        ofn.lpstrFilter =
                            L"Perfil MacDock (*.macdock.json;*.json)\0*.macdock.json;*.json\0Todos (*.*)\0*.*\0";
                        ofn.lpstrFile = fileBuf;
                        ofn.nMaxFile = ARRAYSIZE(fileBuf);
                        ofn.lpstrTitle = L"选择要导入的 MacDock 主题与布局预设";
                        ofn.Flags = OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST | OFN_NOCHANGEDIR;
                        if (GetOpenFileNameW(&ofn)) {
                            DockConfig imported = m_config;
                            std::wstring err;
                            PresetImportStats stats;
                            if (DockConfig::ImportSanitizedFromFile(fileBuf, imported, err, &stats)) {
                                if (!m_callbacks.onImportPreset) {
                                    MessageBoxW(hwnd, L"未能连接程序坞，预设未应用。", L"Importar perfil", MB_OK | MB_ICONWARNING);
                                    break;
                                }
                                m_config = std::move(imported);
                                bool saved = m_callbacks.onImportPreset(m_config);
                                BuildLayout();
                                RedrawContent();
                                while (!saved && MessageBoxW(hwnd,
                                    L"Aplicado, pero no se pudo guardar en disco.",
                                    L"No se guardó el perfil", MB_RETRYCANCEL | MB_ICONWARNING) == IDRETRY) {
                                    saved = m_callbacks.onImportPreset(m_config);
                                }
                                if (saved) {
                                    std::wstring detail = stats.changed == 0 ? L"Sin cambios nuevos. Configuración guardada."
                                        : L"Perfil aplicado: " + std::to_wstring(stats.changed) + L" ajustes.";
                                    if (stats.ignored)
                                        detail += L"\n已忽略 " + std::to_wstring(stats.ignored) + L" campos no admitidos.";
                                    MessageBoxW(hwnd, detail.c_str(), L"Importar perfil", MB_OK | MB_ICONINFORMATION);
                                }
                            } else {
                                MessageBoxW(hwnd, (L"导入预设失败：" + err).c_str(), L"Importar perfil",
                                            MB_OK | MB_ICONWARNING);
                            }
                        }
                        break;
                    }
#ifdef MACDOCK_DEV_ADMIN
                    case kCtrlOpenDonateFolder: {
                        const std::wstring dir = Str::RoamingDataDir() + L"\\donate";
                        SHCreateDirectoryExW(nullptr, dir.c_str(), nullptr);
                        Launcher::Launch(dir);
                        break;
                    }
#endif
                    case kCtrlRestoreLpHidden: {
                        m_config.launchpadHiddenApps.clear();
                        if (m_callbacks.onConfigChanged) m_callbacks.onConfigChanged(m_config, true);
                        MessageBoxW(hwnd, L"Se restauraron todos los iconos ocultos de Launchpad.", L"Iconos ocultos de Launchpad restaurados",
                                    MB_OK | MB_ICONINFORMATION);
                        RedrawContent();
                        break;
                    }
                    case kCtrlNewDesktopBox:
                        if (m_callbacks.onCreateDesktopBox) m_callbacks.onCreateDesktopBox();
                        BuildLayout();
                        RedrawContent();
                        break;
                    case kCtrlAutoOrganizeDesk:
                        if (m_callbacks.onAutoOrganizeDesktop) m_callbacks.onAutoOrganizeDesktop();
                        BuildLayout();
                        RedrawContent();
                        break;
                    case kCtrlChooseDocFolder:
                        if (m_callbacks.onChooseDocWidgetFolder) m_callbacks.onChooseDocWidgetFolder(hwnd);
                        BuildLayout();
                        RedrawContent();
                        break;
                    case kCtrlDissolveAllBoxes:
                        if (MessageBoxW(hwnd,
                                        L"确定要删除全部桌面文件收纳筐吗？\n\n文件将移回桌面，重名项目会自动改名。移动失败的收纳筐将保留，请检查后重试。",
                                        L"确认删除桌面文件收纳筐",
                                        MB_OKCANCEL | MB_ICONQUESTION) == IDOK) {
                            if (m_callbacks.onDissolveAllDesktopBoxes) m_callbacks.onDissolveAllDesktopBoxes();
                            BuildLayout();
                            RedrawContent();
                        }
                        break;
                    case kCtrlAddBugImage: {
                        if (m_bugAttachments.size() >= 3) {
                            MessageBoxW(hwnd, L"单条问题反馈最多附带 3 张截图，可先点击「清空已选截图」后再重新选择。",
                                        L"问题反馈截图提示", MB_OK | MB_ICONINFORMATION);
                            break;
                        }
                        wchar_t fileBuf[MAX_PATH * 4]{};
                        OPENFILENAMEW ofn{};
                        ofn.lStructSize = sizeof(ofn);
                        ofn.hwndOwner = hwnd;
                        ofn.lpstrFilter =
                            L"Imágenes (*.png;*.jpg;*.jpeg;*.bmp;*.webp)\0*.png;*.jpg;*.jpeg;*.bmp;*.webp\0Todos (*.*)\0*.*\0";
                        ofn.lpstrFile = fileBuf;
                        ofn.nMaxFile = ARRAYSIZE(fileBuf);
                        ofn.lpstrTitle = L"选择问题反馈截图（支持 PNG / JPG / BMP / WebP）";
                        ofn.Flags = OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST | OFN_NOCHANGEDIR;
                        if (GetOpenFileNameW(&ofn)) {
                            BugImageAttachment att;
                            if (BugReportService::LoadImageAttachmentFromFile(fileBuf, att)) {
                                m_bugAttachments.push_back(std::move(att));
                                m_bugAttachGpus.clear();
                                m_bugLocalHint = L"✅ 已添加截图：" + m_bugAttachments.back().name +
                                                 L" (" + std::to_wstring(m_bugAttachments.size()) + L"/3)";
                            } else {
                                m_bugLocalHint = L"❌ 读取或压缩图片失败，请换一张常见格式图片重试";
                            }
                            BuildLayout();
                            RedrawContent();
                        }
                        break;
                    }
                    case kCtrlClearBugImages: {
                        m_bugAttachments.clear();
                        m_bugAttachGpus.clear();
                        m_bugLocalHint = L"已清空已选问题截图。";
                        BuildLayout();
                        RedrawContent();
                        break;
                    }
                    case kCtrlSubmitBug: {
                        if (!m_bugService) break;
                        const std::wstring t = Str::Trim(m_bugTitleDraft);
                        const std::wstring d = Str::Trim(m_bugDescDraft);
                        if (t.empty() && d.empty() && m_bugAttachments.empty()) {
                            MessageBoxW(hwnd, L"请先填写「问题简述标题」、「详细复现步骤」或添加问题截图后再提交！",
                                        L"问题反馈提示", MB_OK | MB_ICONINFORMATION);
                            break;
                        }
                        static const wchar_t* kCatNames[] = {L"功能异常", L"Interfaz", L"Rendimiento", L"新功能建议"};
                        const std::wstring cat = kCatNames[std::clamp(m_bugCategoryIdx, 0, 3)];
                        const std::wstring finalTitle = t.empty()
                                                            ? (d.empty() ? L"截图问题反馈" : d.substr(0, std::min<size_t>(d.size(), 36)))
                                                            : t;
                        const std::wstring finalDesc = d.empty() ? finalTitle : d;
                        auto attachCopy = m_bugAttachments;
                        m_bugLocalHint = attachCopy.empty()
                                             ? L"正在加密提交至开发者云端看板…"
                                             : (L"正在上传 " + std::to_wstring(attachCopy.size()) + L" 张截图并提交反馈…");
                        BuildLayout();
                        RedrawContent();
                        auto bridge = m_asyncBridge;
                        SettingsWindow* self = this;
                        m_bugService->SubmitBugAsync(
                            cat, finalTitle, finalDesc, Str::Trim(m_bugContactDraft),
                            [bridge, self](bool ok, const std::wstring& msg) {
                                PostUiTaskToBridge(bridge, [bridge, self, ok, msg]() {
                                    if (!bridge->alive.load(std::memory_order_acquire)) return;
                                    self->m_bugLocalHint = msg;
                                    if (ok) {
                                        self->m_bugTitleDraft.clear();
                                        self->m_bugDescDraft.clear();
                                        self->m_bugAttachments.clear();
                                        self->m_bugAttachGpus.clear();
                                        if (self->m_focusedInputId == kCtrlInputBugTitle ||
                                            self->m_focusedInputId == kCtrlInputBugDesc) {
                                            self->m_editState.ResetToEnd(0);
                                        }
                                    }
                                    if (self->m_visible && self->m_hwnd && !IsIconic(self->m_hwnd)) {
                                        self->BuildLayout();
                                        self->RedrawContent();
                                    }
                                });
                            },
                            std::move(attachCopy));
                        break;
                    }
#ifdef MACDOCK_DEV_ADMIN
                    case kCtrlToggleAdminLogin: {
                        if (m_bugService && m_bugService->IsAdminUnlocked()) {
                            m_bugService->RefreshAdminListAsync();
                        } else {
                            m_showAdminLoginBox = !m_showAdminLoginBox;
                            BuildLayout();
                            RedrawContent();
                        }
                        break;
                    }
                    case kCtrlVerifyAdminKey: {
                        if (!m_bugService) break;
                        const std::wstring key = Str::Trim(m_adminKeyDraft);
                        if (key.empty()) {
                            MessageBoxW(hwnd, L"请输入开发者管理员密钥！", L"管理员通道验证",
                                        MB_OK | MB_ICONINFORMATION);
                            break;
                        }
                        m_bugLocalHint = L"正在连接云端验证管理员身份…";
                        BuildLayout();
                        RedrawContent();
                        auto bridge = m_asyncBridge;
                        SettingsWindow* self = this;
                        m_bugService->VerifyAndUnlockAdminAsync(
                            key, [bridge, self](bool ok, const std::wstring& msg) {
                                PostUiTaskToBridge(bridge, [bridge, self, ok, msg]() {
                                    if (!bridge->alive.load(std::memory_order_acquire)) return;
                                    self->m_bugLocalHint = msg;
                                    if (ok) {
                                        self->m_adminKeyDraft.clear();
                                        self->m_showAdminLoginBox = false;
                                        self->BlurTextInput();
                                    }
                                    if (self->m_visible && self->m_hwnd && !IsIconic(self->m_hwnd)) {
                                        self->BuildLayout();
                                        self->RedrawContent();
                                    }
                                });
                            });
                        break;
                    }
                    case kCtrlLogoutAdmin: {
                        if (m_bugService) {
                            m_bugService->LogoutAdmin();
                            m_adminKeyDraft.clear();
                            m_showAdminLoginBox = false;
                            m_bugLocalHint = L"已退出本机管理员身份，不再接收实时反馈推送。";
                            BuildLayout();
                            RedrawContent();
                        }
                        break;
                    }
                    case kCtrlRefreshBugs:
                        if (m_bugService) m_bugService->RefreshAdminListAsync();
                        break;
                    case kCtrlOpenBugWebAdmin:
                        ShellExecuteW(nullptr, L"open", L"https://macdock-bugs.macdock-cc.workers.dev/admin",
                                      nullptr, nullptr, SW_SHOWNORMAL);
                        break;
#endif
                    case kCtrlImportAppleFont:
                        if (m_callbacks.onImportAppleFonts) m_callbacks.onImportAppleFonts();
                        BuildLayout();
                        RedrawContent();
                        break;
                    case kCtrlRestoreWinFont:
                        if (m_callbacks.onRestoreWindowsFonts) m_callbacks.onRestoreWindowsFonts();
                        BuildLayout();
                        RedrawContent();
                        break;
                    case kCtrlResetMbSystemIcons:
                        m_config.menuBarHiddenItems.clear();
                        if (m_callbacks.onConfigChanged) m_callbacks.onConfigChanged(m_config, true);
                        BuildLayout();
                        RedrawContent();
                        break;
                    case kCtrlResetMbClockFmt:
                        BlurTextInput();
                        m_config.menuBarClockDateStyle = L"month_day_cn";
                        m_config.menuBarClockWeekdayStyle = L"zhou";
                        m_config.menuBarClockUse24Hour = true;
                        m_config.menuBarClockAmPmStyle = L"cn";
                        m_config.menuBarClockShowSeconds = false;
                        m_config.menuBarClockCustomFormat.clear();
                        if (m_callbacks.onConfigChanged) m_callbacks.onConfigChanged(m_config, true);
                        BuildLayout();
                        RedrawContent();
                        break;
                    case kCtrlAddLaunchpadApp:
                        if (m_callbacks.onAddLaunchpadApp) m_callbacks.onAddLaunchpadApp();
                        BuildLayout();
                        RedrawContent();
                        break;
                    case kCtrlAddGameExe: {
                        wchar_t fileBuf[MAX_PATH * 4]{};
                        OPENFILENAMEW ofn{};
                        ofn.lStructSize = sizeof(ofn);
                        ofn.hwndOwner = hwnd;
                        ofn.lpstrFilter =
                            L"Juegos o apps (*.exe;*.lnk)\0*.exe;*.lnk\0Todos (*.*)\0*.*\0";
                        ofn.lpstrFile = fileBuf;
                        ofn.nMaxFile = ARRAYSIZE(fileBuf);
                        ofn.lpstrTitle = L"选择要加入游戏模式名单的程序 (.exe / 快捷方式)";
                        ofn.Flags = OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST | OFN_NOCHANGEDIR;
                        if (GetOpenFileNameW(&ofn)) {
                            std::wstring chosenPath = fileBuf;
                            std::wstring resolvedPath = chosenPath;
                            if (chosenPath.size() >= 4 &&
                                _wcsicmp(chosenPath.c_str() + chosenPath.size() - 4, L".lnk") == 0) {
                                const std::wstring lnkTarget = AppResolver::ResolveShortcutTarget(chosenPath);
                                if (!lnkTarget.empty()) resolvedPath = lnkTarget;
                            }
                            const std::wstring normTok = workarea_logic::NormalizeGameExeToken(resolvedPath);
                            if (!normTok.empty()) {
                                std::wstring displayName = resolvedPath;
                                const size_t slash = displayName.find_last_of(L"\\/");
                                if (slash != std::wstring::npos) displayName = displayName.substr(slash + 1);
                                displayName = Str::Trim(displayName);
                                if (displayName.size() < 4 ||
                                    _wcsicmp(displayName.c_str() + displayName.size() - 4, L".exe") != 0) {
                                    displayName = normTok;
                                }
                                bool exists = false;
                                for (const auto& ex : m_config.gameModeApps) {
                                    if (workarea_logic::NormalizeGameExeToken(ex) == normTok) {
                                        exists = true;
                                        break;
                                    }
                                }
                                if (!exists) {
                                    m_config.gameModeApps.push_back(displayName);
                                }
                                m_config.gameModeAutoDetect = true;
                                if (m_callbacks.onConfigChanged) m_callbacks.onConfigChanged(m_config, true);
                                BuildLayout();
                                RedrawContent();
                            }
                        }
                        break;
                    }
                    case kCtrlAddRunningGame: {
                        struct RunningAppChoice {
                            std::wstring exeName;
                            std::wstring normTok;
                            std::wstring title;
                        };
                        struct EnumCtx {
                            DWORD selfPid = 0;
                            std::vector<RunningAppChoice> list;
                        } ctx{GetCurrentProcessId(), {}};

                        EnumWindows(
                            [](HWND h, LPARAM lp) -> BOOL {
                                auto* c = reinterpret_cast<EnumCtx*>(lp);
                                if (!IsWindowVisible(h)) return TRUE;
                                const LONG_PTR exStyle = GetWindowLongPtrW(h, GWL_EXSTYLE);
                                if ((exStyle & WS_EX_TOOLWINDOW) != 0) return TRUE;
                                RECT rc{};
                                if (!GetWindowRect(h, &rc) || (rc.right - rc.left) < 120 ||
                                    (rc.bottom - rc.top) < 80) {
                                    return TRUE;
                                }
                                DWORD pid = 0;
                                GetWindowThreadProcessId(h, &pid);
                                if (pid <= 4 || pid == c->selfPid) return TRUE;

                                wchar_t titleBuf[128]{};
                                GetWindowTextW(h, titleBuf, ARRAYSIZE(titleBuf));
                                if (titleBuf[0] == L'\0') return TRUE;

                                std::wstring exeName = workarea_logic::QueryProcessExeNameSafe(pid);
                                if (exeName.empty()) return TRUE;
                                const std::wstring norm = workarea_logic::NormalizeGameExeToken(exeName);
                                if (norm.empty() || norm == L"explorer.exe" || norm == L"macdock.exe" ||
                                    norm == L"macdockisland.exe" || norm == L"applicationframehost.exe" ||
                                    norm == L"textinputhost.exe" || norm == L"shellexperiencehost.exe" ||
                                    norm == L"searchhost.exe" || norm == L"startmenuexperiencehost.exe" ||
                                    norm == L"lockapp.exe") {
                                    return TRUE;
                                }
                                for (const auto& existing : c->list) {
                                    if (existing.normTok == norm) return TRUE;
                                }
                                c->list.push_back({exeName, norm, titleBuf});
                                return TRUE;
                            },
                            reinterpret_cast<LPARAM>(&ctx));

                        if (ctx.list.empty()) {
                            MessageBoxW(hwnd,
                                        L"当前未检测到其他运行中的桌面窗口，您可以先打开游戏窗口后再点此添加，或直接点击左侧「选择游戏程序 (.exe)」手动选取。",
                                        L"Añadir app abierta", MB_OK | MB_ICONINFORMATION);
                            break;
                        }
                        HMENU hMenu = CreatePopupMenu();
                        if (hMenu) {
                            const size_t cnt = std::min<size_t>(ctx.list.size(), 40);
                            for (size_t i = 0; i < cnt; ++i) {
                                std::wstring t = ctx.list[i].title;
                                if (t.size() > 36) t = t.substr(0, 35) + L"…";
                                std::wstring label = ctx.list[i].exeName + L"  —  " + t;
                                const bool alreadyIn = workarea_logic::IsCustomGameExecutable(
                                    ctx.list[i].exeName.c_str(), m_config.gameModeApps);
                                AppendMenuW(hMenu, MF_STRING | (alreadyIn ? MF_CHECKED : 0),
                                            static_cast<UINT_PTR>(i + 1), label.c_str());
                            }
                            POINT pt{};
                            GetCursorPos(&pt);
                            const UINT picked = static_cast<UINT>(TrackPopupMenu(
                                hMenu, TPM_RETURNCMD | TPM_NONOTIFY | TPM_LEFTALIGN | TPM_TOPALIGN,
                                pt.x, pt.y, 0, hwnd, nullptr));
                            DestroyMenu(hMenu);
                            if (picked >= 1 && picked <= cnt) {
                                const auto& ch = ctx.list[picked - 1];
                                if (!workarea_logic::IsCustomGameExecutable(ch.exeName.c_str(),
                                                                            m_config.gameModeApps)) {
                                    m_config.gameModeApps.push_back(ch.exeName);
                                }
                                m_config.gameModeAutoDetect = true;
                                if (m_callbacks.onConfigChanged) m_callbacks.onConfigChanged(m_config, true);
                                BuildLayout();
                                RedrawContent();
                            }
                        }
                        break;
                    }
                    case kCtrlClearGameList:
                        if (!m_config.gameModeApps.empty()) {
                            m_config.gameModeApps.clear();
                            if (m_callbacks.onConfigChanged) m_callbacks.onConfigChanged(m_config, true);
                            BuildLayout();
                            RedrawContent();
                        }
                        break;
                    case kCtrlNotifQuietStartDec:
                    case kCtrlNotifQuietStartInc:
                    case kCtrlNotifQuietEndDec:
                    case kCtrlNotifQuietEndInc: {
                        auto stepMin = [](int cur, int delta) -> int {
                            int v = (cur + delta) % 1440;
                            if (v < 0) v += 1440;
                            return v;
                        };
                        if (c.id == kCtrlNotifQuietStartDec) {
                            m_config.notificationQuietStartMin = stepMin(m_config.notificationQuietStartMin, -30);
                        } else if (c.id == kCtrlNotifQuietStartInc) {
                            m_config.notificationQuietStartMin = stepMin(m_config.notificationQuietStartMin, 30);
                        } else if (c.id == kCtrlNotifQuietEndDec) {
                            m_config.notificationQuietEndMin = stepMin(m_config.notificationQuietEndMin, -30);
                        } else {
                            m_config.notificationQuietEndMin = stepMin(m_config.notificationQuietEndMin, 30);
                        }
                        m_config.notificationQuietHoursEnabled = true;
                        if (m_callbacks.onConfigChanged) m_callbacks.onConfigChanged(m_config, true);
                        BuildLayout();
                        RedrawContent();
                        break;
                    }
                    case kCtrlNotifAddMuteDraft: {
                        const std::wstring item = Str::Trim(m_muteAppDraft);
                        if (!item.empty()) {
                            if (!notif_layout::MatchesMutedNotificationApp(item, item, item,
                                                                           m_config.notificationMutedApps)) {
                                m_config.notificationMutedApps.push_back(item);
                            }
                            m_muteAppDraft.clear();
                            BlurTextInput();
                            if (m_callbacks.onConfigChanged) m_callbacks.onConfigChanged(m_config, true);
                            BuildLayout();
                            RedrawContent();
                        }
                        break;
                    }
                    case kCtrlNotifAddRunningMute: {
                        struct RunningMuteChoice {
                            std::wstring displayName;
                            std::wstring exeName;
                            std::wstring normTok;
                        };
                        struct MuteEnumCtx {
                            DWORD selfPid = 0;
                            std::vector<RunningMuteChoice> list;
                        } ctx{GetCurrentProcessId(), {}};

                        EnumWindows(
                            [](HWND h, LPARAM lp) -> BOOL {
                                auto* ec = reinterpret_cast<MuteEnumCtx*>(lp);
                                if (!IsWindowVisible(h)) return TRUE;
                                DWORD pid = 0;
                                GetWindowThreadProcessId(h, &pid);
                                if (pid <= 4 || pid == ec->selfPid) return TRUE;
                                const std::wstring exeName = workarea_logic::QueryProcessExeNameSafe(pid);
                                if (exeName.empty()) return TRUE;
                                const std::wstring tok = notif_layout::NormalizeMuteAppToken(exeName);
                                if (tok.empty() || tok == L"explorer" || tok == L"macdock" ||
                                    tok == L"macdockisland" || tok == L"applicationframehost" ||
                                    tok == L"shellexperiencehost" || tok == L"textinputhost") {
                                    return TRUE;
                                }
                                for (const auto& existing : ec->list) {
                                    if (existing.normTok == tok) return TRUE;
                                }
                                wchar_t titleBuf[96]{};
                                GetWindowTextW(h, titleBuf, ARRAYSIZE(titleBuf));
                                std::wstring label = exeName;
                                if (titleBuf[0] != L'\0') {
                                    std::wstring t = titleBuf;
                                    if (t.size() > 28) t = t.substr(0, 27) + L"…";
                                    label = exeName + L"  —  " + t;
                                }
                                ec->list.push_back({label, exeName, tok});
                                return TRUE;
                            },
                            reinterpret_cast<LPARAM>(&ctx));

                        if (ctx.list.empty()) {
                            MessageBoxW(hwnd, L"当前未检测到可勾选的其他桌面软件，可直接在上方输入框键入应用名称（如「坚果云」）。",
                                        L"Apps silenciadas", MB_OK | MB_ICONINFORMATION);
                            break;
                        }
                        HMENU hMenu = CreatePopupMenu();
                        if (hMenu) {
                            const size_t cnt = std::min<size_t>(ctx.list.size(), 40);
                            for (size_t i = 0; i < cnt; ++i) {
                                const bool already = notif_layout::MatchesMutedNotificationApp(
                                    ctx.list[i].exeName, ctx.list[i].exeName, ctx.list[i].exeName,
                                    m_config.notificationMutedApps);
                                AppendMenuW(hMenu, MF_STRING | (already ? MF_CHECKED : 0),
                                            static_cast<UINT_PTR>(i + 1), ctx.list[i].displayName.c_str());
                            }
                            POINT pt{};
                            GetCursorPos(&pt);
                            const UINT picked = static_cast<UINT>(TrackPopupMenu(
                                hMenu, TPM_RETURNCMD | TPM_NONOTIFY | TPM_LEFTALIGN | TPM_TOPALIGN,
                                pt.x, pt.y, 0, hwnd, nullptr));
                            DestroyMenu(hMenu);
                            if (picked >= 1 && picked <= cnt) {
                                const auto& ch = ctx.list[picked - 1];
                                auto& list = m_config.notificationMutedApps;
                                const bool already = notif_layout::MatchesMutedNotificationApp(
                                    ch.exeName, ch.exeName, ch.exeName, list);
                                if (already) {
                                    list.erase(std::remove_if(list.begin(), list.end(),
                                                              [&](const std::wstring& s) {
                                                                  return notif_layout::MatchesMutedNotificationApp(
                                                                      ch.exeName, ch.exeName, ch.exeName, {s});
                                                              }),
                                               list.end());
                                } else {
                                    list.push_back(ch.exeName);
                                }
                                if (m_callbacks.onConfigChanged) m_callbacks.onConfigChanged(m_config, true);
                                BuildLayout();
                                RedrawContent();
                            }
                        }
                        break;
                    }
                    case kCtrlNotifClearMuted:
                        if (!m_config.notificationMutedApps.empty()) {
                            m_config.notificationMutedApps.clear();
                            if (m_callbacks.onConfigChanged) m_callbacks.onConfigChanged(m_config, true);
                            BuildLayout();
                            RedrawContent();
                        }
                        break;
                }
            }
            return 0;
        }
    }
    return DefWindowProcW(hwnd, msg, wParam, lParam);
}
