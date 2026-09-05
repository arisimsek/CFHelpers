#pragma once

#include <windows.h>

#include <array>
#include <functional>
#include <string>

#include "NonCopyable.h"

class Hotkey : public NonCopyable
{
  public:
    enum class Type
    {
        MouseXButton,
        CombinationKey,
        FunctionKey,
        NIL
    };

    enum class MouseXButton
    {
        SideKey1,
        SideKey2,
        NIL
    };

    struct Info
    {
        int id = -1;
        bool ctrl = false;
        bool alt = false;
        bool shift = false;
        long char_key_i = -1;
        long fn_key_i = -1;
    };

    static const std::array<const char *, 36> CharKeyList;
    static const std::array<const char *, 12> FnKeyList;

    static Hotkey &New(HWND hwnd, const std::function<LRESULT()> proc)
    {
        static Hotkey hotkey{hwnd, proc};
        return hotkey;
    }

    void Reset();

    [[nodiscard]] bool Registered() const noexcept;

    [[nodiscard]] bool SetCombinationKey(bool ctrl, bool alt, bool shift, size_t char_key_i) noexcept;

    [[nodiscard]] bool SetFunctionKey(size_t fn_key_index) noexcept;

    [[nodiscard]] int GetHotkeyID() const;

    [[nodiscard]] const std::string& GetHotkeyNameText() const;

    [[nodiscard]] LRESULT Dispatch(WPARAM wParam, LPARAM lParam) const;


  private:
    explicit Hotkey(HWND hwnd, const std::function<LRESULT()> &proc);
    ~Hotkey();

    void UpdateKeyNameText();

    HWND _hwnd = nullptr;
    Info _info{};
    std::function<LRESULT()> _proc = nullptr;
    std::string _hotkey_name;
};
