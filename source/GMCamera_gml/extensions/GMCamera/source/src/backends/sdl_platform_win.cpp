// Windows: COM for Media Foundation, the privacy setting, device interfaces (hot-plug, where the camera is mounted).
#include "../core/cam_core.h"
#include "sdl_platform.h"
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <initguid.h>
#include <devpkey.h>
#include <cfgmgr32.h>
#include <objbase.h>

#pragma comment(lib, "cfgmgr32.lib")
#pragma comment(lib, "ole32.lib")
#pragma comment(lib, "advapi32.lib")

namespace gmcam {

// KSCATEGORY_VIDEO_CAMERA and KSCATEGORY_CAPTURE (older drivers)
static const GUID kVideoCamera = {0xe5323777, 0xf976, 0x4f5b, {0x9b, 0x55, 0xb9, 0x46, 0x99, 0xc4, 0x6e, 0x44}};
static const GUID kCapture = {0x65e8773d, 0x8f56, 0x11d0, {0xa3, 0xb9, 0x00, 0xa0, 0xc9, 0x22, 0x31, 0x96}};

static std::wstring wide(const std::string& s) {
    const int n = MultiByteToWideChar(CP_UTF8, 0, s.data(), (int)s.size(), nullptr, 0);
    std::wstring w((size_t)n, L'\0');
    MultiByteToWideChar(CP_UTF8, 0, s.data(), (int)s.size(), w.data(), n);
    return w;
}

static thread_local bool t_com = false;
void sdl_platform_thread_begin() { t_com = SUCCEEDED(CoInitializeEx(nullptr, COINIT_MULTITHREADED)); }
void sdl_platform_thread_end() { if (t_com) CoUninitialize(); t_com = false; }

std::string sdl_platform_device_id(void* handle) { return handle ? static_cast<const char*>(handle) : ""; }

bool sdl_platform_present(const std::string& id) {
    if (id.compare(0, 2, "\\\\") != 0) return true; // not an interface path: can't tell
    DEVPROPTYPE type = 0;
    DEVPROP_BOOLEAN on = DEVPROP_FALSE;
    ULONG size = sizeof(on);
    const CONFIGRET r = CM_Get_Device_Interface_PropertyW(wide(id).c_str(), &DEVPKEY_DeviceInterface_Enabled, &type, reinterpret_cast<PBYTE>(&on), &size, 0);
    if (r == CR_SUCCESS && type == DEVPROP_TYPE_BOOLEAN) return on != DEVPROP_FALSE;
    return r != CR_NO_SUCH_DEVICE_INTERFACE;
}

int sdl_platform_facing(const std::string& id) {
    wchar_t instance[MAX_DEVICE_ID_LEN + 1] = {};
    DEVPROPTYPE type = 0;
    ULONG size = sizeof(instance) - sizeof(wchar_t);
    if (CM_Get_Device_Interface_PropertyW(wide(id).c_str(), &DEVPKEY_Device_InstanceId, &type, reinterpret_cast<PBYTE>(instance), &size, 0) != CR_SUCCESS) return kExternal;
    DEVINST dev = 0;
    if (CM_Locate_DevNodeW(&dev, instance, CM_LOCATE_DEVNODE_NORMAL) != CR_SUCCESS) return kExternal;
    // ACPI's _PLD, set by makers of tablets and laptops: on the device or on the composite USB device above it
    for (int up = 0; up < 3; up++) {
        BYTE pld[64] = {};
        size = sizeof(pld);
        if (CM_Get_DevNode_PropertyW(dev, &DEVPKEY_Device_PhysicalDeviceLocation, &type, pld, &size, 0) == CR_SUCCESS && size >= 16) {
            const int panel = (pld[8] >> 3) & 7; // bits 67-69
            if (panel == 4) return kFront;
            if (panel == 5) return kBack;
        }
        if (CM_Get_Parent(&dev, dev, 0) != CR_SUCCESS) break;
    }
    return kExternal;
}

static std::function<void()> g_changed;
static std::mutex g_changed_m;
static HCMNOTIFICATION g_notify[2] = {};
static DWORD CALLBACK on_device(HCMNOTIFICATION, PVOID, CM_NOTIFY_ACTION action, PCM_NOTIFY_EVENT_DATA, DWORD) {
    if (action == CM_NOTIFY_ACTION_DEVICEINTERFACEARRIVAL || action == CM_NOTIFY_ACTION_DEVICEINTERFACEREMOVAL) {
        std::lock_guard<std::mutex> l(g_changed_m);
        if (g_changed) g_changed();
    }
    return ERROR_SUCCESS;
}
bool sdl_platform_watch(std::function<void()> changed) {
    { std::lock_guard<std::mutex> l(g_changed_m); g_changed = std::move(changed); }
    int n = 0;
    for (const GUID* g : {&kVideoCamera, &kCapture}) {
        CM_NOTIFY_FILTER f = {};
        f.cbSize = sizeof(f);
        f.FilterType = CM_NOTIFY_FILTER_TYPE_DEVICEINTERFACE;
        f.u.DeviceInterface.ClassGuid = *g;
        if (!g_notify[n] && CM_Register_Notification(&f, nullptr, on_device, &g_notify[n]) == CR_SUCCESS) n++;
    }
    return n > 0;
}
void sdl_platform_unwatch() {
    for (auto& h : g_notify) { if (h) CM_Unregister_Notification(h); h = nullptr; }
    std::lock_guard<std::mutex> l(g_changed_m);
    g_changed = nullptr;
}

// Settings > Privacy > Camera, for classic desktop programs. Windows has no question to show.
static bool denied(HKEY root, const wchar_t* sub) {
    const std::wstring key = std::wstring(L"Software\\Microsoft\\Windows\\CurrentVersion\\CapabilityAccessManager\\ConsentStore\\webcam") + sub;
    wchar_t v[32] = {};
    DWORD size = sizeof(v) - sizeof(wchar_t);
    return RegGetValueW(root, key.c_str(), L"Value", RRF_RT_REG_SZ, nullptr, v, &size) == ERROR_SUCCESS && _wcsicmp(v, L"Deny") == 0;
}
int platform_permission() {
    if (denied(HKEY_LOCAL_MACHINE, L"")) return kRestricted;
    return denied(HKEY_CURRENT_USER, L"") || denied(HKEY_CURRENT_USER, L"\\NonPackaged") ? kDenied : kGranted;
}
void platform_request_permission(std::function<void(int, std::string)> cb) {
    const int p = platform_permission();
    cb(p, p == kGranted ? "" : "Windows' privacy settings don't let desktop programs use the camera (Settings > Privacy > Camera)");
}

} // namespace gmcam
