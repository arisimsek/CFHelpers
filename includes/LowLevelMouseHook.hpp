#pragma once

#include <windows.h>

#include <functional>
#include <utility>

#include "NonCopyable.h"

class LLMouseHook : public NonCopyable
{
  public:
    static LRESULT CALLBACK InternalHookProc(int nCode, WPARAM wParam, LPARAM lParam)
    {
        if (nCode >= 0 && _user_proc)
        {
            if (const LRESULT result = _user_proc(nCode, wParam, lParam); result != 0)
            {
                return result;
            }
        }
        return CallNextHookEx(_mouse_hook, nCode, wParam, lParam);
    }

    static bool InstallHook(std::function<LRESULT(int, WPARAM, LPARAM)> user_proc)
    {
        if (_mouse_hook != nullptr)
        {
            UninstallHook();
            _mouse_hook = nullptr;
        }

        _user_proc = std::move(user_proc);
        _mouse_hook = SetWindowsHookEx(WH_MOUSE_LL, InternalHookProc, GetModuleHandle(nullptr), 0);
        return true;
    }

    static bool UninstallHook()
    {
        if (_mouse_hook)
        {
            UnhookWindowsHookEx(_mouse_hook);
            _mouse_hook = nullptr;
            return true;
        }

        return false;
    }

  private:
    LLMouseHook() = default;
    ~LLMouseHook()
    {
        UninstallHook();
    }

    static HHOOK _mouse_hook;
    static std::function<LRESULT(int, WPARAM, LPARAM)> _user_proc;
};

HHOOK LLMouseHook::_mouse_hook = nullptr;
std::function<LRESULT(int, WPARAM, LPARAM)> LLMouseHook::_user_proc = nullptr;
