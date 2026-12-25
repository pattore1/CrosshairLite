// WinToolLite.cpp — Crosshair + Resolution Switcher + Digital Vibrance / Saturation
// Pure Win32 API (x64), zero external SDKs, minimal RAM/CPU footprint.
// Hotkeys: F8 = Crosshair ON/OFF, F9 = Mostra/Nascondi UI, F10 = Vibrance ON/OFF

#define UNICODE
#define _UNICODE
#define NOMINMAX
#define WIN32_LEAN_AND_MEAN

#if !defined(_WIN64)
#error "Compila WinToolLite a 64 bit (x64) per compatibilita con nvapi64.dll e atiadlxx.dll."
#endif

#include <windows.h>
#include <commctrl.h>
#include <shellapi.h>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cmath>
#include <vector>
#include <string>
#include <algorithm>

#ifdef _MSC_VER
#pragma comment(lib, "user32.lib")
#pragma comment(lib, "gdi32.lib")
#pragma comment(lib, "comctl32.lib")
#pragma comment(lib, "shell32.lib")
#endif

// ---------------------------------------------------------------------------
// Costanti UI e Tray
// ---------------------------------------------------------------------------
static constexpr UINT WM_TRAYICON = WM_APP + 1;
static constexpr UINT TRAY_UID = 1;
static constexpr int HK_CROSSHAIR = 1;
static constexpr int HK_UI = 2;
static constexpr int HK_VIBRANCE = 3;

enum {
    ID_MONITOR_CB = 1001,
    ID_RES_CB,
    ID_RES_APPLY,
    ID_RES_RESTORE,
    ID_BACKEND_CB,
    ID_VIB_SLIDER,
    ID_VIB_TOGGLE_BTN,
    ID_RESTORE_EXIT_CHK,
    ID_CH_ENABLE_CHK,
    ID_CH_STYLE_CB,
    ID_CH_LEN_SL,
    ID_CH_GAP_SL,
    ID_CH_THICK_SL,
    ID_CH_DOT_SL,
    ID_CH_OUTLINE_SL,
    ID_CH_ALPHA_SL,
    ID_CH_R_ED,
    ID_CH_G_ED,
    ID_CH_B_ED,
    ID_CH_OFFX_ED,
    ID_CH_OFFY_ED,
    ID_PRE_GREEN,
    ID_PRE_CYAN,
    ID_PRE_RED,
    ID_PRE_WHITE,
    ID_SAVE_BTN,
    ID_HIDE_BTN,
    ID_TRAY_SHOW = 2001,
    ID_TRAY_CROSSHAIR,
    ID_TRAY_VIBRANCE,
    ID_TRAY_EXIT
};

enum BackendPref {
    BACKEND_AUTO = 0,
    BACKEND_NVIDIA = 1,
    BACKEND_AMD = 2,
    BACKEND_MAGAPI = 3
};

enum CrosshairStyle {
    STYLE_CROSS = 0,
    STYLE_CROSS_DOT = 1,
    STYLE_DOT = 2,
    STYLE_CIRCLE_DOT = 3
};

// ---------------------------------------------------------------------------
// Configurazione persistente (.ini)
// ---------------------------------------------------------------------------
struct Config {
    int monitorIdx = 0;
    int backendPref = BACKEND_AUTO;
    int vibrancePct = 100;      // 0..200 (100 = neutro)
    int vibranceSavedPct = 140; // preset quando premi F10 per attivare
    int restoreOnExit = 1;

    int chEnabled = 1;
    int chStyle = STYLE_CROSS_DOT;
    int chLen = 8;
    int chGap = 3;
    int chThick = 2;
    int chDot = 2;
    int chOutline = 1;
    int chAlpha = 255;
    int chR = 0, chG = 255, chB = 0;
    int chOffX = 0, chOffY = 0;
};

static Config g_cfg;
static wchar_t g_iniPath[MAX_PATH] = {};

static void InitIniPath() {
    GetModuleFileNameW(nullptr, g_iniPath, MAX_PATH);
    wchar_t* slash = wcsrchr(g_iniPath, L'\\');
    if (slash) *(slash + 1) = L'\0';
    wcscat(g_iniPath, L"wintoollite.ini");
}

static int IniInt(const wchar_t* sec, const wchar_t* key, int def) {
    return GetPrivateProfileIntW(sec, key, def, g_iniPath);
}

static void IniWriteInt(const wchar_t* sec, const wchar_t* key, int val) {
    wchar_t buf[32];
    swprintf(buf, 32, L"%d", val);
    WritePrivateProfileStringW(sec, key, buf, g_iniPath);
}

static void LoadConfig() {
    InitIniPath();
    g_cfg.monitorIdx       = std::max(0, IniInt(L"General", L"MonitorIdx", 0));
    g_cfg.backendPref      = std::clamp(IniInt(L"General", L"Backend", BACKEND_AUTO), 0, 3);
    g_cfg.vibrancePct      = std::clamp(IniInt(L"Color", L"VibrancePct", 100), 0, 200);
    g_cfg.vibranceSavedPct = std::clamp(IniInt(L"Color", L"PresetPct", 150), 0, 200);
    g_cfg.restoreOnExit    = IniInt(L"Color", L"RestoreOnExit", 1) ? 1 : 0;

    g_cfg.chEnabled = IniInt(L"Crosshair", L"Enabled", 1) ? 1 : 0;
    g_cfg.chStyle   = std::clamp(IniInt(L"Crosshair", L"Style", STYLE_CROSS_DOT), 0, 3);
    g_cfg.chLen     = std::clamp(IniInt(L"Crosshair", L"Length", 8), 1, 60);
    g_cfg.chGap     = std::clamp(IniInt(L"Crosshair", L"Gap", 3), 0, 40);
    g_cfg.chThick   = std::clamp(IniInt(L"Crosshair", L"Thickness", 2), 1, 16);
    g_cfg.chDot     = std::clamp(IniInt(L"Crosshair", L"Dot", 2), 0, 16);
    g_cfg.chOutline = std::clamp(IniInt(L"Crosshair", L"Outline", 1), 0, 4);
    g_cfg.chAlpha   = std::clamp(IniInt(L"Crosshair", L"Alpha", 255), 20, 255);
    g_cfg.chR       = std::clamp(IniInt(L"Crosshair", L"R", 0), 0, 255);
    g_cfg.chG       = std::clamp(IniInt(L"Crosshair", L"G", 255), 0, 255);
    g_cfg.chB       = std::clamp(IniInt(L"Crosshair", L"B", 0), 0, 255);
    g_cfg.chOffX    = std::clamp(IniInt(L"Crosshair", L"OffsetX", 0), -500, 500);
    g_cfg.chOffY    = std::clamp(IniInt(L"Crosshair", L"OffsetY", 0), -500, 500);
}

static void SaveConfig() {
    IniWriteInt(L"General", L"MonitorIdx", g_cfg.monitorIdx);
    IniWriteInt(L"General", L"Backend", g_cfg.backendPref);
    IniWriteInt(L"Color", L"VibrancePct", g_cfg.vibrancePct);
    IniWriteInt(L"Color", L"PresetPct", g_cfg.vibranceSavedPct);
    IniWriteInt(L"Color", L"RestoreOnExit", g_cfg.restoreOnExit);

    IniWriteInt(L"Crosshair", L"Enabled", g_cfg.chEnabled);
    IniWriteInt(L"Crosshair", L"Style", g_cfg.chStyle);
    IniWriteInt(L"Crosshair", L"Length", g_cfg.chLen);
    IniWriteInt(L"Crosshair", L"Gap", g_cfg.chGap);
    IniWriteInt(L"Crosshair", L"Thickness", g_cfg.chThick);
    IniWriteInt(L"Crosshair", L"Dot", g_cfg.chDot);
    IniWriteInt(L"Crosshair", L"Outline", g_cfg.chOutline);
    IniWriteInt(L"Crosshair", L"Alpha", g_cfg.chAlpha);
    IniWriteInt(L"Crosshair", L"R", g_cfg.chR);
    IniWriteInt(L"Crosshair", L"G", g_cfg.chG);
    IniWriteInt(L"Crosshair", L"B", g_cfg.chB);
    IniWriteInt(L"Crosshair", L"OffsetX", g_cfg.chOffX);
    IniWriteInt(L"Crosshair", L"OffsetY", g_cfg.chOffY);
}

// ---------------------------------------------------------------------------
// Utility DPI e conversione stringhe
// ---------------------------------------------------------------------------
static float g_dpiScale = 1.0f;
static int S(int px) { return static_cast<int>(std::lround(px * g_dpiScale)); }

static void EnableDpiAwareness() {
    HMODULE u32 = GetModuleHandleW(L"user32.dll");
    if (!u32) return;
    using SetCtxFn = BOOL(WINAPI*)(HANDLE);
    auto fn = reinterpret_cast<SetCtxFn>(GetProcAddress(u32, "SetProcessDpiAwarenessContext"));
    if (fn) {
        // DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2 = (HANDLE)-4
        fn(reinterpret_cast<HANDLE>(static_cast<INT_PTR>(-4)));
    }
}

static void RefreshDpiScale(HWND hwnd) {
    HMODULE u32 = GetModuleHandleW(L"user32.dll");
    if (u32) {
        using GetDpiFn = UINT(WINAPI*)(HWND);
        auto fn = reinterpret_cast<GetDpiFn>(GetProcAddress(u32, "GetDpiForWindow"));
        if (fn) {
            UINT dpi = fn(hwnd);
            if (dpi > 0) { g_dpiScale = static_cast<float>(dpi) / 96.0f; return; }
        }
    }
    HDC hdc = GetDC(nullptr);
    g_dpiScale = hdc ? static_cast<float>(GetDeviceCaps(hdc, LOGPIXELSY)) / 96.0f : 1.0f;
    if (hdc) ReleaseDC(nullptr, hdc);
}

static std::string WideToAnsi(const wchar_t* ws) {
    char buf[256] = {};
    WideCharToMultiByte(CP_ACP, 0, ws, -1, buf, sizeof(buf) - 1, nullptr, nullptr);
    return buf;
}

static int MapPctToRange(int pct, int minV, int defV, int maxV) {
    pct = std::clamp(pct, 0, 200);
    if (pct <= 100) {
        return minV + static_cast<int>(std::lround((defV - minV) * (pct / 100.0)));
    }
    return defV + static_cast<int>(std::lround((maxV - defV) * ((pct - 100) / 100.0)));
}

static int MapRangeToPct(int val, int minV, int defV, int maxV) {
    if (val <= defV) {
        int span = std::max(1, defV - minV);
        return std::clamp(static_cast<int>(std::lround((val - minV) * 100.0 / span)), 0, 100);
    }
    int span = std::max(1, maxV - defV);
    return std::clamp(100 + static_cast<int>(std::lround((val - defV) * 100.0 / span)), 100, 200);
}

// ---------------------------------------------------------------------------
// Backend Colore Unificato: NVIDIA (NVAPI) / AMD (ADL) / Windows MagAPI
// ---------------------------------------------------------------------------
struct NV_DISPLAY_DVC_INFO_EX {
    unsigned int version;
    int currentLevel;
    int minLevel;
    int maxLevel;
    int defaultLevel;
};

static constexpr int ADL_MAX_PATH = 256;
static constexpr int ADL_DISPLAY_COLOR_SATURATION = (1 << 2);
static constexpr int ADL_DISPLAY_DISPLAYINFO_DISPLAYCONNECTED = 0x00000001;
static constexpr int ADL_DISPLAY_DISPLAYINFO_DISPLAYMAPPED    = 0x00000002;

struct ADLAdapterInfo {
    int iSize;
    int iAdapterIndex;
    char strUDID[ADL_MAX_PATH];
    int iBusNumber;
    int iDeviceNumber;
    int iFunctionNumber;
    int iVendorID;
    char strAdapterName[ADL_MAX_PATH];
    char strDisplayName[ADL_MAX_PATH];
    int iPresent;
    int iExist;
    char strDriverPath[ADL_MAX_PATH];
    char strDriverPathExt[ADL_MAX_PATH];
    char strPNPString[ADL_MAX_PATH];
    int iOSDisplayIndex;
};

struct ADLDisplayID {
    int iDisplayLogicalIndex;
    int iDisplayPhysicalIndex;
    int iDisplayLogicalAdapterIndex;
    int iDisplayPhysicalAdapterIndex;
};

struct ADLDisplayInfo {
    ADLDisplayID displayID;
    int iDisplayControllerIndex;
    char strDisplayName[ADL_MAX_PATH];
    char strDisplayManufacturerName[ADL_MAX_PATH];
    int iDisplayType;
    int iDisplayOutputType;
    int iDisplayConnector;
    int iDisplayInfoMask;
    int iDisplayInfoValue;
};

static void* __cdecl AdlAlloc(int iSize) {
    return std::malloc(static_cast<size_t>(std::max(1, iSize)));
}

struct MyMagColorEffect {
    float transform[5][5];
};

class ColorBackend {
public:
    enum ActiveType { NONE, NVIDIA, AMD, MAGAPI };

    ActiveType active = NONE;
    int origPct = 100;
    bool hasOriginal = false;

    void Shutdown(bool restore) {
        if (restore && hasOriginal && active != NONE) {
            ApplyPct(origPct);
        }
        ShutdownNvidia();
        ShutdownAmd();
        ShutdownMag();
        active = NONE;
        hasOriginal = false;
    }

    bool Init(int pref, const wchar_t* monitorDevice) {
        Shutdown(false);
        std::string devAnsi = monitorDevice ? WideToAnsi(monitorDevice) : "";

        if (pref == BACKEND_NVIDIA) return InitNvidia(devAnsi);
        if (pref == BACKEND_AMD)    return InitAmd(devAnsi);
        if (pref == BACKEND_MAGAPI) return InitMag();

        // Auto: NVIDIA -> AMD -> Windows Magnification API
        if (InitNvidia(devAnsi)) return true;
        if (InitAmd(devAnsi))    return true;
        return InitMag();
    }

    bool ApplyPct(int pct) {
        pct = std::clamp(pct, 0, 200);
        if (active == NVIDIA) return ApplyNvidia(pct);
        if (active == AMD)    return ApplyAmd(pct);
        if (active == MAGAPI) return ApplyMag(pct);
        return false;
    }

    const wchar_t* Name() const {
        switch (active) {
            case NVIDIA: return L"NVIDIA (NVAPI HW)";
            case AMD:    return L"AMD (ADL HW)";
            case MAGAPI: return L"Universale (MagAPI DWM)";
            default:     return L"Nessuno";
        }
    }

private:
    // --- NVIDIA NVAPI ---
    using NvQueryFn = void* (*)(unsigned int);
    using NvInitFn = int (*)();
    using NvUnloadFn = int (*)();
    using NvEnumDispFn = int (*)(unsigned int, void**);
    using NvAssocDispFn = int (*)(const char*, void**);
    using NvGetDvcExFn = int (*)(void*, unsigned int, NV_DISPLAY_DVC_INFO_EX*);
    using NvSetDvcExFn = int (*)(void*, unsigned int, NV_DISPLAY_DVC_INFO_EX*);

    HMODULE hNv = nullptr;
    NvUnloadFn nvUnload = nullptr;
    NvGetDvcExFn nvGetDvcEx = nullptr;
    NvSetDvcExFn nvSetDvcEx = nullptr;
    void* nvDisp = nullptr;
    NV_DISPLAY_DVC_INFO_EX nvBase = {};

    bool InitNvidia(const std::string& devAnsi) {
        hNv = LoadLibraryW(L"nvapi64.dll");
        if (!hNv) return false;
        auto q = reinterpret_cast<NvQueryFn>(GetProcAddress(hNv, "nvapi_QueryInterface"));
        if (!q) { ShutdownNvidia(); return false; }

        auto nvInit   = reinterpret_cast<NvInitFn>(q(0x0150E828));
        nvUnload      = reinterpret_cast<NvUnloadFn>(q(0xD22BDD7E));
        auto nvEnum   = reinterpret_cast<NvEnumDispFn>(q(0x9ABDD40D));
        auto nvAssoc  = reinterpret_cast<NvAssocDispFn>(q(0x35C29134));
        nvGetDvcEx    = reinterpret_cast<NvGetDvcExFn>(q(0x0E45002D));
        nvSetDvcEx    = reinterpret_cast<NvSetDvcExFn>(q(0x4A82C2B1));

        if (!nvInit || !nvGetDvcEx || !nvSetDvcEx || nvInit() != 0) {
            ShutdownNvidia();
            return false;
        }
        nvDisp = nullptr;
        if (!devAnsi.empty() && nvAssoc && nvAssoc(devAnsi.c_str(), &nvDisp) != 0) {
            nvDisp = nullptr;
        }
        if (!nvDisp && (!nvEnum || nvEnum(0, &nvDisp) != 0)) {
            ShutdownNvidia();
            return false;
        }

        nvBase = {};
        nvBase.version = static_cast<unsigned int>(sizeof(NV_DISPLAY_DVC_INFO_EX)) | 0x10000u;
        if (nvGetDvcEx(nvDisp, 0, &nvBase) != 0 || nvBase.maxLevel <= nvBase.minLevel) {
            ShutdownNvidia();
            return false;
        }

        active = NVIDIA;
        origPct = MapRangeToPct(nvBase.currentLevel, nvBase.minLevel, nvBase.defaultLevel, nvBase.maxLevel);
        hasOriginal = true;
        return true;
    }

    bool ApplyNvidia(int pct) {
        if (!nvSetDvcEx || !nvDisp) return false;
        NV_DISPLAY_DVC_INFO_EX info = nvBase;
        info.version = static_cast<unsigned int>(sizeof(NV_DISPLAY_DVC_INFO_EX)) | 0x10000u;
        info.currentLevel = MapPctToRange(pct, nvBase.minLevel, nvBase.defaultLevel, nvBase.maxLevel);
        return nvSetDvcEx(nvDisp, 0, &info) == 0;
    }

    void ShutdownNvidia() {
        if (hNv) {
            if (nvUnload) nvUnload();
            FreeLibrary(hNv);
            hNv = nullptr;
        }
        nvUnload = nullptr;
        nvGetDvcEx = nullptr;
        nvSetDvcEx = nullptr;
        nvDisp = nullptr;
    }

    // --- AMD ADL (atiadlxx.dll) ---
    using AdlMallocFn = void* (__cdecl*)(int);
    using AdlCreateFn = int (*)(AdlMallocFn, int);
    using AdlDestroyFn = int (*)();
    using AdlNumAdaptersFn = int (*)(int*);
    using AdlAdapterInfoFn = int (*)(ADLAdapterInfo*, int);
    using AdlDisplayInfoFn = int (*)(int, int*, ADLDisplayInfo**, int);
    using AdlColorGetFn = int (*)(int, int, int, int*, int*, int*, int*, int*);
    using AdlColorSetFn = int (*)(int, int, int, int);

    HMODULE hAdl = nullptr;
    AdlDestroyFn adlDestroy = nullptr;
    AdlColorSetFn adlColorSet = nullptr;
    int adlAdapter = -1;
    int adlDisplay = -1;
    int adlMin = 0, adlDef = 100, adlMax = 200;

    bool InitAmd(const std::string& devAnsi) {
        hAdl = LoadLibraryW(L"atiadlxx.dll");
        if (!hAdl) return false;

        auto adlCreate = reinterpret_cast<AdlCreateFn>(GetProcAddress(hAdl, "ADL_Main_Control_Create"));
        adlDestroy     = reinterpret_cast<AdlDestroyFn>(GetProcAddress(hAdl, "ADL_Main_Control_Destroy"));
        auto adlNum    = reinterpret_cast<AdlNumAdaptersFn>(GetProcAddress(hAdl, "ADL_Adapter_NumberOfAdapters_Get"));
        auto adlInfo   = reinterpret_cast<AdlAdapterInfoFn>(GetProcAddress(hAdl, "ADL_Adapter_AdapterInfo_Get"));
        auto adlDisp   = reinterpret_cast<AdlDisplayInfoFn>(GetProcAddress(hAdl, "ADL_Display_DisplayInfo_Get"));
        auto adlGet    = reinterpret_cast<AdlColorGetFn>(GetProcAddress(hAdl, "ADL_Display_Color_Get"));
        adlColorSet    = reinterpret_cast<AdlColorSetFn>(GetProcAddress(hAdl, "ADL_Display_Color_Set"));

        if (!adlCreate || !adlDestroy || !adlNum || !adlInfo || !adlDisp || !adlGet || !adlColorSet) {
            ShutdownAmd();
            return false;
        }
        if (adlCreate(AdlAlloc, 1) != 0) {
            ShutdownAmd();
            return false;
        }

        int numAdapters = 0;
        if (adlNum(&numAdapters) != 0 || numAdapters <= 0) {
            ShutdownAmd();
            return false;
        }

        std::vector<ADLAdapterInfo> adapters(static_cast<size_t>(numAdapters));
        if (adlInfo(adapters.data(), numAdapters * static_cast<int>(sizeof(ADLAdapterInfo))) != 0) {
            ShutdownAmd();
            return false;
        }

        int fallbackAdapter = -1, fallbackDisplay = -1;
        adlAdapter = -1;
        adlDisplay = -1;

        for (int i = 0; i < numAdapters; ++i) {
            const auto& ad = adapters[i];
            if (!ad.iPresent || !ad.iExist) continue;

            bool nameMatch = (!devAnsi.empty() && _stricmp(ad.strDisplayName, devAnsi.c_str()) == 0);
            int numDisp = 0;
            ADLDisplayInfo* dispInfos = nullptr;
            if (adlDisp(ad.iAdapterIndex, &numDisp, &dispInfos, 0) != 0 || !dispInfos) continue;

            for (int j = 0; j < numDisp; ++j) {
                const int mask = ADL_DISPLAY_DISPLAYINFO_DISPLAYCONNECTED | ADL_DISPLAY_DISPLAYINFO_DISPLAYMAPPED;
                if ((dispInfos[j].iDisplayInfoValue & mask) != mask) continue;
                int dispIdx = dispInfos[j].displayID.iDisplayLogicalIndex;
                int adapterIdx = dispInfos[j].displayID.iDisplayLogicalAdapterIndex;

                if (fallbackAdapter < 0) {
                    fallbackAdapter = adapterIdx;
                    fallbackDisplay = dispIdx;
                }
                if (nameMatch) {
                    adlAdapter = adapterIdx;
                    adlDisplay = dispIdx;
                    break;
                }
            }
            std::free(dispInfos);
            if (adlAdapter >= 0) break;
        }

        if (adlAdapter < 0) {
            adlAdapter = fallbackAdapter;
            adlDisplay = fallbackDisplay;
        }
        if (adlAdapter < 0 || adlDisplay < 0) {
            ShutdownAmd();
            return false;
        }

        int cur = 100, def = 100, mn = 0, mx = 200, step = 1;
        if (adlGet(adlAdapter, adlDisplay, ADL_DISPLAY_COLOR_SATURATION, &cur, &def, &mn, &mx, &step) != 0 || mx <= mn) {
            ShutdownAmd();
            return false;
        }

        adlMin = mn; adlDef = def; adlMax = mx;
        active = AMD;
        origPct = MapRangeToPct(cur, adlMin, adlDef, adlMax);
        hasOriginal = true;
        return true;
    }

    bool ApplyAmd(int pct) {
        if (!adlColorSet || adlAdapter < 0 || adlDisplay < 0) return false;
        int val = MapPctToRange(pct, adlMin, adlDef, adlMax);
        return adlColorSet(adlAdapter, adlDisplay, ADL_DISPLAY_COLOR_SATURATION, val) == 0;
    }

    void ShutdownAmd() {
        if (hAdl) {
            if (adlDestroy) adlDestroy();
            FreeLibrary(hAdl);
            hAdl = nullptr;
        }
        adlDestroy = nullptr;
        adlColorSet = nullptr;
        adlAdapter = -1;
        adlDisplay = -1;
    }

    // --- Windows Magnification API (fallback universale DWM) ---
    using MagInitFn = BOOL(WINAPI*)();
    using MagUninitFn = BOOL(WINAPI*)();
    using MagSetEffectFn = BOOL(WINAPI*)(MyMagColorEffect*);

    HMODULE hMag = nullptr;
    MagUninitFn magUninit = nullptr;
    MagSetEffectFn magSetEffect = nullptr;
    bool magInited = false;

    bool InitMag() {
        hMag = LoadLibraryW(L"Magnification.dll");
        if (!hMag) return false;
        auto magInit = reinterpret_cast<MagInitFn>(GetProcAddress(hMag, "MagInitialize"));
        magUninit    = reinterpret_cast<MagUninitFn>(GetProcAddress(hMag, "MagUninitialize"));
        magSetEffect = reinterpret_cast<MagSetEffectFn>(GetProcAddress(hMag, "MagSetFullscreenColorEffect"));
        if (!magInit || !magUninit || !magSetEffect || !magInit()) {
            ShutdownMag();
            return false;
        }
        magInited = true;
        active = MAGAPI;
        origPct = 100;
        hasOriginal = true;
        return true;
    }

    bool ApplyMag(int pct) {
        if (!magInited || !magSetEffect) return false;
        float s = static_cast<float>(pct) / 100.0f;
        // Pesi luminanza Rec.709 (moltiplicazione vettore riga * matrice 5x5)
        float sr = (1.0f - s) * 0.2126f;
        float sg = (1.0f - s) * 0.7152f;
        float sb = (1.0f - s) * 0.0722f;

        MyMagColorEffect m = {{
            { sr + s, sr,     sr,     0.0f, 0.0f },
            { sg,     sg + s, sg,     0.0f, 0.0f },
            { sb,     sb,     sb + s, 0.0f, 0.0f },
            { 0.0f,   0.0f,   0.0f,   1.0f, 0.0f },
            { 0.0f,   0.0f,   0.0f,   0.0f, 1.0f }
        }};
        return magSetEffect(&m) != FALSE;
    }

    void ShutdownMag() {
        if (magInited && magSetEffect) {
            MyMagColorEffect id = {{
                { 1, 0, 0, 0, 0 },
                { 0, 1, 0, 0, 0 },
                { 0, 0, 1, 0, 0 },
                { 0, 0, 0, 1, 0 },
                { 0, 0, 0, 0, 1 }
            }};
            magSetEffect(&id);
        }
        if (magInited && magUninit) magUninit();
        if (hMag) FreeLibrary(hMag);
        hMag = nullptr;
        magUninit = nullptr;
        magSetEffect = nullptr;
        magInited = false;
    }
};

// ---------------------------------------------------------------------------
// Gestione Monitor e Risoluzioni (Win32 universale)
// ---------------------------------------------------------------------------
struct MonitorEntry {
    wchar_t device[CCHDEVICENAME] = {};
    RECT rect = {};
    bool primary = false;
    DEVMODEW initialMode = {};
    bool hasInitialMode = false;
};

static std::vector<MonitorEntry> g_monitors;
struct DisplayModeEntry {
    DEVMODEW mode;
    bool custom;
};
static std::vector<DisplayModeEntry> g_modes;
static std::vector<int> g_resComboModes;
static int g_lastResSelection = -1;

static BOOL CALLBACK MonEnumProc(HMONITOR hMon, HDC, LPRECT, LPARAM) {
    MONITORINFOEXW mi = {};
    mi.cbSize = sizeof(mi);
    if (GetMonitorInfoW(hMon, &mi)) {
        MonitorEntry e;
        wcsncpy(e.device, mi.szDevice, CCHDEVICENAME - 1);
        e.rect = mi.rcMonitor;
        e.primary = (mi.dwFlags & MONITORINFOF_PRIMARY) != 0;
        e.initialMode.dmSize = sizeof(DEVMODEW);
        if (EnumDisplaySettingsW(e.device, ENUM_CURRENT_SETTINGS, &e.initialMode)) {
            e.hasInitialMode = true;
        }
        g_monitors.push_back(e);
    }
    return TRUE;
}

static void RefreshMonitors() {
    g_monitors.clear();
    EnumDisplayMonitors(nullptr, nullptr, MonEnumProc, 0);
    if (g_monitors.empty()) return;
    std::stable_sort(g_monitors.begin(), g_monitors.end(),
        [](const MonitorEntry& a, const MonitorEntry& b) { return a.primary > b.primary; });
    if (g_cfg.monitorIdx >= static_cast<int>(g_monitors.size())) g_cfg.monitorIdx = 0;
}

static void RefreshResolutionsForSelected() {
    g_modes.clear();
    if (g_monitors.empty()) return;
    const wchar_t* dev = g_monitors[g_cfg.monitorIdx].device;

    auto AddMode = [](const DEVMODEW& dm, bool custom) {
        if (dm.dmPelsWidth < 640 || dm.dmPelsHeight < 480) return;
        for (const auto& m : g_modes) {
            if (m.mode.dmPelsWidth == dm.dmPelsWidth &&
                m.mode.dmPelsHeight == dm.dmPelsHeight &&
                m.mode.dmDisplayFrequency == dm.dmDisplayFrequency &&
                m.mode.dmBitsPerPel == dm.dmBitsPerPel &&
                m.mode.dmDisplayFlags == dm.dmDisplayFlags) {
                return;
            }
        }
        g_modes.push_back({ dm, custom });
    };

    // The numbered list is the standard Windows mode set. Modes found only in
    // the raw or registry lists are grouped separately as driver/custom modes.
    DEVMODEW dm = {};
    dm.dmSize = sizeof(dm);
    for (DWORD i = 0; EnumDisplaySettingsExW(dev, i, &dm, EDS_ROTATEDMODE); ++i) {
        AddMode(dm, false);
        dm = {};
        dm.dmSize = sizeof(dm);
    }

    dm = {};
    dm.dmSize = sizeof(dm);
    if (EnumDisplaySettingsExW(dev, ENUM_CURRENT_SETTINGS, &dm, EDS_ROTATEDMODE)) {
        AddMode(dm, true);
    }

    dm = {};
    dm.dmSize = sizeof(dm);
    for (DWORD i = 0; EnumDisplaySettingsExW(dev, i, &dm, EDS_RAWMODE); ++i) {
        AddMode(dm, true);
        dm = {};
        dm.dmSize = sizeof(dm);
    }

    dm = {};
    dm.dmSize = sizeof(dm);
    for (DWORD i = 0; EnumDisplaySettingsExW(dev, i, &dm, EDS_RAWMODE | EDS_ROTATEDMODE); ++i) {
        AddMode(dm, true);
        dm = {};
        dm.dmSize = sizeof(dm);
    }

    dm = {};
    dm.dmSize = sizeof(dm);
    if (EnumDisplaySettingsExW(dev, ENUM_REGISTRY_SETTINGS, &dm, EDS_ROTATEDMODE)) {
        AddMode(dm, true);
    }

    std::sort(g_modes.begin(), g_modes.end(), [](const DisplayModeEntry& a, const DisplayModeEntry& b) {
        if (a.mode.dmPelsWidth != b.mode.dmPelsWidth) return a.mode.dmPelsWidth > b.mode.dmPelsWidth;
        if (a.mode.dmPelsHeight != b.mode.dmPelsHeight) return a.mode.dmPelsHeight > b.mode.dmPelsHeight;
        return a.mode.dmDisplayFrequency > b.mode.dmDisplayFrequency;
    });
}

// ---------------------------------------------------------------------------
// Globali finestre e stato
// ---------------------------------------------------------------------------
static HINSTANCE g_hInst = nullptr;
static HWND g_hwndOverlay = nullptr;
static HWND g_hwndUI = nullptr;
static HFONT g_hFont = nullptr;
static ColorBackend g_color;
static bool g_updatingUI = false;
static bool g_vibBoosted = false;

static HWND g_cbMon, g_cbRes, g_cbBackend, g_slVib, g_lblVib, g_chkRestExit;
static HWND g_chkCh, g_cbStyle, g_slLen, g_slGap, g_slThick, g_slDot, g_slOut, g_slAlpha;
static HWND g_edR, g_edG, g_edB, g_edOffX, g_edOffY, g_lblStatus;

static void SetStatus(const wchar_t* msg) {
    if (g_lblStatus) SetWindowTextW(g_lblStatus, msg);
}

// ---------------------------------------------------------------------------
// Rendering Crosshair 32-bit ARGB premoltiplicato (UpdateLayeredWindow)
// ---------------------------------------------------------------------------
static void BlendPixel(uint32_t* px, int size, int x, int y, int r, int g, int b, int a) {
    if (x < 0 || y < 0 || x >= size || y >= size || a <= 0) return;
    uint32_t dst = px[y * size + x];
    int da = (dst >> 24) & 0xFF;
    int dr = (dst >> 16) & 0xFF;
    int dg = (dst >> 8) & 0xFF;
    int db = dst & 0xFF;

    int sr = (r * a + 127) / 255;
    int sg = (g * a + 127) / 255;
    int sb = (b * a + 127) / 255;
    int inv = 255 - a;

    int oa = a + (da * inv + 127) / 255;
    int or_ = std::min(255, sr + (dr * inv + 127) / 255);
    int og  = std::min(255, sg + (dg * inv + 127) / 255);
    int ob  = std::min(255, sb + (db * inv + 127) / 255);

    px[y * size + x] = (static_cast<uint32_t>(oa) << 24) |
                       (static_cast<uint32_t>(or_) << 16) |
                       (static_cast<uint32_t>(og) << 8) |
                       static_cast<uint32_t>(ob);
}

static void FillRectPx(uint32_t* px, int size, int x0, int y0, int x1, int y1, int r, int g, int b, int a) {
    for (int y = y0; y <= y1; ++y)
        for (int x = x0; x <= x1; ++x)
            BlendPixel(px, size, x, y, r, g, b, a);
}

static void DrawRingPx(uint32_t* px, int size, int cx, int cy, float rad, float halfThick, int r, int g, int b, int a) {
    float rIn = std::max(0.0f, rad - halfThick);
    float rOut = rad + halfThick;
    for (int y = 0; y < size; ++y) {
        for (int x = 0; x < size; ++x) {
            float dx = static_cast<float>(x - cx);
            float dy = static_cast<float>(y - cy);
            float d = std::sqrt(dx * dx + dy * dy);
            if (d >= rIn && d <= rOut) {
                BlendPixel(px, size, x, y, r, g, b, a);
            }
        }
    }
}

static void UpdateOverlay() {
    if (!g_hwndOverlay) return;
    if (!g_cfg.chEnabled || g_monitors.empty()) {
        ShowWindow(g_hwndOverlay, SW_HIDE);
        return;
    }

    int extent = std::max(g_cfg.chGap + g_cfg.chLen, g_cfg.chDot) + g_cfg.chThick + g_cfg.chOutline + 4;
    int size = std::max(33, extent * 2 + 1); // sempre dispari per pixel centrale esatto
    int cx = size / 2;
    int cy = size / 2;

    BITMAPINFO bmi = {};
    bmi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    bmi.bmiHeader.biWidth = size;
    bmi.bmiHeader.biHeight = -size; // top-down
    bmi.bmiHeader.biPlanes = 1;
    bmi.bmiHeader.biBitCount = 32;
    bmi.bmiHeader.biCompression = BI_RGB;

    HDC screenDC = GetDC(nullptr);
    HDC memDC = CreateCompatibleDC(screenDC);
    void* bits = nullptr;
    HBITMAP hBmp = CreateDIBSection(screenDC, &bmi, DIB_RGB_COLORS, &bits, nullptr, 0);
    HGDIOBJ oldObj = SelectObject(memDC, hBmp);

    uint32_t* px = static_cast<uint32_t*>(bits);
    std::memset(px, 0, static_cast<size_t>(size) * size * sizeof(uint32_t));

    int t0 = -g_cfg.chThick / 2;
    int t1 = t0 + g_cfg.chThick - 1;
    int o = g_cfg.chOutline;
    int a = g_cfg.chAlpha;
    int r = g_cfg.chR, g = g_cfg.chG, b = g_cfg.chB;

    auto drawCrossPass = [&](int pr, int pg, int pb, int pa, int pad) {
        if (g_cfg.chStyle == STYLE_CROSS || g_cfg.chStyle == STYLE_CROSS_DOT) {
            int g0 = g_cfg.chGap;
            int g1 = g_cfg.chGap + g_cfg.chLen - 1;
            // Orizzontale sin / dx
            FillRectPx(px, size, cx - g1 - pad, cy + t0 - pad, cx - g0 + pad, cy + t1 + pad, pr, pg, pb, pa);
            FillRectPx(px, size, cx + g0 - pad, cy + t0 - pad, cx + g1 + pad, cy + t1 + pad, pr, pg, pb, pa);
            // Verticale su / giu
            FillRectPx(px, size, cx + t0 - pad, cy - g1 - pad, cx + t1 + pad, cy - g0 + pad, pr, pg, pb, pa);
            FillRectPx(px, size, cx + t0 - pad, cy + g0 - pad, cx + t1 + pad, cy + g1 + pad, pr, pg, pb, pa);
        }
        if (g_cfg.chStyle == STYLE_CIRCLE_DOT) {
            float rad = static_cast<float>(std::max(4, g_cfg.chLen));
            DrawRingPx(px, size, cx, cy, rad, static_cast<float>(g_cfg.chThick) * 0.5f + pad, pr, pg, pb, pa);
        }
        if ((g_cfg.chStyle == STYLE_DOT || g_cfg.chStyle == STYLE_CROSS_DOT || g_cfg.chStyle == STYLE_CIRCLE_DOT) && g_cfg.chDot > 0) {
            int d0 = -g_cfg.chDot / 2;
            int d1 = d0 + g_cfg.chDot - 1;
            FillRectPx(px, size, cx + d0 - pad, cy + d0 - pad, cx + d1 + pad, cy + d1 + pad, pr, pg, pb, pa);
        }
    };

    if (o > 0) drawCrossPass(0, 0, 0, a, o);
    drawCrossPass(r, g, b, a, 0);

    const RECT& rc = g_monitors[g_cfg.monitorIdx].rect;
    POINT dstPos = {
        (rc.left + rc.right - size) / 2 + g_cfg.chOffX,
        (rc.top + rc.bottom - size) / 2 + g_cfg.chOffY
    };
    POINT srcPos = { 0, 0 };
    SIZE winSize = { size, size };
    BLENDFUNCTION bf = { AC_SRC_OVER, 0, 255, AC_SRC_ALPHA };

    UpdateLayeredWindow(g_hwndOverlay, screenDC, &dstPos, &winSize, memDC, &srcPos, 0, &bf, ULW_ALPHA);
    SetWindowPos(g_hwndOverlay, HWND_TOPMOST, dstPos.x, dstPos.y, size, size, SWP_NOACTIVATE | SWP_SHOWWINDOW);

    SelectObject(memDC, oldObj);
    DeleteObject(hBmp);
    DeleteDC(memDC);
    ReleaseDC(nullptr, screenDC);
}

// ---------------------------------------------------------------------------
// Aggiornamento UI da stato
// ---------------------------------------------------------------------------
static void PopulateResCombo() {
    SendMessageW(g_cbRes, CB_RESETCONTENT, 0, 0);
    g_resComboModes.clear();
    const wchar_t* dev = g_monitors.empty() ? nullptr : g_monitors[g_cfg.monitorIdx].device;
    DEVMODEW cur = {};
    cur.dmSize = sizeof(cur);
    if (dev) EnumDisplaySettingsW(dev, ENUM_CURRENT_SETTINGS, &cur);

    int sel = -1;
    int firstModeRow = -1;
    auto addSection = [&](bool custom, const wchar_t* label) {
        bool hasModes = false;
        for (const auto& mode : g_modes) {
            if (mode.custom == custom) {
                hasModes = true;
                break;
            }
        }
        SendMessageW(g_cbRes, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(label));
        g_resComboModes.push_back(-1);
        if (!hasModes) {
            const wchar_t* emptyLabel = custom
                ? L"(nessuna modalita' personalizzata rilevata)"
                : L"(nessuna modalita' standard rilevata)";
            SendMessageW(g_cbRes, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(emptyLabel));
            g_resComboModes.push_back(-1);
            return;
        }

        for (size_t i = 0; i < g_modes.size(); ++i) {
            const auto& mode = g_modes[i].mode;
            if (g_modes[i].custom != custom) continue;

            wchar_t buf[64];
            swprintf(buf, 64, L"%lu x %lu @ %lu Hz",
                mode.dmPelsWidth, mode.dmPelsHeight, mode.dmDisplayFrequency);
            int row = static_cast<int>(SendMessageW(g_cbRes, CB_ADDSTRING, 0,
                reinterpret_cast<LPARAM>(buf)));
            g_resComboModes.push_back(static_cast<int>(i));
            if (firstModeRow < 0) firstModeRow = row;
            if (mode.dmPelsWidth == cur.dmPelsWidth &&
                mode.dmPelsHeight == cur.dmPelsHeight &&
                mode.dmDisplayFrequency == cur.dmDisplayFrequency) {
                sel = row;
            }
        }
    };

    addSection(true, L"--- RISOLUZIONI PERSONALIZZATE ---");
    addSection(false, L"--- RISOLUZIONI STANDARD WINDOWS ---");
    if (sel < 0) sel = firstModeRow;
    g_lastResSelection = sel;
    if (sel >= 0) SendMessageW(g_cbRes, CB_SETCURSEL, sel, 0);
}

static void SyncUIFromConfig() {
    g_updatingUI = true;
    SendMessageW(g_cbMon, CB_RESETCONTENT, 0, 0);
    for (size_t i = 0; i < g_monitors.size(); ++i) {
        const auto& m = g_monitors[i];
        wchar_t buf[128];
        swprintf(buf, 128, L"%s%s (%ldx%ld)", m.device, m.primary ? L" [Principale]" : L"",
            m.rect.right - m.rect.left, m.rect.bottom - m.rect.top);
        SendMessageW(g_cbMon, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(buf));
    }
    if (!g_monitors.empty()) SendMessageW(g_cbMon, CB_SETCURSEL, g_cfg.monitorIdx, 0);
    PopulateResCombo();

    SendMessageW(g_cbBackend, CB_SETCURSEL, g_cfg.backendPref, 0);
    SendMessageW(g_slVib, TBM_SETPOS, TRUE, g_cfg.vibrancePct);
    wchar_t vbuf[128];
    swprintf(vbuf, 128, L"Saturazione: %d%%   |   Attivo: %s", g_cfg.vibrancePct, g_color.Name());
    SetWindowTextW(g_lblVib, vbuf);

    SendMessageW(g_chkRestExit, BM_SETCHECK, g_cfg.restoreOnExit ? BST_CHECKED : BST_UNCHECKED, 0);
    SendMessageW(g_chkCh, BM_SETCHECK, g_cfg.chEnabled ? BST_CHECKED : BST_UNCHECKED, 0);
    SendMessageW(g_cbStyle, CB_SETCURSEL, g_cfg.chStyle, 0);
    SendMessageW(g_slLen, TBM_SETPOS, TRUE, g_cfg.chLen);
    SendMessageW(g_slGap, TBM_SETPOS, TRUE, g_cfg.chGap);
    SendMessageW(g_slThick, TBM_SETPOS, TRUE, g_cfg.chThick);
    SendMessageW(g_slDot, TBM_SETPOS, TRUE, g_cfg.chDot);
    SendMessageW(g_slOut, TBM_SETPOS, TRUE, g_cfg.chOutline);
    SendMessageW(g_slAlpha, TBM_SETPOS, TRUE, g_cfg.chAlpha);

    auto setIntEdit = [](HWND ed, int v) {
        wchar_t b[16];
        swprintf(b, 16, L"%d", v);
        SetWindowTextW(ed, b);
    };
    setIntEdit(g_edR, g_cfg.chR);
    setIntEdit(g_edG, g_cfg.chG);
    setIntEdit(g_edB, g_cfg.chB);
    setIntEdit(g_edOffX, g_cfg.chOffX);
    setIntEdit(g_edOffY, g_cfg.chOffY);
    g_updatingUI = false;
}

static int GetIntEdit(HWND ed, int fallback, int minV, int maxV) {
    wchar_t b[32] = {};
    GetWindowTextW(ed, b, 31);
    if (b[0] == L'\0') return fallback;
    wchar_t* end = nullptr;
    long val = wcstol(b, &end, 10);
    if (end == b) return fallback;
    return std::clamp(static_cast<int>(val), minV, maxV);
}

static void ReinitColorBackend(bool applyCurrent) {
    const wchar_t* dev = g_monitors.empty() ? nullptr : g_monitors[g_cfg.monitorIdx].device;
    bool ok = g_color.Init(g_cfg.backendPref, dev);
    if (ok && applyCurrent) g_color.ApplyPct(g_cfg.vibrancePct);

    wchar_t vbuf[128];
    swprintf(vbuf, 128, L"Saturazione: %d%%   |   Attivo: %s", g_cfg.vibrancePct, g_color.Name());
    if (g_lblVib) SetWindowTextW(g_lblVib, vbuf);
    SetStatus(ok ? L"Backend colore inizializzato." : L"Backend richiesto non disponibile su questa GPU.");
}

static void ToggleVibrancePreset() {
    if (!g_vibBoosted) {
        if (g_cfg.vibrancePct == 100) g_cfg.vibrancePct = g_cfg.vibranceSavedPct;
        g_vibBoosted = true;
    } else {
        if (g_cfg.vibrancePct != 100) g_cfg.vibranceSavedPct = g_cfg.vibrancePct;
        g_cfg.vibrancePct = 100;
        g_vibBoosted = false;
    }
    g_color.ApplyPct(g_cfg.vibrancePct);
    SyncUIFromConfig();
}

// ---------------------------------------------------------------------------
// Costruzione controlli Win32
// ---------------------------------------------------------------------------
static HWND AddCtrl(const wchar_t* cls, const wchar_t* txt, DWORD style, int x, int y, int w, int h, int id = 0, DWORD exStyle = 0) {
    HWND c = CreateWindowExW(exStyle, cls, txt, style | WS_CHILD | WS_VISIBLE,
        S(x), S(y), S(w), S(h), g_hwndUI, reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)), g_hInst, nullptr);
    if (g_hFont) SendMessageW(c, WM_SETFONT, reinterpret_cast<WPARAM>(g_hFont), TRUE);
    return c;
}

static HWND AddSlider(int x, int y, int w, int minV, int maxV, int id) {
    HWND s = AddCtrl(TRACKBAR_CLASSW, L"", TBS_HORZ | TBS_NOTICKS | WS_TABSTOP, x, y, w, 22, id);
    SendMessageW(s, TBM_SETRANGE, TRUE, MAKELPARAM(minV, maxV));
    return s;
}

static void BuildUI(HWND hwnd) {
    g_hwndUI = hwnd;
    RefreshDpiScale(hwnd);
    g_hFont = CreateFontW(-S(13), 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
        DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY, DEFAULT_PITCH, L"Segoe UI");

    // Gruppo 1: Monitor e Risoluzione
    AddCtrl(L"BUTTON", L"1. Monitor e Risoluzione (NVIDIA / AMD / Intel)", BS_GROUPBOX, 12, 10, 480, 102);
    AddCtrl(L"STATIC", L"Monitor:", 0, 24, 34, 65, 20);
    g_cbMon = AddCtrl(L"COMBOBOX", L"", CBS_DROPDOWNLIST | WS_VSCROLL | WS_TABSTOP, 92, 30, 386, 180, ID_MONITOR_CB);

    AddCtrl(L"STATIC", L"Risoluzione:", 0, 24, 68, 72, 20);
    g_cbRes = AddCtrl(L"COMBOBOX", L"", CBS_DROPDOWNLIST | WS_VSCROLL | WS_TABSTOP, 92, 64, 210, 240, ID_RES_CB);
    AddCtrl(L"BUTTON", L"Applica", BS_PUSHBUTTON | WS_TABSTOP, 310, 63, 78, 26, ID_RES_APPLY);
    AddCtrl(L"BUTTON", L"Ripristina", BS_PUSHBUTTON | WS_TABSTOP, 396, 63, 82, 26, ID_RES_RESTORE);
    AddCtrl(L"STATIC", L"Scaling (stretched / bande nere): imposta in NVIDIA Control Panel o AMD Adrenalin.", 0, 24, 92, 456, 16);

    // Gruppo 2: Digital Vibrance / Saturazione
    AddCtrl(L"BUTTON", L"2. Digital Vibrance / Saturazione (F10 Toggle)", BS_GROUPBOX, 12, 120, 480, 120);
    AddCtrl(L"STATIC", L"Backend:", 0, 24, 146, 65, 20);
    g_cbBackend = AddCtrl(L"COMBOBOX", L"", CBS_DROPDOWNLIST | WS_TABSTOP, 92, 142, 210, 140, ID_BACKEND_CB);
    SendMessageW(g_cbBackend, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(L"Auto (NVIDIA -> AMD -> MagAPI)"));
    SendMessageW(g_cbBackend, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(L"NVIDIA (NVAPI)"));
    SendMessageW(g_cbBackend, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(L"AMD (ADL)"));
    SendMessageW(g_cbBackend, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(L"Universale (MagAPI DWM)"));
    AddCtrl(L"BUTTON", L"Preset F10", BS_PUSHBUTTON | WS_TABSTOP, 310, 141, 88, 25, ID_VIB_TOGGLE_BTN);

    g_lblVib = AddCtrl(L"STATIC", L"Saturazione: 100%", 0, 24, 174, 454, 18);
    g_slVib = AddSlider(24, 194, 454, 0, 200, ID_VIB_SLIDER);
    g_chkRestExit = AddCtrl(L"BUTTON", L"Ripristina colore originale all'uscita", BS_AUTOCHECKBOX | WS_TABSTOP, 24, 218, 290, 18, ID_RESTORE_EXIT_CHK);

    // Gruppo 3: Crosshair
    AddCtrl(L"BUTTON", L"3. Crosshair Fisso al Centro (F8 ON/OFF)", BS_GROUPBOX, 12, 248, 480, 232);
    g_chkCh = AddCtrl(L"BUTTON", L"Attiva Crosshair", BS_AUTOCHECKBOX | WS_TABSTOP, 24, 272, 140, 20, ID_CH_ENABLE_CHK);
    AddCtrl(L"STATIC", L"Stile:", 0, 180, 274, 38, 20);
    g_cbStyle = AddCtrl(L"COMBOBOX", L"", CBS_DROPDOWNLIST | WS_TABSTOP, 222, 270, 160, 140, ID_CH_STYLE_CB);
    SendMessageW(g_cbStyle, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(L"Croce"));
    SendMessageW(g_cbStyle, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(L"Croce + Punto"));
    SendMessageW(g_cbStyle, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(L"Solo Punto"));
    SendMessageW(g_cbStyle, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(L"Cerchio + Punto"));

    AddCtrl(L"STATIC", L"Lunghezza:", 0, 24, 304, 72, 18); g_slLen   = AddSlider(100, 302, 140, 1, 60, ID_CH_LEN_SL);
    AddCtrl(L"STATIC", L"Gap:",       0, 256, 304, 62, 18); g_slGap  = AddSlider(322, 302, 154, 0, 40, ID_CH_GAP_SL);
    AddCtrl(L"STATIC", L"Spessore:",  0, 24, 334, 72, 18); g_slThick = AddSlider(100, 332, 140, 1, 16, ID_CH_THICK_SL);
    AddCtrl(L"STATIC", L"Punto:",     0, 256, 334, 62, 18); g_slDot  = AddSlider(322, 332, 154, 0, 16, ID_CH_DOT_SL);
    AddCtrl(L"STATIC", L"Contorno:",  0, 24, 364, 72, 18); g_slOut   = AddSlider(100, 362, 140, 0, 4, ID_CH_OUTLINE_SL);
    AddCtrl(L"STATIC", L"Opacita:",   0, 256, 364, 62, 18); g_slAlpha = AddSlider(322, 362, 154, 20, 255, ID_CH_ALPHA_SL);

    AddCtrl(L"STATIC", L"Colore RGB:", 0, 24, 402, 76, 18);
    g_edR = AddCtrl(L"EDIT", L"0",   WS_BORDER | ES_NUMBER | WS_TABSTOP, 104, 399, 44, 22, ID_CH_R_ED);
    g_edG = AddCtrl(L"EDIT", L"255", WS_BORDER | ES_NUMBER | WS_TABSTOP, 154, 399, 44, 22, ID_CH_G_ED);
    g_edB = AddCtrl(L"EDIT", L"0",   WS_BORDER | ES_NUMBER | WS_TABSTOP, 204, 399, 44, 22, ID_CH_B_ED);
    AddCtrl(L"BUTTON", L"Verde",  BS_PUSHBUTTON, 258, 398, 52, 24, ID_PRE_GREEN);
    AddCtrl(L"BUTTON", L"Ciano",  BS_PUSHBUTTON, 314, 398, 52, 24, ID_PRE_CYAN);
    AddCtrl(L"BUTTON", L"Rosso",  BS_PUSHBUTTON, 370, 398, 52, 24, ID_PRE_RED);
    AddCtrl(L"BUTTON", L"Bianco", BS_PUSHBUTTON, 426, 398, 52, 24, ID_PRE_WHITE);

    AddCtrl(L"STATIC", L"Offset X:", 0, 24, 438, 60, 18);
    g_edOffX = AddCtrl(L"EDIT", L"0", WS_BORDER | WS_TABSTOP, 88, 435, 52, 22, ID_CH_OFFX_ED);
    AddCtrl(L"STATIC", L"Offset Y:", 0, 160, 438, 60, 18);
    g_edOffY = AddCtrl(L"EDIT", L"0", WS_BORDER | WS_TABSTOP, 224, 435, 52, 22, ID_CH_OFFY_ED);
    AddCtrl(L"STATIC", L"F9: Nascondi / Apri pannello", 0, 298, 438, 180, 18);

    AddCtrl(L"BUTTON", L"Salva INI", BS_PUSHBUTTON | WS_TABSTOP, 12, 488, 100, 28, ID_SAVE_BTN);
    AddCtrl(L"BUTTON", L"Riduci nella Tray", BS_PUSHBUTTON | WS_TABSTOP, 120, 488, 130, 28, ID_HIDE_BTN);
    g_lblStatus = AddCtrl(L"STATIC", L"Pronto.", 0, 260, 493, 232, 20);
}

// ---------------------------------------------------------------------------
// Tray Icon e Window Procedures
// ---------------------------------------------------------------------------
static void AddTrayIcon(HWND hwnd) {
    NOTIFYICONDATAW nid = {};
    nid.cbSize = sizeof(nid);
    nid.hWnd = hwnd;
    nid.uID = TRAY_UID;
    nid.uFlags = NIF_ICON | NIF_MESSAGE | NIF_TIP;
    nid.uCallbackMessage = WM_TRAYICON;
    nid.hIcon = LoadIconW(nullptr, IDI_APPLICATION);
    wcscpy(nid.szTip, L"WinToolLite (F8: Crosshair | F9: UI | F10: Vibrance)");
    Shell_NotifyIconW(NIM_ADD, &nid);
}

static void RemoveTrayIcon(HWND hwnd) {
    NOTIFYICONDATAW nid = {};
    nid.cbSize = sizeof(nid);
    nid.hWnd = hwnd;
    nid.uID = TRAY_UID;
    Shell_NotifyIconW(NIM_DELETE, &nid);
}

static void ShowTrayMenu(HWND hwnd) {
    POINT pt;
    GetCursorPos(&pt);
    HMENU menu = CreatePopupMenu();
    AppendMenuW(menu, MF_STRING, ID_TRAY_SHOW, L"Apri pannello (F9)");
    AppendMenuW(menu, MF_STRING | (g_cfg.chEnabled ? MF_CHECKED : 0), ID_TRAY_CROSSHAIR, L"Crosshair attivo (F8)");
    AppendMenuW(menu, MF_STRING, ID_TRAY_VIBRANCE, L"Toggle Vibrance (F10)");
    AppendMenuW(menu, MF_SEPARATOR, 0, nullptr);
    AppendMenuW(menu, MF_STRING, ID_TRAY_EXIT, L"Esci");
    SetForegroundWindow(hwnd);
    TrackPopupMenu(menu, TPM_RIGHTBUTTON, pt.x, pt.y, 0, hwnd, nullptr);
    DestroyMenu(menu);
}

static LRESULT CALLBACK OverlayProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    if (msg == WM_NCHITTEST) return HTTRANSPARENT;
    return DefWindowProcW(hwnd, msg, wParam, lParam);
}

static LRESULT CALLBACK UIProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    switch (msg) {
        case WM_CREATE:
            BuildUI(hwnd);
            RefreshMonitors();
            RefreshResolutionsForSelected();
            ReinitColorBackend(true);
            SyncUIFromConfig();
            UpdateOverlay();
            AddTrayIcon(hwnd);
            RegisterHotKey(hwnd, HK_CROSSHAIR, 0, VK_F8);
            RegisterHotKey(hwnd, HK_UI, 0, VK_F9);
            RegisterHotKey(hwnd, HK_VIBRANCE, 0, VK_F10);
            return 0;

        case WM_HOTKEY:
            if (wParam == HK_CROSSHAIR) {
                g_cfg.chEnabled = !g_cfg.chEnabled;
                if (!g_updatingUI) SendMessageW(g_chkCh, BM_SETCHECK, g_cfg.chEnabled ? BST_CHECKED : BST_UNCHECKED, 0);
                UpdateOverlay();
            } else if (wParam == HK_UI) {
                ShowWindow(hwnd, IsWindowVisible(hwnd) ? SW_HIDE : SW_SHOW);
                if (IsWindowVisible(hwnd)) SetForegroundWindow(hwnd);
            } else if (wParam == HK_VIBRANCE) {
                ToggleVibrancePreset();
            }
            return 0;

        case WM_TRAYICON:
            if (lParam == WM_RBUTTONUP) ShowTrayMenu(hwnd);
            else if (lParam == WM_LBUTTONDBLCLK) { ShowWindow(hwnd, SW_SHOW); SetForegroundWindow(hwnd); }
            return 0;

        case WM_DISPLAYCHANGE:
            RefreshMonitors();
            RefreshResolutionsForSelected();
            PopulateResCombo();
            UpdateOverlay();
            return 0;

        case WM_HSCROLL: {
            if (g_updatingUI) return 0;
            HWND src = reinterpret_cast<HWND>(lParam);
            if (src == g_slVib) {
                g_cfg.vibrancePct = static_cast<int>(SendMessageW(g_slVib, TBM_GETPOS, 0, 0));
                if (g_cfg.vibrancePct != 100) { g_cfg.vibranceSavedPct = g_cfg.vibrancePct; g_vibBoosted = true; }
                g_color.ApplyPct(g_cfg.vibrancePct);
                wchar_t vbuf[128];
                swprintf(vbuf, 128, L"Saturazione: %d%%   |   Attivo: %s", g_cfg.vibrancePct, g_color.Name());
                SetWindowTextW(g_lblVib, vbuf);
            } else if (src == g_slLen)   { g_cfg.chLen = static_cast<int>(SendMessageW(g_slLen, TBM_GETPOS, 0, 0)); UpdateOverlay(); }
            else if (src == g_slGap)     { g_cfg.chGap = static_cast<int>(SendMessageW(g_slGap, TBM_GETPOS, 0, 0)); UpdateOverlay(); }
            else if (src == g_slThick)   { g_cfg.chThick = static_cast<int>(SendMessageW(g_slThick, TBM_GETPOS, 0, 0)); UpdateOverlay(); }
            else if (src == g_slDot)     { g_cfg.chDot = static_cast<int>(SendMessageW(g_slDot, TBM_GETPOS, 0, 0)); UpdateOverlay(); }
            else if (src == g_slOut)     { g_cfg.chOutline = static_cast<int>(SendMessageW(g_slOut, TBM_GETPOS, 0, 0)); UpdateOverlay(); }
            else if (src == g_slAlpha)   { g_cfg.chAlpha = static_cast<int>(SendMessageW(g_slAlpha, TBM_GETPOS, 0, 0)); UpdateOverlay(); }
            return 0;
        }

        case WM_COMMAND: {
            if (g_updatingUI) return 0;
            int id = LOWORD(wParam);
            int code = HIWORD(wParam);

            switch (id) {
                case ID_TRAY_SHOW:
                    ShowWindow(hwnd, SW_SHOW); SetForegroundWindow(hwnd); break;
                case ID_TRAY_CROSSHAIR:
                    SendMessageW(hwnd, WM_HOTKEY, HK_CROSSHAIR, 0); break;
                case ID_TRAY_VIBRANCE:
                    ToggleVibrancePreset(); break;
                case ID_TRAY_EXIT:
                    DestroyWindow(hwnd); break;

                case ID_RES_CB:
                    if (code == CBN_SELCHANGE) {
                        int row = static_cast<int>(SendMessageW(g_cbRes, CB_GETCURSEL, 0, 0));
                        if (row >= 0 && row < static_cast<int>(g_resComboModes.size()) &&
                            g_resComboModes[row] < 0) {
                            SendMessageW(g_cbRes, CB_SETCURSEL, g_lastResSelection, 0);
                        } else if (row >= 0) {
                            g_lastResSelection = row;
                        }
                    }
                    break;

                case ID_MONITOR_CB:
                    if (code == CBN_SELCHANGE) {
                        g_cfg.monitorIdx = static_cast<int>(SendMessageW(g_cbMon, CB_GETCURSEL, 0, 0));
                        RefreshResolutionsForSelected();
                        PopulateResCombo();
                        ReinitColorBackend(true);
                        UpdateOverlay();
                    }
                    break;

                case ID_RES_APPLY: {
                    int idx = static_cast<int>(SendMessageW(g_cbRes, CB_GETCURSEL, 0, 0));
                    if (!g_monitors.empty() && idx >= 0 &&
                        idx < static_cast<int>(g_resComboModes.size()) &&
                        g_resComboModes[idx] >= 0) {
                        DEVMODEW dm = g_modes[g_resComboModes[idx]].mode;
                        LONG r = ChangeDisplaySettingsExW(g_monitors[g_cfg.monitorIdx].device, &dm, nullptr, CDS_UPDATEREGISTRY, nullptr);
                        if (r == DISP_CHANGE_SUCCESSFUL) {
                            RefreshMonitors();
                            RefreshResolutionsForSelected();
                            PopulateResCombo();
                            UpdateOverlay();
                            SetStatus(L"Risoluzione applicata.");
                        } else {
                            wchar_t eb[96];
                            swprintf(eb, 96, L"Errore cambio risoluzione (codice %ld).", r);
                            SetStatus(eb);
                        }
                    } else {
                        SetStatus(L"Seleziona una risoluzione, non l'intestazione di una sezione.");
                    }
                    break;
                }

                case ID_RES_RESTORE:
                    if (!g_monitors.empty() && g_monitors[g_cfg.monitorIdx].hasInitialMode) {
                        DEVMODEW dm = g_monitors[g_cfg.monitorIdx].initialMode;
                        LONG r = ChangeDisplaySettingsExW(g_monitors[g_cfg.monitorIdx].device, &dm, nullptr, CDS_UPDATEREGISTRY, nullptr);
                        if (r == DISP_CHANGE_SUCCESSFUL) {
                            RefreshMonitors();
                            PopulateResCombo();
                            UpdateOverlay();
                            SetStatus(L"Risoluzione iniziale ripristinata.");
                        }
                    }
                    break;

                case ID_BACKEND_CB:
                    if (code == CBN_SELCHANGE) {
                        g_cfg.backendPref = static_cast<int>(SendMessageW(g_cbBackend, CB_GETCURSEL, 0, 0));
                        ReinitColorBackend(true);
                    }
                    break;

                case ID_VIB_TOGGLE_BTN:
                    ToggleVibrancePreset();
                    break;

                case ID_RESTORE_EXIT_CHK:
                    g_cfg.restoreOnExit = (SendMessageW(g_chkRestExit, BM_GETCHECK, 0, 0) == BST_CHECKED) ? 1 : 0;
                    break;

                case ID_CH_ENABLE_CHK:
                    g_cfg.chEnabled = (SendMessageW(g_chkCh, BM_GETCHECK, 0, 0) == BST_CHECKED) ? 1 : 0;
                    UpdateOverlay();
                    break;

                case ID_CH_STYLE_CB:
                    if (code == CBN_SELCHANGE) {
                        g_cfg.chStyle = static_cast<int>(SendMessageW(g_cbStyle, CB_GETCURSEL, 0, 0));
                        UpdateOverlay();
                    }
                    break;

                case ID_CH_R_ED: case ID_CH_G_ED: case ID_CH_B_ED:
                    if (code == EN_CHANGE) {
                        g_cfg.chR = GetIntEdit(g_edR, g_cfg.chR, 0, 255);
                        g_cfg.chG = GetIntEdit(g_edG, g_cfg.chG, 0, 255);
                        g_cfg.chB = GetIntEdit(g_edB, g_cfg.chB, 0, 255);
                        UpdateOverlay();
                    }
                    break;

                case ID_CH_OFFX_ED: case ID_CH_OFFY_ED:
                    if (code == EN_CHANGE) {
                        g_cfg.chOffX = GetIntEdit(g_edOffX, g_cfg.chOffX, -500, 500);
                        g_cfg.chOffY = GetIntEdit(g_edOffY, g_cfg.chOffY, -500, 500);
                        UpdateOverlay();
                    }
                    break;

                case ID_PRE_GREEN: g_cfg.chR = 0;   g_cfg.chG = 255; g_cfg.chB = 0;   SyncUIFromConfig(); UpdateOverlay(); break;
                case ID_PRE_CYAN:  g_cfg.chR = 0;   g_cfg.chG = 255; g_cfg.chB = 255; SyncUIFromConfig(); UpdateOverlay(); break;
                case ID_PRE_RED:   g_cfg.chR = 255; g_cfg.chG = 40;  g_cfg.chB = 40;  SyncUIFromConfig(); UpdateOverlay(); break;
                case ID_PRE_WHITE: g_cfg.chR = 255; g_cfg.chG = 255; g_cfg.chB = 255; SyncUIFromConfig(); UpdateOverlay(); break;

                case ID_SAVE_BTN:
                    SaveConfig();
                    SetStatus(L"Salvato in wintoollite.ini.");
                    break;

                case ID_HIDE_BTN:
                    ShowWindow(hwnd, SW_HIDE);
                    break;
            }
            return 0;
        }

        case WM_CLOSE:
            ShowWindow(hwnd, SW_HIDE); // resta nella tray
            return 0;

        case WM_DESTROY:
            SaveConfig();
            g_color.Shutdown(g_cfg.restoreOnExit != 0);
            UnregisterHotKey(hwnd, HK_CROSSHAIR);
            UnregisterHotKey(hwnd, HK_UI);
            UnregisterHotKey(hwnd, HK_VIBRANCE);
            RemoveTrayIcon(hwnd);
            if (g_hwndOverlay) { DestroyWindow(g_hwndOverlay); g_hwndOverlay = nullptr; }
            if (g_hFont) { DeleteObject(g_hFont); g_hFont = nullptr; }
            PostQuitMessage(0);
            return 0;
    }
    return DefWindowProcW(hwnd, msg, wParam, lParam);
}

int WINAPI wWinMain(HINSTANCE hInst, HINSTANCE, LPWSTR, int nCmdShow) {
    HANDLE hMutex = CreateMutexW(nullptr, TRUE, L"Local\\WinToolLite_SingleInstance");
    if (GetLastError() == ERROR_ALREADY_EXISTS) {
        if (hMutex) CloseHandle(hMutex);
        return 0;
    }

    g_hInst = hInst;
    EnableDpiAwareness();
    LoadConfig();

    INITCOMMONCONTROLSEX icc = { sizeof(icc), ICC_BAR_CLASSES | ICC_STANDARD_CLASSES };
    InitCommonControlsEx(&icc);

    WNDCLASSEXW wcOvr = {};
    wcOvr.cbSize = sizeof(wcOvr);
    wcOvr.lpfnWndProc = OverlayProc;
    wcOvr.hInstance = hInst;
    wcOvr.lpszClassName = L"WinToolLiteOverlay";
    RegisterClassExW(&wcOvr);

    g_hwndOverlay = CreateWindowExW(
        WS_EX_LAYERED | WS_EX_TRANSPARENT | WS_EX_TOPMOST | WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE,
        L"WinToolLiteOverlay", L"", WS_POPUP, 0, 0, 1, 1, nullptr, nullptr, hInst, nullptr);

    WNDCLASSEXW wcUI = {};
    wcUI.cbSize = sizeof(wcUI);
    wcUI.lpfnWndProc = UIProc;
    wcUI.hInstance = hInst;
    wcUI.hCursor = LoadCursorW(nullptr, IDC_ARROW);
    wcUI.hbrBackground = reinterpret_cast<HBRUSH>(COLOR_WINDOW + 1);
    wcUI.lpszClassName = L"WinToolLiteUI";
    RegisterClassExW(&wcUI);

    RefreshDpiScale(nullptr);
    HWND hwndUI = CreateWindowExW(0, L"WinToolLiteUI", L"WinToolLite — Crosshair / Risoluzione / Vibrance",
        WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX,
        CW_USEDEFAULT, CW_USEDEFAULT, S(522), S(568), nullptr, nullptr, hInst, nullptr);

    ShowWindow(hwndUI, nCmdShow);
    UpdateWindow(hwndUI);

    MSG msg;
    while (GetMessageW(&msg, nullptr, 0, 0) > 0) {
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }

    if (hMutex) CloseHandle(hMutex);
    return static_cast<int>(msg.wParam);
}