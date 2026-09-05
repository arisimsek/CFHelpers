#pragma once

#include <imgui.h>

#include "ClickerSettings.hpp"
#include "NonCopyable.h"

class MainWindow : public NonCopyable
{
  public:
    static MainWindow &GetInstance();

    explicit operator bool() const;

    [[nodiscard]] SuperMouseConnector::RunConfig MakeRunConfig() const;

    [[nodiscard]] bool Draw();

  private:
    MainWindow() = default;
    ~MainWindow() = default;

    bool _first_loop = true;
    bool _always_on_top = false;
    bool _mw_modify_hotkey = false;

    bool _show = true;
    ImGuiWindowFlags _wnd_flags = ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoResize |
                                  ImGuiWindowFlags_AlwaysAutoResize | ImGuiWindowFlags_NoSavedSettings |
                                  ImGuiWindowFlags_NoScrollWithMouse | ImGuiWindowFlags_NoScrollbar |
                                  ImGuiWindowFlags_MenuBar;

    SuperMouseConnector::ClickerSettings _settings{};
};
