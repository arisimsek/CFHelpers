#pragma once

#include <filesystem>
#include <stdexcept>
#include <string>
#include <system_error>

#include <windows.h>

#include "NonCopyable.h"

#define VI_KEY_DOWN 0x1
#define VI_KEY_UP 0x2

#define VI_MOUSE_LEFT_DOWN 0x1
#define VI_MOUSE_LEFT_UP 0x2
#define VI_MOUSE_RIGHT_DOWN 0x4
#define VI_MOUSE_RIGHT_UP 0x8
#define VI_MOUSE_MIDDLE_DOWN 0x10
#define VI_MOUSE_MIDDLE_UP 0x20

class VirtualInput : public NonCopyable
{
    typedef int (*pSimulateMouseButton)(int button);
    typedef int (*pSimulateMouseWheel)(int wheel);
    typedef int (*pSimulatePressKey)(int keycode, int flag);
    typedef int (*pSimulateMouseMove)(int x, int y);
    typedef int (*pSimulateRelativeMouseMove)(int dx, int dy);
    typedef int (*pSimulateInputChar)(char *str);
    typedef int (*pVKConversion)(int vk);

    struct DriverProfile
    {
        const wchar_t *service_name;
        const wchar_t *dll_name;
    };

    // Prefer the current DD HID package, then keep compatibility with older packages.
    inline static constexpr DriverProfile kDriverProfiles[] = {
        {L"ddhid72000", L"hid.72000.dll"},
        {L"ddhid63340", L"ddhid.63340.dll"},
        {L"ddhid60400", L"ddhid60400.dll"},
    };

    static std::filesystem::path GetExecutableDirectory()
    {
        std::wstring executable_path(32768, L'\0');
        const DWORD buffer_size = static_cast<DWORD>(executable_path.size());
        const DWORD length = GetModuleFileNameW(nullptr, executable_path.data(), buffer_size);

        if (length == 0 || length >= buffer_size)
        {
            throw std::runtime_error("Unable to determine the executable directory.");
        }

        executable_path.resize(length);
        return std::filesystem::path(executable_path).parent_path();
    }

    static std::filesystem::path GetDriverDirectory()
    {
        return GetExecutableDirectory() / L"hid_driver";
    }

    static bool IsServiceRunning(const wchar_t *service_name)
    {
        SC_HANDLE hSCM = OpenSCManagerW(nullptr, nullptr, SC_MANAGER_CONNECT);
        if (!hSCM)
        {
            return false;
        }

        SC_HANDLE hService = OpenServiceW(hSCM, service_name, SERVICE_QUERY_STATUS);
        bool running = false;

        if (hService)
        {
            SERVICE_STATUS status{};
            running = QueryServiceStatus(hService, &status) &&
                      status.dwCurrentState == SERVICE_RUNNING;
            CloseServiceHandle(hService);
        }

        CloseServiceHandle(hSCM);
        return running;
    }

    static const DriverProfile *FindActiveDriverProfile()
    {
        const auto driver_directory = GetDriverDirectory();

        for (const auto &profile : kDriverProfiles)
        {
            std::error_code ec;
            const auto dll_path = driver_directory / profile.dll_name;
            if (!std::filesystem::is_regular_file(dll_path, ec) || ec)
            {
                continue;
            }

            if (IsServiceRunning(profile.service_name))
            {
                return &profile;
            }
        }

        return nullptr;
    }

  public:
    static void CheckDriverFileIntegrity()
    {
        const auto driver_directory = GetDriverDirectory();

        for (const auto &profile : kDriverProfiles)
        {
            std::error_code ec;
            if (std::filesystem::is_regular_file(driver_directory / profile.dll_name, ec) && !ec)
            {
                return;
            }
        }

        throw std::runtime_error(
            "Could not find a supported DD HID DLL in the hid_driver directory. "
            "Expected hid.72000.dll, ddhid.63340.dll, or ddhid60400.dll.");
    }

    static bool IsDriverInstalled()
    {
        return FindActiveDriverProfile() != nullptr;
    }

    static VirtualInput &New()
    {
        static VirtualInput instance{};
        return instance;
    }

    ~VirtualInput()
    {
        if (hModule_ != nullptr)
        {
            FreeLibrary(hModule_);
            hModule_ = nullptr;
        }
    }

    pSimulateMouseButton MouseButton = nullptr;
    pSimulateMouseWheel MouseWheel = nullptr;
    pSimulatePressKey PressKey = nullptr;
    pSimulateMouseMove MouseMove = nullptr;
    pSimulateRelativeMouseMove MouseMoveRelative = nullptr;
    pSimulateInputChar InputChar = nullptr;
    pVKConversion VKConversion = nullptr;

    [[nodiscard]] int GetKeyCode(const int vk) const
    {
        switch (vk)
        {
        case VK_LSHIFT:
            return 500;
        case VK_RSHIFT:
            return 511;
        case VK_LCONTROL:
            return 600;
        case VK_LWIN:
            return 601;
        case VK_LMENU:
            return 602;
        case VK_RMENU:
            return 604;
        case VK_RWIN:
            return 605;
        case VK_RCONTROL:
            return 607;
        default:
            return VKConversion(vk);
        }
    }

    void MouseLeftClick(int delay_ms = 6) const
    {
        MouseButton(VI_MOUSE_LEFT_DOWN);
        Sleep(delay_ms);
        MouseButton(VI_MOUSE_LEFT_UP);
    }

    void MouseRightClick(int delay_ms = 6) const
    {
        MouseButton(VI_MOUSE_RIGHT_DOWN);
        Sleep(delay_ms);
        MouseButton(VI_MOUSE_RIGHT_UP);
    }

    void MouseMiddleClick(int delay_ms = 6) const
    {
        MouseButton(VI_MOUSE_MIDDLE_DOWN);
        Sleep(delay_ms);
        MouseButton(VI_MOUSE_MIDDLE_UP);
    }

    // !!! Do not pass in lowercase characters
    void PressCharacterKey(const char key, int delay_ms = 6) const
    {
        int kc = GetKeyCode(key);
        PressKey(kc, VI_KEY_DOWN);
        Sleep(delay_ms);
        PressKey(kc, VI_KEY_UP);
    }

  private:
    VirtualInput()
    {
        const DriverProfile *profile = FindActiveDriverProfile();
        if (!profile)
        {
            (void)::MessageBoxW(
                nullptr,
                L"未检测到正在运行且与 DLL 匹配的 DD HID 驱动。请使用官方驱动包安装 HID 版本，"
                L"并将同版本 DLL 放入程序目录下的 hid_driver 文件夹。",
                L"DD HID 驱动未就绪",
                MB_OK | MB_ICONINFORMATION | MB_DEFBUTTON1);
            throw std::runtime_error("No supported, running DD HID driver/DLL pair was found.");
        }

        const auto dll_path = GetDriverDirectory() / profile->dll_name;
        hModule_ = LoadLibraryW(dll_path.c_str());
        if (!hModule_)
        {
            throw std::runtime_error("Failed to load the DD HID DLL matching the running driver.");
        }

        MouseButton = reinterpret_cast<pSimulateMouseButton>(GetProcAddress(hModule_, "DD_btn"));
        MouseWheel = reinterpret_cast<pSimulateMouseWheel>(GetProcAddress(hModule_, "DD_whl"));
        PressKey = reinterpret_cast<pSimulatePressKey>(GetProcAddress(hModule_, "DD_key"));
        MouseMove = reinterpret_cast<pSimulateMouseMove>(GetProcAddress(hModule_, "DD_mov"));
        MouseMoveRelative = reinterpret_cast<pSimulateRelativeMouseMove>(GetProcAddress(hModule_, "DD_movR"));
        InputChar = reinterpret_cast<pSimulateInputChar>(GetProcAddress(hModule_, "DD_str"));
        VKConversion = reinterpret_cast<pVKConversion>(GetProcAddress(hModule_, "DD_todc"));

        if (!MouseButton || !MouseWheel || !PressKey || !MouseMove || !MouseMoveRelative || !InputChar || !VKConversion)
        {
            FreeLibrary(hModule_);
            hModule_ = nullptr;
            throw std::runtime_error("Unable to obtain the required DD HID function addresses.");
        }

        const int init_result = MouseButton(SIMULATE_MOUSE_BUTTON_INIT);
        if (init_result != 1)
        {
            FreeLibrary(hModule_);
            hModule_ = nullptr;
            throw std::runtime_error("DD HID initialization failed.");
        }
    }

    HMODULE hModule_ = nullptr;
    static constexpr int SIMULATE_MOUSE_BUTTON_INIT = 0b00000000;
};
