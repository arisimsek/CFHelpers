#pragma once

#include <d3d11.h>
#include <tesseract/baseapi.h>

#include <chrono>

#include <windows.h>
#include <winreg.h>

namespace Utils
{

bool IsDarkModeEnabled();

std::tuple<int, int> GetScreenSize();

inline void SetAlwaysOnTop(HWND hWnd)
{
    SetWindowPos(hWnd, HWND_TOPMOST, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE);
}

inline void UnsetAlwaysOnTop(HWND hWnd)
{
    SetWindowPos(hWnd, HWND_NOTOPMOST, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE);
}

inline bool HandleIsValid(HWND hWnd)
{
    DWORD _flags = NULL;
    return GetHandleInformation(hWnd, &_flags) == TRUE;
}

long long RecognizeNumber(tesseract::TessBaseAPI &tess, int x, int y, int width, int height);

bool ScreenCapture(const wchar_t *filename = L"fullscreen.bmp", int x = 0, int y = 0,
                   int width = GetSystemMetrics(SM_CXSCREEN), int height = GetSystemMetrics(SM_CYSCREEN));

ID3D11ShaderResourceView *GetScreenTexture(ID3D11Device *device, int x = 0, int y = 0,
                                           int width = GetSystemMetrics(SM_CXSCREEN),
                                           int height = GetSystemMetrics(SM_CYSCREEN));

int GetRandomInt(int min, int max);

} // namespace Utils
