#pragma once

#include <filesystem>
#include <stdexcept>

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

  public:
    static void CheckDriverFileIntegrity()
    {
        auto driver_cwd = std::filesystem::current_path() / "hid_driver";
        auto driver_manager_path = driver_cwd / "ddc.exe";
        auto driver_cat = driver_cwd / "ddhid60400.cat";
        auto driver_inf = driver_cwd / "ddhid60400.inf";
        auto driver_sys = driver_cwd / "ddhid60400.sys";
        auto driver_dll = driver_cwd / "ddhid60400.dll";

        if (!std::filesystem::exists(driver_manager_path))
        {
            throw std::runtime_error("Could not find ddc.exe in the driver directory.");
        }

        if (!std::filesystem::exists(driver_cat))
        {
            throw std::runtime_error("Could not find ddhid60400.cat in the driver directory.");
        }

        if (!std::filesystem::exists(driver_inf))
        {
            throw std::runtime_error("Could not find ddhid60400.inf in the driver directory.");
        }

        if (!std::filesystem::exists(driver_sys))
        {
            throw std::runtime_error("Could not find ddhid60400.sys in the driver directory.");
        }

        if (!std::filesystem::exists(driver_dll))
        {
            throw std::runtime_error("Could not find ddhid60400.dll in the driver directory.");
        }
    }

    static bool IsDriverInstalled()
    {
        SC_HANDLE hSCM = OpenSCManager(nullptr, nullptr, SC_MANAGER_CONNECT);
        if (!hSCM)
        {
            return false;
        }

        SC_HANDLE hService = OpenServiceW(hSCM, L"ddhid60400", SERVICE_QUERY_STATUS);
        bool loaded = false;
        if (hService)
        {
            SERVICE_STATUS status;
            if (QueryServiceStatus(hService, &status))
            {
                loaded = (status.dwCurrentState == SERVICE_RUNNING);
            }
            CloseServiceHandle(hService);
        }
        CloseServiceHandle(hSCM);

        return loaded;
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
        if (!IsDriverInstalled())
        {
            (void)::MessageBoxW(nullptr,
                                L"模拟点击需要安装虚拟鼠标/键盘驱动，请进入程序目录下的 hid_driver "
                                L"文件夹，安装驱动后再次尝试启动程序。",
                                L"缺少必要的前置依赖", MB_OK | MB_ICONINFORMATION | MB_DEFBUTTON1);
            throw std::runtime_error("Virtual mouse/keyboard driver not installed.");
        }

        hModule_ = LoadLibraryW(L"./hid_driver/ddhid60400.dll");
        if (!hModule_)
        {
            throw std::runtime_error("Failed to load dd.dll");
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
            throw std::runtime_error("Unable to obtain function address.");
        }

        int init_result = MouseButton(SIMULATE_MOUSE_BUTTON_INIT);
        if (init_result != 1)
        {
            FreeLibrary(hModule_);
            hModule_ = nullptr;
            throw std::runtime_error("Initialization failed.");
        }
    }

    HMODULE hModule_;
    static constexpr int SIMULATE_MOUSE_BUTTON_INIT = 0b00000000;
};
