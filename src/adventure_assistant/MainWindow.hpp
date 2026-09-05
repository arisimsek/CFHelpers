#ifndef CFHELPER_MAINWINDOW_H
#define CFHELPER_MAINWINDOW_H

#include <imgui.h>
#include <windows.h>

#include "AdventureSettings.hpp"
#include "NonCopyable.h"

class MainWindow : public NonCopyable
{
  public:
    static MainWindow &New();

    static void SetAlwaysOnTop(HWND win32_hwnd, HWND imgui_hwnd);

    static void UnsetAlwaysOnTop(HWND win32_hwnd, HWND imgui_hwnd);

    explicit operator bool() const;

    [[nodiscard]] AdventureAssistant::RunConfig MakeRunConfig() const;

    [[nodiscard]] bool SettingFastMode() const;

    [[nodiscard]] bool InGameFloatingWindowEnabled() const;

    enum class RectAspect
    {
        LEFT_TOP = 0,
        RIGHT_BOTTOM
    };

    [[nodiscard]] POINT &GetFastModeRect(RectAspect ra);

    [[nodiscard]] bool Draw();

  private:
    MainWindow() = default;
    ~MainWindow() = default;

    bool _first_loop = true;
    bool _show = true;
    ImGuiWindowFlags _wnd_flags = ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoResize |
                                  ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoScrollbar |
                                  ImGuiWindowFlags_NoDocking | ImGuiWindowFlags_MenuBar;
    bool _always_on_top = false;
    AdventureAssistant::AdventureSettings _settings{};

    bool _fast_mode = false;
    bool _setting_fast_mode = false;
    POINT _fast_mode_ocr_zone_1 = {-1, -1};
    POINT _fast_mode_ocr_zone_2 = {-1, -1};

    HWND _game_hwnd = nullptr;
    bool _in_game_floating_window = false;
};

#endif // CFHELPER_MAINWINDOW_H
