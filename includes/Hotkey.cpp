#include "Hotkey.hpp"

#include <cassert>
#include <format>

#include "Debug.h"
#include "Utils.h"

const std::array<const char *, 36> Hotkey::CharKeyList = {
    " A ", " B ", " C ", " D ", " E ", " F ", " G ", " H ", " I ", " J ", " K ", " L ",
    " M ", " N ", " O ", " P ", " Q ", " R ", " S ", " T ", " U ", " V ", " W ", " X ",
    " Y ", " Z ", " 1 ", " 2 ", " 3 ", " 4 ", " 5 ", " 6 ", " 7 ", " 8 ", " 9 ", " 0 "};
const std::array<const char *, 12> Hotkey::FnKeyList = {" F1 ", " F2 ", " F3 ", " F4 ",  " F5 ",  " F6 ",
                                                        " F7 ", " F8 ", " F9 ", " F10 ", " F11 ", " F12 "};

Hotkey::Hotkey(HWND hwnd, const std::function<LRESULT()> &proc) : _hwnd(hwnd), _proc(proc)
{
    _info.id = Utils::GetRandomInt(0, 1000);
}

Hotkey::~Hotkey()
{
    if (_info.id != -1)
    {
        ::UnregisterHotKey(_hwnd, _info.id);
    }
}

void Hotkey::Reset()
{
    if (_info.id != -1)
    {
        ::UnregisterHotKey(_hwnd, _info.id);
    }
    _info = Info{};
    _proc = nullptr;
}

bool Hotkey::Registered() const noexcept
{
    return _info.id != -1;
}

bool Hotkey::SetCombinationKey(const bool ctrl, const bool alt, const bool shift, const size_t char_key_i) noexcept
{
    try
    {
        Reset();

        UINT fsm = 0;
        if (ctrl)
        {
            fsm |= MOD_CONTROL;
        }
        if (shift)
        {
            fsm |= MOD_SHIFT;
        }

        const auto vk = static_cast<UINT>(static_cast<unsigned char>(CharKeyList[char_key_i][1]));

        return ::RegisterHotKey(_hwnd, _info.id, 0, vk);
    }
    catch (const std::exception &e)
    {
        Debug::Print(e.what());
        return false;
    }
}

bool Hotkey::SetFunctionKey(const size_t fn_key_index) noexcept
{
    try
    {
        Reset();

        const UINT vk = VK_F1 + static_cast<UINT>(fn_key_index);

        return ::RegisterHotKey(_hwnd, _info.id, 0, vk);
    }
    catch (const std::exception &e)
    {
        Debug::Print(e.what());
        return false;
    }
}
int Hotkey::GetHotkeyID() const
{
    return _info.id;
}

const std::string& Hotkey::GetHotkeyNameText() const
{
    return _hotkey_name;
}

void Hotkey::UpdateKeyNameText()
{
    _hotkey_name = "NULL";

    if (_info.char_key_i >= 0)
    {
        if (_info.ctrl)
            _hotkey_name += "ctrl + ";
        if (_info.alt)
            _hotkey_name += "alt + ";
        if (_info.shift)
            _hotkey_name += "shift + ";

        _hotkey_name += CharKeyList[_info.char_key_i][1];
    }
    else if (_info.fn_key_i >= 0)
    {
        _hotkey_name += std::format("F{}", _info.fn_key_i + 1);
    }
}

LRESULT Hotkey::Dispatch(WPARAM wParam, LPARAM lParam) const
{
    if (wParam == _info.id)
    {
        return _proc();
    }

    return TRUE;
}