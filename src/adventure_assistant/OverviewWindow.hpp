#pragma once

#include <d3d11.h>
#include <imgui.h>

#include "NonCopyable.h"

class OverviewWindow: public NonCopyable
{
  public:
    static OverviewWindow &New();

    OverviewWindow(const OverviewWindow &) = delete;
    OverviewWindow(OverviewWindow &&) = delete;

    explicit operator bool() const;

    void RefreshShaderResourceView();

    void Show();

    void Hide();

    [[nodiscard]] bool Draw();

  private:
    OverviewWindow() = default;
    ~OverviewWindow() = default;

    bool _show = false;
    ImGuiWindowFlags _wnd_flags = ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoMove |
                                  ImGuiWindowFlags_NoDocking | ImGuiWindowFlags_NoScrollbar |
                                  ImGuiWindowFlags_NoScrollWithMouse | ImGuiWindowFlags_NoSavedSettings;
    ID3D11ShaderResourceView *_screen_srv = nullptr;
};
