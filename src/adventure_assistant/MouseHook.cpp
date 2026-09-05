#include "MouseHook.h"

#include <windows.h>

#include "Debug.h"
#include "Global.h"

namespace
{
// state
HHOOK _hMouseHook = nullptr;
bool _detectingNextClick = false;
POINT _clickPosition = {-1, -1};

// callback
LRESULT CALLBACK MouseHookProc(int nCode, WPARAM wParam, LPARAM lParam)
{
    if (nCode >= 0 && _detectingNextClick && wParam == WM_LBUTTONUP)
    {
        const auto *pMouseStruct = reinterpret_cast<MSLLHOOKSTRUCT *>(lParam);

        // update click position
        _clickPosition.x = pMouseStruct->pt.x;
        _clickPosition.y = pMouseStruct->pt.y;

        // we cannot remove the mouse hook within the callback, so we need to set a flag
        _detectingNextClick = false;
        Debug::Print("Mouse hook detected click.");
    }

    // pass the event to the next hook in the chain
    return CallNextHookEx(_hMouseHook, nCode, wParam, lParam);
}
}

namespace MouseHook
{

void DetectNextClick()
{
    // reset click position
    _clickPosition = {-1, -1};

    // if the mouse hook is already set, remove it first
    if (_hMouseHook != nullptr)
    {
        Debug::Print("Mouse hook already set, resetting.");
        UnhookWindowsHookEx(_hMouseHook);
        _hMouseHook = nullptr;
    }

    // set the flag to detect the next click
    _detectingNextClick = true;
    // set the mouse hook
    _hMouseHook = SetWindowsHookExA(WH_MOUSE_LL, MouseHookProc, GetModuleHandle(nullptr), 0);

#ifdef _DEBUG
    if (_hMouseHook == nullptr)
    {
        DWORD ec = GetLastError();
        Debug::Print(std::format("Set mouse hook failed. Error code: {}", ec));
        return;
    }
    Debug::Print("Set mouse hook successfully.");
#endif
}

bool DetectedClick()
{
    // when _clickPosition. x or _clickPosition. y is greater than or equal to 0, it means that we have successfully
    // captured the click position
    if (_clickPosition.x >= 0)
    {
        if (_hMouseHook == nullptr)
        {
            Debug::Print("Unexpected error: DetectNextClick() set the mouse hook but it is NULL.");
            // allowing some lack of rigor :)
            _clickPosition = {0, 0};
            return true;
        }

        // remove mouse hook
        UnhookWindowsHookEx(_hMouseHook);
        _hMouseHook = nullptr;
        return true;
    }

    return false;
}

void GetDetectedClickPosition(OUT POINT *pos)
{
    pos->x = _clickPosition.x;
    pos->y = _clickPosition.y;
    _clickPosition = {-1, -1};
}

} // namespace MouseHook
