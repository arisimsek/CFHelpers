#include <d3d11.h>
#include <WICTextureLoader.h>
#include <leptonica/allheaders.h>
#include <tesseract/baseapi.h>

#include <chrono>
#include <fstream>
#include <iostream>
#include <thread>
#include <vector>
#include <random>

#include <windows.h>
#include <winreg.h>

#include "Utils.h"

namespace Utils
{

bool IsDarkModeEnabled()
{
    DWORD value = 0;
    DWORD size = sizeof(value);
    if (RegGetValueA(HKEY_CURRENT_USER, "SOFTWARE\\Microsoft\\Windows\\CurrentVersion\\Themes\\Personalize",
                     "AppsUseLightTheme", RRF_RT_REG_DWORD, nullptr, &value, &size) == ERROR_SUCCESS)
    {
        return value == 0;
    }
    return false;
}

std::tuple<int, int> GetScreenSize()
{
    HDC hScreenDC = GetDC(NULL);
    int screenWidth = GetDeviceCaps(hScreenDC, HORZRES);
    int screenHeight = GetDeviceCaps(hScreenDC, VERTRES);
    ReleaseDC(NULL, hScreenDC);
    return {screenWidth, screenHeight};
}

long long RecognizeNumber(tesseract::TessBaseAPI &tess, int x, int y, int width, int height)
{
    HDC hScreenDC = GetDC(NULL);
    if (!hScreenDC)
    {
        return -1;
    }

    HDC hMemoryDC = CreateCompatibleDC(hScreenDC);
    if (!hMemoryDC)
    {
        ReleaseDC(NULL, hScreenDC);
        return -1;
    }

    BITMAPINFO bmi = {};
    bmi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    bmi.bmiHeader.biWidth = width;
    bmi.bmiHeader.biHeight = -height;
    bmi.bmiHeader.biPlanes = 1;
    bmi.bmiHeader.biBitCount = 32;
    bmi.bmiHeader.biCompression = BI_RGB;

    BITMAPFILEHEADER bfh = {};
    bfh.bfType = 0x4D42; // "BM"
    bfh.bfOffBits = sizeof(BITMAPINFOHEADER) + sizeof(BITMAPFILEHEADER);
    bfh.bfSize = bfh.bfOffBits + (width * height * 4);

    void *pBits = nullptr;
    HBITMAP hBitmap = CreateDIBSection(hScreenDC, &bmi, DIB_RGB_COLORS, &pBits, nullptr, 0);
    if (!hBitmap)
    {
        DeleteDC(hMemoryDC);
        ReleaseDC(NULL, hScreenDC);
        return -1;
    }
    HBITMAP hOldBitmap = reinterpret_cast<HBITMAP>(SelectObject(hMemoryDC, hBitmap));

    // copy screen
    if (!BitBlt(hMemoryDC, 0, 0, width, height, hScreenDC, x, y, SRCCOPY))
    {
        SelectObject(hMemoryDC, hOldBitmap);
        DeleteObject(hBitmap);
        DeleteDC(hMemoryDC);
        ReleaseDC(NULL, hScreenDC);
    }

    // splicing a complete BMP file
    size_t buffer_size = bfh.bfSize;
    unsigned char *buffer = new unsigned char[buffer_size];
    memcpy(buffer, &bfh, sizeof(BITMAPFILEHEADER));
    memcpy(buffer + sizeof(BITMAPFILEHEADER), &bmi.bmiHeader, sizeof(BITMAPINFOHEADER));
    memcpy(buffer + bfh.bfOffBits, pBits, width * height * 4);

    // clean
    SelectObject(hMemoryDC, hOldBitmap);
    DeleteObject(hBitmap);
    DeleteDC(hMemoryDC);
    ReleaseDC(NULL, hScreenDC);
    pBits = nullptr;

    // read bmp
    Pix *pix = pixReadMemBmp(buffer, buffer_size);
    delete[] buffer;
    buffer = nullptr;

    // tesseract config
    tess.SetPageSegMode(tesseract::PSM_SINGLE_LINE);
    tess.SetVariable("tessedit_char_whitelist", "0123456789");
    tess.SetImage(pix);

    // recognize
    char *ocr_result = tess.GetUTF8Text();

    // clean
    pixDestroy(&pix);
    pix = nullptr;
    tess.Clear();

    try
    {
        long long number = std::stoll(ocr_result);
        delete[] ocr_result;
        return number;
    }
    catch (const std::exception &e)
    {
        std::cerr << e.what() << '\n';
    }

    delete[] ocr_result;
    return -1;
}

bool ScreenCapture(const wchar_t *filename, int x, int y, int width, int height)
{
    HDC hScreenDC = GetDC(NULL);
    HDC hMemoryDC = CreateCompatibleDC(hScreenDC);
    if (!hMemoryDC)
    {
        ReleaseDC(NULL, hScreenDC);
        return false;
    }

    HBITMAP hBitmap = CreateCompatibleBitmap(hScreenDC, width, height);
    if (!hBitmap)
    {
        DeleteDC(hMemoryDC);
        ReleaseDC(NULL, hScreenDC);
        return false;
    }

    HBITMAP hOldBitmap = reinterpret_cast<HBITMAP>(SelectObject(hMemoryDC, hBitmap));

    // copy screen content
    if (!BitBlt(hMemoryDC, 0, 0, width, height, hScreenDC, x, y, SRCCOPY))
    {
        SelectObject(hMemoryDC, hOldBitmap);
        DeleteDC(hMemoryDC);
        ReleaseDC(NULL, hScreenDC);
        DeleteObject(hBitmap);
        return false;
    }

    BITMAPINFOHEADER bi = {0};
    bi.biSize = sizeof(BITMAPINFOHEADER);
    bi.biWidth = width;
    bi.biHeight = -height;
    bi.biPlanes = 1;
    bi.biBitCount = 32;
    bi.biCompression = BI_RGB;
    bi.biSizeImage = width * height * 4;

    BITMAPFILEHEADER bmfHeader = {0};
    DWORD dwFileSize = sizeof(BITMAPFILEHEADER) + sizeof(BITMAPINFOHEADER) + bi.biSizeImage;
    bmfHeader.bfType = 0x4D42; // "BM"
    bmfHeader.bfSize = dwFileSize;
    bmfHeader.bfOffBits = sizeof(BITMAPFILEHEADER) + sizeof(BITMAPINFOHEADER);

    std::vector<BYTE> bitmapData;
    bitmapData.resize(bi.biSizeImage);
    BITMAPINFO bmi = {{0}};
    bmi.bmiHeader = bi;

    if (GetDIBits(hMemoryDC, hBitmap, 0, height, bitmapData.data(), &bmi, DIB_RGB_COLORS) == 0)
    {
        SelectObject(hMemoryDC, hOldBitmap);
        DeleteDC(hMemoryDC);
        ReleaseDC(NULL, hScreenDC);
        DeleteObject(hBitmap);
        return false;
    }

    std::ofstream file(filename, std::ios::binary);
    if (!file.is_open())
    {
        SelectObject(hMemoryDC, hOldBitmap);
        DeleteDC(hMemoryDC);
        ReleaseDC(NULL, hScreenDC);
        DeleteObject(hBitmap);
        return false;
    }

    file.write(reinterpret_cast<char *>(&bmfHeader), sizeof(BITMAPFILEHEADER));
    file.write(reinterpret_cast<char *>(&bi), sizeof(BITMAPINFOHEADER));
    file.write(reinterpret_cast<char *>(bitmapData.data()), bitmapData.size());
    file.close();

    SelectObject(hMemoryDC, hOldBitmap);
    DeleteDC(hMemoryDC);
    ReleaseDC(NULL, hScreenDC);
    DeleteObject(hBitmap);

    return true;
}

ID3D11ShaderResourceView *GetScreenTexture(ID3D11Device *device, int x, int y, int width, int height)
{
    HDC hScreenDC = GetDC(NULL);
    if (!hScreenDC)
    {
        return nullptr;
    }

    HDC hMemoryDC = CreateCompatibleDC(hScreenDC);
    if (!hMemoryDC)
    {
        ReleaseDC(NULL, hScreenDC);
        return nullptr;
    }

    BITMAPINFO bmi = {};
    bmi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    bmi.bmiHeader.biWidth = width;
    bmi.bmiHeader.biHeight = -height;
    bmi.bmiHeader.biPlanes = 1;
    bmi.bmiHeader.biBitCount = 32;
    bmi.bmiHeader.biCompression = BI_RGB;

    void *pBits = nullptr;
    HBITMAP hBitmap = CreateDIBSection(hScreenDC, &bmi, DIB_RGB_COLORS, &pBits, nullptr, 0);
    if (!hBitmap)
    {
        DeleteDC(hMemoryDC);
        ReleaseDC(NULL, hScreenDC);
        return nullptr;
    }

    HBITMAP hOldBitmap = reinterpret_cast<HBITMAP>(SelectObject(hMemoryDC, hBitmap));
    if (!BitBlt(hMemoryDC, 0, 0, width, height, hScreenDC, x, y, SRCCOPY))
    {
        SelectObject(hMemoryDC, hOldBitmap);
        DeleteObject(hBitmap);
        DeleteDC(hMemoryDC);
        ReleaseDC(NULL, hScreenDC);
        return nullptr;
    }

    D3D11_TEXTURE2D_DESC desc;
    ZeroMemory(&desc, sizeof(desc));
    desc.Width = width;
    desc.Height = height;
    desc.MipLevels = 1;
    desc.ArraySize = 1;
    desc.Format = DXGI_FORMAT_B8G8R8A8_UNORM;
    desc.SampleDesc.Count = 1;
    desc.Usage = D3D11_USAGE_DEFAULT;
    desc.BindFlags = D3D11_BIND_SHADER_RESOURCE;

    D3D11_SUBRESOURCE_DATA initData;
    initData.pSysMem = pBits;
    initData.SysMemPitch = width * 4;
    initData.SysMemSlicePitch = 0;

    ID3D11Texture2D *texture = nullptr;
    HRESULT hr = device->CreateTexture2D(&desc, &initData, &texture);

    ID3D11ShaderResourceView *srv = nullptr;
    if (SUCCEEDED(hr))
    {
        hr = device->CreateShaderResourceView(texture, nullptr, &srv);
        texture->Release();
    }

    SelectObject(hMemoryDC, hOldBitmap);
    DeleteObject(hBitmap);
    DeleteDC(hMemoryDC);
    ReleaseDC(NULL, hScreenDC);

    return SUCCEEDED(hr) ? srv : nullptr;
}

int GetRandomInt(int min, int max)
{
    std::mt19937 gen(std::random_device{}());
    return std::uniform_int_distribution<int>(min, max)(gen);
}

} // namespace Utils
