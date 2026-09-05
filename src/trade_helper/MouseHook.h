#pragma once
#include <windows.h>

namespace MouseHook
{
// state
extern HHOOK _hMouseHook;
extern bool _detectingNextClick;
extern POINT _clickPosition;

// callback
extern LRESULT CALLBACK MouseHookProc(int nCode, WPARAM wParam, LPARAM lParam);

extern void DetectNextClick();

extern bool DetectedClick();

extern void GetDetectedClickPosition(OUT POINT *pos);

} // namespace MouseHook
