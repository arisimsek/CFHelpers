#include <windows.h>

#include "LowLevelMouseHook.hpp"

LRESULT CALLBACK WndProc(HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam)
{
    switch (message)
    {
    case WM_DESTROY:        // 处理窗口销毁消息
        PostQuitMessage(0); // 退出消息循环:cite[7]
        break;
    case WM_PAINT: // 处理窗口绘制消息
    {
        PAINTSTRUCT ps;
        HDC hdc = BeginPaint(hWnd, &ps);
        // 此处可添加自定义绘制代码，例如使用 FillRect 填充背景:cite[5]
        EndPaint(hWnd, &ps);
    }
    break;
    default:
        // 未处理的消息交由默认窗口过程处理
        return DefWindowProc(hWnd, message, wParam, lParam);
    }
    return 0;
}

int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, LPSTR lpCmdLine, int nCmdShow)
{
    const WCHAR szClassName[] = L"MyBlankWindow";
    const WCHAR szTitle[] = L"我的空白窗体";

    WNDCLASSEXW wcex;
    wcex.cbSize = sizeof(WNDCLASSEX);                // 结构体大小
    wcex.style = CS_HREDRAW | CS_VREDRAW;            // 类样式：水平或垂直变化时重绘:cite[4]
    wcex.lpfnWndProc = WndProc;                      // 窗口过程函数指针
    wcex.cbClsExtra = 0;                             // 类额外内存
    wcex.cbWndExtra = 0;                             // 窗口实例额外内存
    wcex.hInstance = hInstance;                      // 当前程序实例句柄
    wcex.hIcon = LoadIcon(NULL, IDI_APPLICATION);    // 图标：使用默认应用程序图标:cite[7]
    wcex.hCursor = LoadCursor(NULL, IDC_ARROW);      // 光标：使用默认箭头光标:cite[7]
    wcex.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1); // 背景画刷：默认窗口背景色:cite[5]
    wcex.lpszMenuName = NULL;                        // 菜单：无
    wcex.lpszClassName = szClassName;                // 窗口类名
    wcex.hIconSm = LoadIcon(NULL, IDI_APPLICATION);  // 小图标：使用默认应用程序图标:cite[7]

    if (!RegisterClassExW(&wcex))
    {
        MessageBoxW(NULL, L"窗口类注册失败!", L"错误", MB_ICONERROR);
        return 1;
    }

    HWND hWnd = CreateWindowW(szClassName,         // 注册的窗口类名
                              szTitle,             // 窗口标题
                              WS_OVERLAPPEDWINDOW, // 窗口样式：标准重叠式窗口:cite[7]
                              CW_USEDEFAULT,       // 初始 x 位置：默认
                              CW_USEDEFAULT,       // 初始 y 位置：默认
                              800,                 // 宽度
                              600,                 // 高度
                              NULL,                // 父窗口：无
                              NULL,                // 菜单：无
                              hInstance,           // 程序实例句柄
                              NULL                 // 创建参数：无
    );

    if (!hWnd)
    {
        MessageBoxW(NULL, L"窗口创建失败!", L"错误", MB_ICONERROR);
        return 1;
    }

    LLMouseHook::InstallHook([&hWnd](int nCode, WPARAM wParam, LPARAM lParam) -> LRESULT {
        MSLLHOOKSTRUCT *pMouseStruct = (MSLLHOOKSTRUCT *)lParam;

        if (wParam == WM_XBUTTONUP)
        {
            if (HIWORD(pMouseStruct->mouseData) == XBUTTON1)
            {
                MessageBoxA(hWnd, "XB1", "test", MB_OK);
            }
            else if (HIWORD(pMouseStruct->mouseData) == XBUTTON2)
            {
                MessageBoxA(hWnd, "XB2", "test", MB_OK);
            }

            return TRUE;
        }

        return FALSE;
    });

    ShowWindow(hWnd, nCmdShow);
    UpdateWindow(hWnd);

    MSG msg;
    while (GetMessage(&msg, NULL, 0, 0))
    {
        TranslateMessage(&msg);
        DispatchMessage(&msg);
    }

    return (int)msg.wParam;
}
