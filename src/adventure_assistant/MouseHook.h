#pragma once
#include <windows.h>

namespace MouseHook
{

extern void DetectNextClick();

extern bool DetectedClick();

extern void GetDetectedClickPosition(OUT POINT *pos);

} // namespace MouseHook
