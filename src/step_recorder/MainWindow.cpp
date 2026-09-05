#include "MainWindow.hpp"

#include <imfilebrowser.h>

#include <windows.h>

#include <format>
#include <stdexcept>
#include <utility>

#include "Global.h"
#include "LowLevelMouseHook.hpp"
#include "Utils.h"

void MainWindow::SaveScriptToFile(const std::vector<Command> &cmd, std::fstream &file)
{
    for (const auto &i : cmd)
    {
        file << static_cast<int>(i.opcode) << ',';

        if (i.opcode == OPCode::MM_REL || i.opcode == OPCode::MM_ABS)
        {
            const auto &[x, y] = std::get<Coord>(i.params);
            file << x << '|' << y << '\n';
        }
        else if (i.opcode == OPCode::NIL || i.opcode == OPCode::MW)
        {
            file << std::get<int>(i.params) << '\n';
        }
        else
        {
            file << "NULL\n";
        }
    }
    file.flush();
}

std::tuple<bool, std::string> MainWindow::LoadScriptFromFile(std::vector<Command> &in_cmd_list, std::fstream &file)
{
    size_t line_count = 0;
    while (!file.eof())
    {
        std::string raw_line;
        std::getline(file, raw_line);

        // skip empty/rem line
        if (raw_line.empty() || raw_line.starts_with('#'))
            continue;

        ++line_count;
        // use string_view to avoid unnecessary copy
        std::string_view line = raw_line;

        try
        {
            size_t split_char = line.find_first_of(',');
            if (split_char == std::string::npos)
                throw std::runtime_error(std::format("Invalid command format at line {}", line_count));

            // opcode enum value string
            std::string opcode_number_str{line.substr(0, split_char)};

            // OPCode enum
            auto opcode = static_cast<OPCode>(std::stoi(opcode_number_str));
            // OPCode enum name
            const char *opcode_str = OPCode2String[static_cast<size_t>(opcode)];

            std::string_view params_str = line.substr(split_char + 1);
            std::variant<int, Coord> params{};

            if (opcode == OPCode::MM_ABS || opcode == OPCode::MM_REL) // Coord Params
            {
                split_char = params_str.find_first_of('|');
                if (split_char == std::string::npos)
                {
                    throw std::runtime_error(std::format("Wrong coordinate format in line {}", line_count));
                }

                Coord coord{};

                // parse x
                std::string_view x_str = params_str.substr(0, split_char);
                coord.x = std::stoi(std::string{x_str});

                // parse y
                std::string_view y_str = params_str.substr(split_char + 1);
                coord.y = std::stoi(std::string{y_str});

                params.emplace<Coord>(coord);
            }
            else if (opcode == OPCode::NIL || opcode == OPCode::MW) // Delay params | Mouse wheel distance
            {
                params.emplace<int>(std::stoi(std::string{params_str}));
            }

            in_cmd_list.emplace_back(Command{opcode_str, opcode, params});
        }
        catch (const std::exception &e)
        {
            return {false, e.what()};
        }
    }

    return {true, {}};
}

#ifdef _DEBUG
const std::unordered_map<const char *, MainWindow::OPCode> MainWindow::String2OPCode = {
    {"NIL", OPCode::NIL},
    {"MW", OPCode::MW},
    {"MM_REL", OPCode::MM_REL},
    {"MM_ABS", OPCode::MM_ABS},
    {"MB_L_DOWN", OPCode::MB_L_DOWN},
    {"MB_L_UP", OPCode::MB_L_UP},
    {"MB_M_DOWN", OPCode::MB_M_DOWN},
    {"MB_M_UP", OPCode::MB_M_UP},
    {"MB_R_DOWN", OPCode::MB_R_DOWN},
    {"MB_R_UP", OPCode::MB_R_UP},
    {"MB_S1_DOWN", OPCode::MB_S1_DOWN},
    {"MB_S1_UP", OPCode::MB_S1_UP},
    {"MB_S2_DOWN", OPCode::MB_S2_DOWN},
    {"MB_S2_UP", OPCode::MB_S2_UP},
    {"KBD_ESC_DOWN", OPCode::KBD_ESC_DOWN},
    {"KBD_ESC_UP", OPCode::KBD_ESC_UP},
    {"KBD_F1_DOWN", OPCode::KBD_F1_DOWN},
    {"KBD_F1_UP", OPCode::KBD_F1_UP},
    {"KBD_F2_DOWN", OPCode::KBD_F2_DOWN},
    {"KBD_F2_UP", OPCode::KBD_F2_UP},
    {"KBD_F3_DOWN", OPCode::KBD_F3_DOWN},
    {"KBD_F3_UP", OPCode::KBD_F3_UP},
    {"KBD_F4_DOWN", OPCode::KBD_F4_DOWN},
    {"KBD_F4_UP", OPCode::KBD_F4_UP},
    {"KBD_F5_DOWN", OPCode::KBD_F5_DOWN},
    {"KBD_F5_UP", OPCode::KBD_F5_UP},
    {"KBD_F6_DOWN", OPCode::KBD_F6_DOWN},
    {"KBD_F6_UP", OPCode::KBD_F6_UP},
    {"KBD_F7_DOWN", OPCode::KBD_F7_DOWN},
    {"KBD_F7_UP", OPCode::KBD_F7_UP},
    {"KBD_F8_DOWN", OPCode::KBD_F8_DOWN},
    {"KBD_F8_UP", OPCode::KBD_F8_UP},
    {"KBD_F9_DOWN", OPCode::KBD_F9_DOWN},
    {"KBD_F9_UP", OPCode::KBD_F9_UP},
    {"KBD_F10_DOWN", OPCode::KBD_F10_DOWN},
    {"KBD_F10_UP", OPCode::KBD_F10_UP},
    {"KBD_F11_DOWN", OPCode::KBD_F11_DOWN},
    {"KBD_F11_UP", OPCode::KBD_F11_UP},
    {"KBD_F12_DOWN", OPCode::KBD_F12_DOWN},
    {"KBD_F12_UP", OPCode::KBD_F12_UP},
    {"KBD_PRINTSCREEN_DOWN", OPCode::KBD_PRINTSCREEN_DOWN},
    {"KBD_PRINTSCREEN_UP", OPCode::KBD_PRINTSCREEN_UP},
    {"KBD_SCROLLLOCK_DOWN", OPCode::KBD_SCROLLLOCK_DOWN},
    {"KBD_SCROLLLOCK_UP", OPCode::KBD_SCROLLLOCK_UP},
    {"KBD_PAUSE_DOWN", OPCode::KBD_PAUSE_DOWN},
    {"KBD_PAUSE_UP", OPCode::KBD_PAUSE_UP},
    {"KBD_BREAK_DOWN", OPCode::KBD_BREAK_DOWN},
    {"KBD_BREAK_UP", OPCode::KBD_BREAK_UP},
    {"KBD_BACKTICK_DOWN", OPCode::KBD_BACKTICK_DOWN},
    {"KBD_BACKTICK_UP", OPCode::KBD_BACKTICK_UP},
    {"KBD_1_DOWN", OPCode::KBD_1_DOWN},
    {"KBD_1_UP", OPCode::KBD_1_UP},
    {"KBD_2_DOWN", OPCode::KBD_2_DOWN},
    {"KBD_2_UP", OPCode::KBD_2_UP},
    {"KBD_3_DOWN", OPCode::KBD_3_DOWN},
    {"KBD_3_UP", OPCode::KBD_3_UP},
    {"KBD_4_DOWN", OPCode::KBD_4_DOWN},
    {"KBD_4_UP", OPCode::KBD_4_UP},
    {"KBD_5_DOWN", OPCode::KBD_5_DOWN},
    {"KBD_5_UP", OPCode::KBD_5_UP},
    {"KBD_6_DOWN", OPCode::KBD_6_DOWN},
    {"KBD_6_UP", OPCode::KBD_6_UP},
    {"KBD_7_DOWN", OPCode::KBD_7_DOWN},
    {"KBD_7_UP", OPCode::KBD_7_UP},
    {"KBD_8_DOWN", OPCode::KBD_8_DOWN},
    {"KBD_8_UP", OPCode::KBD_8_UP},
    {"KBD_9_DOWN", OPCode::KBD_9_DOWN},
    {"KBD_9_UP", OPCode::KBD_9_UP},
    {"KBD_0_DOWN", OPCode::KBD_0_DOWN},
    {"KBD_0_UP", OPCode::KBD_0_UP},
    {"KBD_MINUS_DOWN", OPCode::KBD_MINUS_DOWN},
    {"KBD_MINUS_UP", OPCode::KBD_MINUS_UP},
    {"KBD_PLUS_DOWN", OPCode::KBD_PLUS_DOWN},
    {"KBD_PLUS_UP", OPCode::KBD_PLUS_UP},
    {"KBD_BACKSPACE_DOWN", OPCode::KBD_BACKSPACE_DOWN},
    {"KBD_BACKSPACE_UP", OPCode::KBD_BACKSPACE_UP},
    {"KBD_TAB_DOWN", OPCode::KBD_TAB_DOWN},
    {"KBD_TAB_UP", OPCode::KBD_TAB_UP},
    {"KBD_Q_DOWN", OPCode::KBD_Q_DOWN},
    {"KBD_Q_UP", OPCode::KBD_Q_UP},
    {"KBD_W_DOWN", OPCode::KBD_W_DOWN},
    {"KBD_W_UP", OPCode::KBD_W_UP},
    {"KBD_E_DOWN", OPCode::KBD_E_DOWN},
    {"KBD_E_UP", OPCode::KBD_E_UP},
    {"KBD_R_DOWN", OPCode::KBD_R_DOWN},
    {"KBD_R_UP", OPCode::KBD_R_UP},
    {"KBD_T_DOWN", OPCode::KBD_T_DOWN},
    {"KBD_T_UP", OPCode::KBD_T_UP},
    {"KBD_Y_DOWN", OPCode::KBD_Y_DOWN},
    {"KBD_Y_UP", OPCode::KBD_Y_UP},
    {"KBD_U_DOWN", OPCode::KBD_U_DOWN},
    {"KBD_U_UP", OPCode::KBD_U_UP},
    {"KBD_I_DOWN", OPCode::KBD_I_DOWN},
    {"KBD_I_UP", OPCode::KBD_I_UP},
    {"KBD_O_DOWN", OPCode::KBD_O_DOWN},
    {"KBD_O_UP", OPCode::KBD_O_UP},
    {"KBD_P_DOWN", OPCode::KBD_P_DOWN},
    {"KBD_P_UP", OPCode::KBD_P_UP},
    {"KBD_LSQUAREBRACKET_DOWN", OPCode::KBD_LSQUAREBRACKET_DOWN},
    {"KBD_LSQUAREBRACKET_UP", OPCode::KBD_LSQUAREBRACKET_UP},
    {"KBD_RSQUAREBRACKET_DOWN", OPCode::KBD_RSQUAREBRACKET_DOWN},
    {"KBD_RSQUAREBRACKET_UP", OPCode::KBD_RSQUAREBRACKET_UP},
    {"KBD_BACKSLASH_DOWN", OPCode::KBD_BACKSLASH_DOWN},
    {"KBD_BACKSLASH_UP", OPCode::KBD_BACKSLASH_UP},
    {"KBD_CAPSLOCK_DOWN", OPCode::KBD_CAPSLOCK_DOWN},
    {"KBD_CAPSLOCK_UP", OPCode::KBD_CAPSLOCK_UP},
    {"KBD_A_DOWN", OPCode::KBD_A_DOWN},
    {"KBD_A_UP", OPCode::KBD_A_UP},
    {"KBD_S_DOWN", OPCode::KBD_S_DOWN},
    {"KBD_S_UP", OPCode::KBD_S_UP},
    {"KBD_D_DOWN", OPCode::KBD_D_DOWN},
    {"KBD_D_UP", OPCode::KBD_D_UP},
    {"KBD_F_DOWN", OPCode::KBD_F_DOWN},
    {"KBD_F_UP", OPCode::KBD_F_UP},
    {"KBD_G_DOWN", OPCode::KBD_G_DOWN},
    {"KBD_G_UP", OPCode::KBD_G_UP},
    {"KBD_HDOWN", OPCode::KBD_H_DOWN},
    {"KBD_H_UP", OPCode::KBD_H_UP},
    {"KBD_J_DOWN", OPCode::KBD_J_DOWN},
    {"KBD_J_UP", OPCode::KBD_J_UP},
    {"KBD_K_DOWN", OPCode::KBD_K_DOWN},
    {"KBD_K_UP", OPCode::KBD_K_UP},
    {"KBD_L_DOWN", OPCode::KBD_L_DOWN},
    {"KBD_L_UP", OPCode::KBD_L_UP},
    {"KBD_SEMICOLON_DOWN", OPCode::KBD_SEMICOLON_DOWN},
    {"KBD_SEMICOLON_UP", OPCode::KBD_SEMICOLON_UP},
    {"KBD_SINGLEQUOTE_DOWN", OPCode::KBD_SINGLEQUOTE_DOWN},
    {"KBD_SINGLEQUOTE_UP", OPCode::KBD_SINGLEQUOTE_UP},
    {"KBD_ENTER_DOWN", OPCode::KBD_ENTER_DOWN},
    {"KBD_ENTER_UP", OPCode::KBD_ENTER_UP},
    {"KBD_LSHIFT_DOWN", OPCode::KBD_LSHIFT_DOWN},
    {"KBD_LSHIFT_UP", OPCode::KBD_LSHIFT_UP},
    {"KBD_Z_DOWN", OPCode::KBD_Z_DOWN},
    {"KBD_Z_UP", OPCode::KBD_Z_UP},
    {"KBD_X_DOWN", OPCode::KBD_X_DOWN},
    {"KBD_X_UP", OPCode::KBD_X_UP},
    {"KBD_C_DOWN", OPCode::KBD_C_DOWN},
    {"KBD_C_UP", OPCode::KBD_C_UP},
    {"KBD_V_DOWN", OPCode::KBD_V_DOWN},
    {"KBD_V_UP", OPCode::KBD_V_UP},
    {"KBD_B_DOWN", OPCode::KBD_B_DOWN},
    {"KBD_B_UP", OPCode::KBD_B_UP},
    {"KBD_N_DOWN", OPCode::KBD_N_DOWN},
    {"KBD_N_UP", OPCode::KBD_N_UP},
    {"KBD_M_DOWN", OPCode::KBD_M_DOWN},
    {"KBD_M_UP", OPCode::KBD_M_UP},
    {"KBD_COMMA_DOWN", OPCode::KBD_COMMA_DOWN},
    {"KBD_COMMA_UP", OPCode::KBD_COMMA_UP},
    {"KBD_DOT_DOWN", OPCode::KBD_DOT_DOWN},
    {"KBD_DOT_UP", OPCode::KBD_DOT_UP},
    {"KBD_SLASH_DOWN", OPCode::KBD_SLASH_DOWN},
    {"KBD_SLASH_UP", OPCode::KBD_SLASH_UP},
    {"KBD_RSHIFT_DOWN", OPCode::KBD_RSHIFT_DOWN},
    {"KBD_RSHIFT_UP", OPCode::KBD_RSHIFT_UP},
    {"KBD_LCTRL_DOWN", OPCode::KBD_LCTRL_DOWN},
    {"KBD_LCTRL_UP", OPCode::KBD_LCTRL_UP},
    {"KBD_LWIN_DOWN", OPCode::KBD_LWIN_DOWN},
    {"KBD_LWIN_UP", OPCode::KBD_LWIN_UP},
    {"KBD_LALT_DOWN", OPCode::KBD_LALT_DOWN},
    {"KBD_LALT_UP", OPCode::KBD_LALT_UP},
    {"KBD_SPACE_DOWN", OPCode::KBD_SPACE_DOWN},
    {"KBD_SPACE_UP", OPCode::KBD_SPACE_UP},
    {"KBD_RALT_DOWN", OPCode::KBD_RALT_DOWN},
    {"KBD_RALT_UP", OPCode::KBD_RALT_UP},
    {"KBD_RWIN_DOWN", OPCode::KBD_RWIN_DOWN},
    {"KBD_RWIN_UP", OPCode::KBD_RWIN_UP},
    {"KBD_APP_DOWN", OPCode::KBD_APP_DOWN},
    {"KBD_APP_UP", OPCode::KBD_APP_UP},
    {"KBD_FN_DOWN", OPCode::KBD_FN_DOWN},
    {"KBD_FN_UP", OPCode::KBD_FN_UP},
    {"KBD_RCTRL_DOWN", OPCode::KBD_RCTRL_DOWN},
    {"KBD_RCTRL_UP", OPCode::KBD_RCTRL_UP},
    {"KBD_INSERT_DOWN", OPCode::KBD_INSERT_DOWN},
    {"KBD_INSERT_UP", OPCode::KBD_INSERT_UP},
    {"KBD_HOME_DOWN", OPCode::KBD_HOME_DOWN},
    {"KBD_HOME_UP", OPCode::KBD_HOME_UP},
    {"KBD_PAGEUP_DOWN", OPCode::KBD_PAGEUP_DOWN},
    {"KBD_PAGEUP_UP", OPCode::KBD_PAGEUP_UP},
    {"KBD_DELETE_DOWN", OPCode::KBD_DELETE_DOWN},
    {"KBD_DELETE_UP", OPCode::KBD_DELETE_UP},
    {"KBD_END_DOWN", OPCode::KBD_END_DOWN},
    {"KBD_END_UP", OPCode::KBD_END_UP},
    {"KBD_PAGEDOWN_DOWN", OPCode::KBD_PAGEDOWN_DOWN},
    {"KBD_PAGEDOWN_UP", OPCode::KBD_PAGEDOWN_UP},
    {"KBD_UP_DOWN", OPCode::KBD_UP_DOWN},
    {"KBD_UP_UP", OPCode::KBD_UP_UP},
    {"KBD_LEFT_DOWN", OPCode::KBD_LEFT_DOWN},
    {"KBD_LEFT_UP", OPCode::KBD_LEFT_UP},
    {"KBD_RIGHT_DOWN", OPCode::KBD_RIGHT_DOWN},
    {"KBD_RIGHT_UP", OPCode::KBD_RIGHT_UP},
    {"KBD_DOWN_DOWN", OPCode::KBD_DOWN_DOWN},
    {"KBD_DOWN_UP", OPCode::KBD_DOWN_UP},
    {"KBD_NUMLOCK_DOWN", OPCode::KBD_NUMLOCK_DOWN},
    {"KBD_NUMLOCK_UP", OPCode::KBD_NUMLOCK_UP}};

#else
const std::unordered_map<const char *, MainWindow::OPCode> MainWindow::String2OPCode = {
    {"延时", OPCode::NIL},
    {"鼠标滚轮", OPCode::MW},
    {"鼠标移动(相对坐标)", OPCode::MM_REL},
    {"鼠标移动(绝对坐标)", OPCode::MM_ABS},
    {"按下左键", OPCode::MB_L_DOWN},
    {"抬起左键", OPCode::MB_L_UP},
    {"按下中键", OPCode::MB_M_DOWN},
    {"抬起中键", OPCode::MB_M_UP},
    {"按下右键", OPCode::MB_R_DOWN},
    {"抬起右键", OPCode::MB_R_UP},
    {"按下侧键1", OPCode::MB_S1_DOWN},
    {"抬起侧键1", OPCode::MB_S1_UP},
    {"按下侧键2", OPCode::MB_S2_DOWN},
    {"抬起侧键2", OPCode::MB_S2_UP},
    {"按下 ESC", OPCode::KBD_ESC_DOWN},
    {"抬起 ESC", OPCode::KBD_ESC_UP},
    {"按下 F1", OPCode::KBD_F1_DOWN},
    {"抬起 F1", OPCode::KBD_F1_UP},
    {"按下 F2", OPCode::KBD_F2_DOWN},
    {"抬起 F2", OPCode::KBD_F2_UP},
    {"按下 F3", OPCode::KBD_F3_DOWN},
    {"抬起 F3", OPCode::KBD_F3_UP},
    {"按下 F4", OPCode::KBD_F4_DOWN},
    {"抬起 F4", OPCode::KBD_F4_UP},
    {"按下 F5", OPCode::KBD_F5_DOWN},
    {"抬起 F5", OPCode::KBD_F5_UP},
    {"按下 F6", OPCode::KBD_F6_DOWN},
    {"抬起 F6", OPCode::KBD_F6_UP},
    {"按下 F7", OPCode::KBD_F7_DOWN},
    {"抬起 F7", OPCode::KBD_F7_UP},
    {"按下 F8", OPCode::KBD_F8_DOWN},
    {"抬起 F8", OPCode::KBD_F8_UP},
    {"按下 F9", OPCode::KBD_F9_DOWN},
    {"抬起 F9", OPCode::KBD_F9_UP},
    {"按下 F10", OPCode::KBD_F10_DOWN},
    {"抬起 F10", OPCode::KBD_F10_UP},
    {"按下 F11", OPCode::KBD_F11_DOWN},
    {"抬起 F11", OPCode::KBD_F11_UP},
    {"按下 F12", OPCode::KBD_F12_DOWN},
    {"抬起 F12", OPCode::KBD_F12_UP},
    {"按下 PrintScreen", OPCode::KBD_PRINTSCREEN_DOWN},
    {"抬起 PrintScreen", OPCode::KBD_PRINTSCREEN_UP},
    {"按下 ScrollLock", OPCode::KBD_SCROLLLOCK_DOWN},
    {"抬起 ScrollLock", OPCode::KBD_SCROLLLOCK_UP},
    {"按下 Pause", OPCode::KBD_PAUSE_DOWN},
    {"抬起 Pause", OPCode::KBD_PAUSE_UP},
    {"按下 Break", OPCode::KBD_BREAK_DOWN},
    {"抬起 Break", OPCode::KBD_BREAK_UP},
    {"按下 `", OPCode::KBD_BACKTICK_DOWN},
    {"抬起 `", OPCode::KBD_BACKTICK_UP},
    {"按下 1", OPCode::KBD_1_DOWN},
    {"抬起 1", OPCode::KBD_1_UP},
    {"按下 2", OPCode::KBD_2_DOWN},
    {"抬起 2", OPCode::KBD_2_UP},
    {"按下 3", OPCode::KBD_3_DOWN},
    {"抬起 3", OPCode::KBD_3_UP},
    {"按下 4", OPCode::KBD_4_DOWN},
    {"抬起 4", OPCode::KBD_4_UP},
    {"按下 5", OPCode::KBD_5_DOWN},
    {"抬起 5", OPCode::KBD_5_UP},
    {"按下 6", OPCode::KBD_6_DOWN},
    {"抬起 6", OPCode::KBD_6_UP},
    {"按下 7", OPCode::KBD_7_DOWN},
    {"抬起 7", OPCode::KBD_7_UP},
    {"按下 8", OPCode::KBD_8_DOWN},
    {"抬起 8", OPCode::KBD_8_UP},
    {"按下 9", OPCode::KBD_9_DOWN},
    {"抬起 9", OPCode::KBD_9_UP},
    {"按下 0", OPCode::KBD_0_DOWN},
    {"抬起 0", OPCode::KBD_0_UP},
    {"按下 -", OPCode::KBD_MINUS_DOWN},
    {"抬起 -", OPCode::KBD_MINUS_UP},
    {"按下 +", OPCode::KBD_PLUS_DOWN},
    {"抬起 +", OPCode::KBD_PLUS_UP},
    {"按下 Backspace", OPCode::KBD_BACKSPACE_DOWN},
    {"抬起 Backspace", OPCode::KBD_BACKSPACE_UP},
    {"按下 Tab", OPCode::KBD_TAB_DOWN},
    {"抬起 Tab", OPCode::KBD_TAB_UP},
    {"按下 Q", OPCode::KBD_Q_DOWN},
    {"抬起 Q", OPCode::KBD_Q_UP},
    {"按下 W", OPCode::KBD_W_DOWN},
    {"抬起 W", OPCode::KBD_W_UP},
    {"按下 E", OPCode::KBD_E_DOWN},
    {"抬起 E", OPCode::KBD_E_UP},
    {"按下 R", OPCode::KBD_R_DOWN},
    {"抬起 R", OPCode::KBD_R_UP},
    {"按下 T", OPCode::KBD_T_DOWN},
    {"抬起 T", OPCode::KBD_T_UP},
    {"按下 Y", OPCode::KBD_Y_DOWN},
    {"抬起 Y", OPCode::KBD_Y_UP},
    {"按下 U", OPCode::KBD_U_DOWN},
    {"抬起 U", OPCode::KBD_U_UP},
    {"按下 I", OPCode::KBD_I_DOWN},
    {"抬起 I", OPCode::KBD_I_UP},
    {"按下 O", OPCode::KBD_O_DOWN},
    {"抬起 O", OPCode::KBD_O_UP},
    {"按下 P", OPCode::KBD_P_DOWN},
    {"抬起 P", OPCode::KBD_P_UP},
    {"按下 [", OPCode::KBD_LSQUAREBRACKET_DOWN},
    {"抬起 [", OPCode::KBD_LSQUAREBRACKET_UP},
    {"按下 ]", OPCode::KBD_RSQUAREBRACKET_DOWN},
    {"抬起 ]", OPCode::KBD_RSQUAREBRACKET_UP},
    {"按下 \\", OPCode::KBD_BACKSLASH_DOWN},
    {"抬起 \\", OPCode::KBD_BACKSLASH_UP},
    {"按下 CapsLock", OPCode::KBD_CAPSLOCK_DOWN},
    {"抬起 CapsLock", OPCode::KBD_CAPSLOCK_UP},
    {"按下 A", OPCode::KBD_A_DOWN},
    {"抬起 A", OPCode::KBD_A_UP},
    {"按下 S", OPCode::KBD_S_DOWN},
    {"抬起 S", OPCode::KBD_S_UP},
    {"按下 D", OPCode::KBD_D_DOWN},
    {"抬起 D", OPCode::KBD_D_UP},
    {"按下 F", OPCode::KBD_F_DOWN},
    {"抬起 F", OPCode::KBD_F_UP},
    {"按下 G", OPCode::KBD_G_DOWN},
    {"抬起 G", OPCode::KBD_G_UP},
    {"按下 H", OPCode::KBD_H_DOWN},
    {"抬起 H", OPCode::KBD_H_UP},
    {"按下 J", OPCode::KBD_J_DOWN},
    {"抬起 J", OPCode::KBD_J_UP},
    {"按下 K", OPCode::KBD_K_DOWN},
    {"抬起 K", OPCode::KBD_K_UP},
    {"按下 L", OPCode::KBD_L_DOWN},
    {"抬起 L", OPCode::KBD_L_UP},
    {"按下 ;", OPCode::KBD_SEMICOLON_DOWN},
    {"抬起 ;", OPCode::KBD_SEMICOLON_UP},
    {"按下 '", OPCode::KBD_SINGLEQUOTE_DOWN},
    {"抬起 '", OPCode::KBD_SINGLEQUOTE_UP},
    {"按下 Enter", OPCode::KBD_ENTER_DOWN},
    {"抬起 Enter", OPCode::KBD_ENTER_UP},
    {"按下 左Shift", OPCode::KBD_LSHIFT_DOWN},
    {"抬起 左Shift", OPCode::KBD_LSHIFT_UP},
    {"按下 Z", OPCode::KBD_Z_DOWN},
    {"抬起 Z", OPCode::KBD_Z_UP},
    {"按下 X", OPCode::KBD_X_DOWN},
    {"抬起 X", OPCode::KBD_X_UP},
    {"按下 C", OPCode::KBD_C_DOWN},
    {"抬起 C", OPCode::KBD_C_UP},
    {"按下 V", OPCode::KBD_V_DOWN},
    {"抬起 V", OPCode::KBD_V_UP},
    {"按下 B", OPCode::KBD_B_DOWN},
    {"抬起 B", OPCode::KBD_B_UP},
    {"按下 N", OPCode::KBD_N_DOWN},
    {"抬起 N", OPCode::KBD_N_UP},
    {"按下 M", OPCode::KBD_M_DOWN},
    {"抬起 M", OPCode::KBD_M_UP},
    {"按下 ,", OPCode::KBD_COMMA_DOWN},
    {"抬起 ,", OPCode::KBD_COMMA_UP},
    {"按下 .", OPCode::KBD_DOT_DOWN},
    {"抬起 .", OPCode::KBD_DOT_UP},
    {"按下 /", OPCode::KBD_SLASH_DOWN},
    {"抬起 /", OPCode::KBD_SLASH_UP},
    {"按下 右Shift", OPCode::KBD_RSHIFT_DOWN},
    {"抬起 右Shift", OPCode::KBD_RSHIFT_UP},
    {"按下 左Ctrl", OPCode::KBD_LCTRL_DOWN},
    {"抬起 左Ctrl", OPCode::KBD_LCTRL_UP},
    {"按下 左Windows", OPCode::KBD_LWIN_DOWN},
    {"抬起 左Windows", OPCode::KBD_LWIN_UP},
    {"按下 左Alt", OPCode::KBD_LALT_DOWN},
    {"抬起 左Alt", OPCode::KBD_LALT_UP},
    {"按下 空格", OPCode::KBD_SPACE_DOWN},
    {"抬起 空格", OPCode::KBD_SPACE_UP},
    {"按下 右Alt", OPCode::KBD_RALT_DOWN},
    {"抬起 右Alt", OPCode::KBD_RALT_UP},
    {"按下 右Windows", OPCode::KBD_RWIN_DOWN},
    {"抬起 右Windows", OPCode::KBD_RWIN_UP},
    {"按下 应用程序", OPCode::KBD_APP_DOWN},
    {"抬起 应用程序", OPCode::KBD_APP_UP},
    {"按下 Fn", OPCode::KBD_FN_DOWN},
    {"抬起 Fn", OPCode::KBD_FN_UP},
    {"按下 右Ctrl", OPCode::KBD_RCTRL_DOWN},
    {"抬起 右Ctrl", OPCode::KBD_RCTRL_UP},
    {"按下 Insert", OPCode::KBD_INSERT_DOWN},
    {"抬起 Insert", OPCode::KBD_INSERT_UP},
    {"按下 Home", OPCode::KBD_HOME_DOWN},
    {"抬起 Home", OPCode::KBD_HOME_UP},
    {"按下 PageUp", OPCode::KBD_PAGEUP_DOWN},
    {"抬起 PageUp", OPCode::KBD_PAGEUP_UP},
    {"按下 Delete", OPCode::KBD_DELETE_DOWN},
    {"抬起 Delete", OPCode::KBD_DELETE_UP},
    {"按下 End", OPCode::KBD_END_DOWN},
    {"抬起 End", OPCode::KBD_END_UP},
    {"按下 PageDown", OPCode::KBD_PAGEDOWN_DOWN},
    {"抬起 PageDown", OPCode::KBD_PAGEDOWN_UP},
    {"按下 上箭头", OPCode::KBD_UP_DOWN},
    {"抬起 上箭头", OPCode::KBD_UP_UP},
    {"按下 左箭头", OPCode::KBD_LEFT_DOWN},
    {"抬起 左箭头", OPCode::KBD_LEFT_UP},
    {"按下 右箭头", OPCode::KBD_RIGHT_DOWN},
    {"抬起 右箭头", OPCode::KBD_RIGHT_UP},
    {"按下 下箭头", OPCode::KBD_DOWN_DOWN},
    {"抬起 下箭头", OPCode::KBD_DOWN_UP},
    {"按下 NumLock", OPCode::KBD_NUMLOCK_DOWN},
    {"抬起 NumLock", OPCode::KBD_NUMLOCK_UP}};
#endif

const std::vector<MainWindow::Command> &MainWindow::GetCommandList() const
{
    return _cmd_list;
}

StepRecorder::RunConfig MainWindow::MakeRunConfig() const
{
    StepRecorder::RunConfig config{};
    config.commands.reserve(_cmd_list.size());

    for (const auto &cmd : _cmd_list)
    {
        StepRecorder::Command snapshot{};
        snapshot.opcode = static_cast<int>(cmd.opcode);

        if (std::holds_alternative<Coord>(cmd.params))
        {
            const auto &coord = std::get<Coord>(cmd.params);
            snapshot.params.emplace<StepRecorder::Coord>(StepRecorder::Coord{coord.x, coord.y});
        }
        else
        {
            snapshot.params.emplace<int>(std::get<int>(cmd.params));
        }

        config.commands.emplace_back(std::move(snapshot));
    }

    return config;
}

MainWindow::operator bool() const
{
    return _show;
}

bool MainWindow::Draw()
{
    ImGui::PushFont(Global::font_simhei);

    static const ImVec2 sc_center = {static_cast<float>(GetSystemMetrics(SM_CXSCREEN)) / 2.f,
                                     static_cast<float>(GetSystemMetrics(SM_CYSCREEN)) / 2.f};
    static constexpr ImVec2 half = {.5f, .5f};
    ImGui::SetNextWindowPos(sc_center, ImGuiCond_FirstUseEver, half);
    ImGui::Begin(Global::ApplicationName, &_show,
                 _script_file_modified ? (_wnd_flags | ImGuiWindowFlags_UnsavedDocument) : _wnd_flags);
    ImGui::BeginDisabled(Global::worker.IsRunning());

    ImGuiViewport *viewport = ImGui::GetWindowViewport();
    ImVec2 wnd_center = viewport->GetCenter();
    auto hwnd = static_cast<HWND>(viewport->PlatformHandleRaw);

    if (!Global::worker.IsRunning())
    {
        Global::worker.SetRunConfig(MakeRunConfig());
    }

    // issues displaying task icons
    if (_first_loop)
    {
        _first_loop = false;
        SetWindowPos(hwnd, HWND_NOTOPMOST, 0, 0, 0, 0, SWP_NOSIZE | SWP_NOMOVE);
        SetForegroundWindow(hwnd);
        SetActiveWindow(hwnd);
    }

    static std::string notice_content;
    static bool mw_notice = false;
    {
        if (mw_notice)
        {
            ImGui::OpenPopup("提示");
            mw_notice = false;
        }

        ImGui::SetNextWindowPos(wnd_center, ImGuiCond_Appearing, half);
        static ImVec2 wnd_size = {300.f * Global::MainScale, 0};
        ImGui::SetNextWindowSize(wnd_size);
        if (ImGui::BeginPopupModal("提示", nullptr, ImGuiWindowFlags_NoMove | ImGuiWindowFlags_AlwaysAutoResize))
        {
            ImGui::Text("%s", notice_content.c_str());
            ImGui::SetCursorPosY(120.0f * Global::MainScale);
            if (ImGui::Button(" 确定 "))
            {
                ImGui::CloseCurrentPopup();
                notice_content = "";
            }

            ImGui::EndPopup();
        }
    }

    static bool mw_new_file = false;
    {
        static ImGui::FileBrowser new_script_dialog{ImGuiFileBrowserFlags_CloseOnEsc |
                                                    ImGuiFileBrowserFlags_CreateNewDir |
                                                    ImGuiFileBrowserFlags_EnterNewFilename};
        if (mw_new_file)
        {
            new_script_dialog.SetTitle("新建脚本");
            new_script_dialog.SetInputName("新建脚本.txt");
            new_script_dialog.Open();
            mw_new_file = false;
        }

        ImGui::SetNextWindowPos(wnd_center, ImGuiCond_Appearing, half);
        new_script_dialog.Display();

        if (new_script_dialog.HasSelected())
        {
            auto filepath = new_script_dialog.GetSelected();
            if (std::filesystem::exists(filepath))
            {
                notice_content = "文件已存在";
                mw_notice = true;
            }
            else
            {
                _cmd_list.clear();
                if (_script_file.is_open())
                    _script_file.close();

                _script_file.open(filepath, std::ios::out);
                if (!_script_file.is_open())
                {
                    notice_content = "打开文件失败";
                    mw_notice = true;
                }
                _script_file_path = std::move(filepath);
            }
            new_script_dialog.ClearSelected();
        }
    }

    static bool mw_save = false;
    {
        static ImGui::FileBrowser save_dialog{ImGuiFileBrowserFlags_CloseOnEsc | ImGuiFileBrowserFlags_CreateNewDir |
                                              ImGuiFileBrowserFlags_EnterNewFilename};
        if (mw_save)
        {
            save_dialog.SetTitle("保存脚本");
            save_dialog.SetInputName("新建脚本.txt");
            save_dialog.Open();
            mw_save = false;
        }

        ImGui::SetNextWindowPos(wnd_center, ImGuiCond_Appearing, half);
        save_dialog.Display();

        if (save_dialog.HasSelected())
        {
            auto filepath = save_dialog.GetSelected();
            if (std::filesystem::exists(filepath))
            {
                notice_content = "文件已存在";
                mw_notice = true;
            }
            else
            {
                assert(!_script_file.is_open());
                _script_file.open(filepath, std::ios::out);
                if (_script_file.is_open())
                {
                    SaveScriptToFile(_cmd_list, _script_file);
                    _script_file_path = std::move(filepath);
                    _script_file_modified = false;
                }
                else
                {
                    notice_content = "创建文件失败";
                    mw_notice = true;
                }
            }
            save_dialog.ClearSelected();
        }
    }

    static bool mw_open = false;
    {
        static ImGui::FileBrowser open_script_dialog{ImGuiFileBrowserFlags_CloseOnEsc |
                                                     ImGuiFileBrowserFlags_CreateNewDir |
                                                     ImGuiFileBrowserFlags_EnterNewFilename};
        if (mw_open)
        {
            open_script_dialog.SetTitle("打开脚本");
            open_script_dialog.Open();
            mw_open = false;
        }

        ImGui::SetNextWindowPos(wnd_center, ImGuiCond_Appearing, half);
        open_script_dialog.Display();

        if (open_script_dialog.HasSelected())
        {
            auto filepath = open_script_dialog.GetSelected();
            if (std::filesystem::is_regular_file(filepath))
            {
                _script_file.open(filepath, std::ios::in);
                if (_script_file.is_open())
                {
                    _cmd_list.clear();
                    auto result = LoadScriptFromFile(_cmd_list, _script_file);
                    // load script failed
                    if (!std::get<0>(result))
                    {
                        _script_file.close();
                        notice_content = std::get<1>(result);
                        mw_notice = true;
                    }
                    _script_file_path = std::move(filepath);
                }
                else
                {
                    notice_content = "打开文件失败";
                    mw_notice = true;
                }
            }
            else
            {
                notice_content = "不是有效的文件路径";
                mw_notice = true;
            }
            open_script_dialog.ClearSelected();
        }
    }

    static bool mw_saveas = false;
    {
        static ImGui::FileBrowser saveas_dialog{ImGuiFileBrowserFlags_CloseOnEsc | ImGuiFileBrowserFlags_CreateNewDir |
                                                ImGuiFileBrowserFlags_EnterNewFilename};
        if (mw_saveas)
        {
            saveas_dialog.SetTitle("脚本另存为");
            saveas_dialog.SetInputName("新建脚本.txt");
            saveas_dialog.Open();
            mw_saveas = false;
        }

        ImGui::SetNextWindowPos(wnd_center, ImGuiCond_Appearing, half);
        saveas_dialog.Display();

        if (saveas_dialog.HasSelected())
        {
            auto filepath = saveas_dialog.GetSelected();
            if (std::filesystem::exists(filepath))
            {
                notice_content = "文件已存在";
                mw_notice = true;
            }
            else
            {
                std::fstream file(filepath, std::ios::out);
                SaveScriptToFile(_cmd_list, file);
                file.close();
            }
            saveas_dialog.ClearSelected();
        }
    }

    static bool mw_modify_hotkey = false;
    {
        static int hotkey_type = static_cast<int>(Hotkey::Type::CombinationKey);
        static int mouse_button = static_cast<int>(Hotkey::MouseXButton::NIL);
        static bool use_ctrl = true;
        static bool use_alt = false;
        static bool use_shift = true;
        static size_t char_key = 20;
        static size_t fn_key = 0;

        if (mw_modify_hotkey)
        {
            ImGui::OpenPopup("修改快捷键");
            mw_modify_hotkey = false;
        }

        ImGui::SetNextWindowPos(wnd_center, ImGuiCond_Appearing, half);
        if (ImGui::BeginPopupModal("修改快捷键", nullptr, ImGuiWindowFlags_AlwaysAutoResize | ImGuiWindowFlags_NoMove))
        {
            ImGui::SeparatorText("快捷键类型");

            ImGui::RadioButton("鼠标侧键", &hotkey_type, static_cast<int>(Hotkey::Type::MouseXButton));
            ImGui::SameLine();
            ImGui::RadioButton("组合键", &hotkey_type, static_cast<int>(Hotkey::Type::CombinationKey));
            ImGui::SameLine();
            ImGui::RadioButton("功能键", &hotkey_type, static_cast<int>(Hotkey::Type::FunctionKey));

            ImGui::SeparatorText("快捷键设置");

            switch (static_cast<Hotkey::Type>(hotkey_type))
            {
            case Hotkey::Type::MouseXButton: {
                ImGui::RadioButton("侧键1", &mouse_button, static_cast<int>(Hotkey::MouseXButton::SideKey1));
                ImGui::SameLine();
                ImGui::RadioButton("侧键2", &mouse_button, static_cast<int>(Hotkey::MouseXButton::SideKey2));
                break;
            }

            case Hotkey::Type::CombinationKey: {
                ImGui::Checkbox("Ctrl", &use_ctrl);
                ImGui::SameLine();
                ImGui::Checkbox("Alt", &use_alt);
                ImGui::SameLine();
                ImGui::Checkbox("Shift", &use_shift);

                ImGui::SameLine();
                if (ImGui::BeginCombo("##字符键列表", Hotkey::CharKeyList[char_key], ImGuiComboFlags_WidthFitPreview))
                {
                    for (size_t i = 0; i < 36; ++i)
                    {
                        bool is_selected = char_key == i;

                        if (ImGui::Selectable(Hotkey::CharKeyList[i], is_selected))
                            char_key = i;

                        if (is_selected)
                            ImGui::SetItemDefaultFocus();
                    }

                    ImGui::EndCombo();
                }

                break;
            }

            case Hotkey::Type::FunctionKey: {
                if (ImGui::BeginCombo("##功能键列表", Hotkey::FnKeyList[fn_key], ImGuiComboFlags_WidthFitPreview))
                {
                    for (size_t i = 0; i < 12; ++i)
                    {
                        bool is_selected = fn_key == i;

                        if (ImGui::Selectable(Hotkey::FnKeyList[i], is_selected))
                            fn_key = i;

                        if (is_selected)
                            ImGui::SetItemDefaultFocus();
                    }

                    ImGui::EndCombo();
                }

                break;
            }

            case Hotkey::Type::NIL:
            default:
                break;
            }

            ImGui::NewLine();

            if (ImGui::Button("应用"))
            {
                switch (static_cast<Hotkey::Type>(hotkey_type))
                {
                case Hotkey::Type::MouseXButton: {
                    Global::hotkey_manager.Reset();
                    LLMouseHook::InstallHook([](int nCode, WPARAM wParam, LPARAM lParam) -> LRESULT {
                        auto *mouse_struct = reinterpret_cast<MSLLHOOKSTRUCT *>(lParam);

                        if (wParam == WM_XBUTTONUP)
                        {

                            if (HIWORD(mouse_struct->mouseData) == mouse_button)
                            {
                                using namespace Global;
                                worker.IsRunning() ? worker.Stop() : worker.Start();
                            }

                            return TRUE;
                        }

                        return FALSE;
                    });
                    break;
                }

                case Hotkey::Type::CombinationKey: {
                    if (!Global::hotkey_manager.SetCombinationKey(use_ctrl, use_alt, use_shift, char_key))
                    {
                        Debug::Print("[Hotkey::SetCombinationKey] Failed");
                        MessageBoxW(Global::hwnd, L"快捷键设置失败.", L"遇到错误",
                                    MB_ICONERROR | MB_SYSTEMMODAL | MB_OK);
                    }
                    break;
                }

                case Hotkey::Type::FunctionKey: {
                    if (!Global::hotkey_manager.SetFunctionKey(fn_key))
                    {
                        Debug::Print("[Hotkey::SetFunctionKey] Failed");
                        MessageBoxW(Global::hwnd, L"快捷键设置失败.", L"遇到错误",
                                    MB_ICONERROR | MB_SYSTEMMODAL | MB_OK);
                    }
                    break;
                }

                case Hotkey::Type::NIL:
                    break;
                }
            }

            ImGui::SameLine();

            if (ImGui::Button("退出"))
            {
                ImGui::CloseCurrentPopup();
            }

            ImGui::EndPopup();
        }
    }

    // menu bar
    {
        // menu bar functions
        static const auto menu_new = [&]() -> void {
            if (_script_file_modified)
            {
                notice_content = "先保存当前脚本的说？";
                mw_notice = true;
            }
            else
            {
                mw_new_file = true;
            }
        };
        static const auto menu_save = [&]() -> void {
            if (_script_file.is_open())
            {
                _script_file.close();
                _script_file.open(_script_file_path, std::ios::out | std::ios::trunc);
                SaveScriptToFile(_cmd_list, _script_file);
                _script_file_modified = false;
            }
            else
            {
                mw_save = true;
            }
        };
        static const auto menu_open = [&]() -> void {
            if (_script_file_modified)
            {
                notice_content = "先保存当前脚本的说？";
                mw_notice = true;
            }
            else
            {
                if (_script_file.is_open())
                {
                    _script_file.close();
                }
                mw_open = true;
            }
        };
        static const auto menu_saveas = [&]() -> void { mw_saveas = true; };

        // shortcut keys for triggering menu functions
        if (ImGui::Shortcut(ImGuiMod_Ctrl | ImGuiKey_N))
            menu_new();
        if (ImGui::Shortcut(ImGuiMod_Ctrl | ImGuiKey_S))
            menu_save();
        if (ImGui::Shortcut(ImGuiMod_Ctrl | ImGuiKey_O))
            menu_open();
        if (ImGui::Shortcut(ImGuiMod_Ctrl | ImGuiKey_E))
            menu_saveas();

        // draw menu bar
        if (ImGui::BeginMenuBar())
        {
            if (ImGui::BeginMenu("文件"))
            {
                if (ImGui::MenuItem("新建", "Ctrl+N"))
                {
                    menu_new();
                }

                if (ImGui::MenuItem("保存", "Ctrl+S"))
                {
                    menu_save();
                }

                if (ImGui::MenuItem("打开", "Ctrl+O   "))
                {
                    menu_open();
                }

                if (ImGui::MenuItem("另存为", "Ctrl+E"))
                {
                    menu_saveas();
                }

                if (ImGui::MenuItem("退出"))
                {
                    if (_script_file_modified)
                    {
                        if (MessageBoxW(Global::hwnd, L"确定不保存就退出吗？", L"重要提示",
                                        MB_ICONINFORMATION | MB_SYSTEMMODAL | MB_YESNO) == IDYES)
                            _show = false;
                    }
                    else
                        _show = false;
                }

                ImGui::EndMenu();
            }

            if (ImGui::BeginMenu("首选项"))
            {
                static bool always_on_top = false;
                if (ImGui::MenuItem("始终置顶", nullptr, &always_on_top))
                {
                    if (always_on_top)
                    {
                        Utils::SetAlwaysOnTop(Global::hwnd);
                        Utils::SetAlwaysOnTop(hwnd);
                    }
                    else
                    {
                        Utils::UnsetAlwaysOnTop(Global::hwnd);
                        Utils::UnsetAlwaysOnTop(hwnd);
                    }
                }

                if (ImGui::MenuItem("修改快捷键"))
                    mw_modify_hotkey = true;

                ImGui::EndMenu();
            }

#ifdef _DEBUG
            if (ImGui::BeginMenu("调试"))
            {
                ImGui::MenuItem("Demo", nullptr, &Global::show_demo_window);
                ImGui::MenuItem("Debug", nullptr, &Global::show_debug_window);
                ImGui::MenuItem("Debug Log", nullptr, &Global::show_debug_log_window);
                ImGui::MenuItem("Style Editor", nullptr, &Global::show_style_editor_window);
                ImGui::MenuItem("About", nullptr, &Global::show_about_window);
                ImGui::EndMenu();
            }
#endif

            if (ImGui::BeginMenu(" ", false))
            {
                ImGui::EndMenu();
            }

            if (ImGui::BeginMenu(Global::hotkey_manager.GetHotkeyNameText().c_str(), false))
            {
                ImGui::EndMenu();
            }

            ImGui::EndMenuBar();
        }
    }

    float cmd_list_width = 220.f * Global::MainScale;
    float input_width = 130.f * Global::MainScale;

    ImGui::SeparatorText("添加指令");
    {
        static int cmd_list_selected = 0;

        ImGui::SetNextItemWidth(cmd_list_width);
        if (ImGui::BeginCombo("##select_command", OPCode2String[cmd_list_selected]))
        {
            for (int i = 0; i < 194; ++i)
            {
                bool selected = cmd_list_selected == i;
                if (ImGui::Selectable(OPCode2String[i], selected))
                    cmd_list_selected = i;

                if (selected)
                    ImGui::SetItemDefaultFocus();
            }

            ImGui::EndCombo();
        }
        ImGui::SetItemTooltip("指令列表");

        ImGui::SameLine();

        static Coord coord{0, 0};
        static int cmd_delay = 100;
        static int mw_distance = 0;

        switch (static_cast<OPCode>(cmd_list_selected))
        {
        case OPCode::MM_ABS:
        case OPCode::MM_REL:
            ImGui::TextUnformatted("屏幕坐标:");
            ImGui::SameLine();
            ImGui::SetNextItemWidth(input_width);
            ImGui::InputInt2("##coord", &coord.x);
            break;
        case OPCode::NIL:
            ImGui::TextUnformatted("延迟时间:");
            ImGui::SameLine();
            ImGui::SetNextItemWidth(input_width);
            ImGui::InputInt("##delay", &cmd_delay);
            break;
        case OPCode::MW:
            ImGui::TextUnformatted("滚动距离:");
            ImGui::SameLine();
            ImGui::SetNextItemWidth(input_width);
            ImGui::InputInt("##wheel_distance", &mw_distance);
        default:
            break;
        }

        ImGui::SameLine();

        static int insert_pos = -1;
        ImGui::TextUnformatted("位置:");
        ImGui::SameLine();
        ImGui::SetNextItemWidth(input_width);
        ImGui::InputInt("##insert_pos", &insert_pos);
        ImGui::SetItemTooltip("插入指定序号之后 (-1 代表插入末尾)");

        ImGui::SameLine();

        if (ImGui::Button("添加指令"))
        {
            Command cmd{};
            cmd.opcode_str = OPCode2String[cmd_list_selected];
            cmd.opcode = static_cast<OPCode>(cmd_list_selected);
            if (cmd.opcode == OPCode::NIL)
                cmd.params.emplace<int>(cmd_delay);
            else if (cmd.opcode == OPCode::MW)
                cmd.params.emplace<int>(mw_distance);
            else if (cmd.opcode == OPCode::MM_REL || cmd.opcode == OPCode::MM_ABS)
                cmd.params.emplace<Coord>(coord);

            if (insert_pos == -1)
            {
                _cmd_list.emplace_back(cmd);
            }
            else
            {
                auto it = _cmd_list.begin();
                while (insert_pos > 0)
                {
                    ++it;
                    --insert_pos;
                }
                _cmd_list.insert(it, cmd);
            }

            _script_file_modified = true;
        }
    }

    ImGui::SeparatorText("已添加的指令");
    {
        float params_width = 200.f * Global::MainScale;
        float op_width = 130.f * Global::MainScale;

        // table head
        static ImVec2 thead_size{-ImGui::GetStyle().ScrollbarSize, 0};
        ImGui::BeginChild("##thead_container", thead_size, ImGuiChildFlags_AutoResizeY);
        if (ImGui::BeginTable("##thead", 4, ImGuiTableFlags_RowBg | ImGuiTableFlags_Borders))
        {
            // headers
            ImGui::TableSetupColumn("序号", ImGuiTableColumnFlags_WidthFixed, 50.f);
            ImGui::TableSetupColumn("指令", ImGuiTableColumnFlags_WidthFixed, cmd_list_width);
            ImGui::TableSetupColumn("参数", ImGuiTableColumnFlags_WidthStretch, params_width);
            ImGui::TableSetupColumn("操作", ImGuiTableColumnFlags_WidthFixed, op_width);
            ImGui::TableHeadersRow();
            ImGui::EndTable();
        }
        ImGui::EndChild();

        // table body
        static ImVec2 tbody_size = {0, 300};
        ImGui::BeginChild("##tbody_container", tbody_size, NULL, ImGuiWindowFlags_AlwaysVerticalScrollbar);
        if (ImGui::BeginTable("##tbody", 4, ImGuiTableFlags_RowBg | ImGuiTableFlags_Borders))
        {
            // headers
            ImGui::TableSetupColumn("序号", ImGuiTableColumnFlags_WidthFixed, 50.f);
            ImGui::TableSetupColumn("指令", ImGuiTableColumnFlags_WidthFixed, cmd_list_width);
            ImGui::TableSetupColumn("参数", ImGuiTableColumnFlags_WidthStretch, params_width);
            ImGui::TableSetupColumn("操作", ImGuiTableColumnFlags_WidthFixed, op_width);
            // ImGui::TableHeadersRow();

            // body
            static bool require_delete = false;
            static size_t erase_index = 0;

            for (size_t i = 0; i < _cmd_list.size(); ++i)
            {
                ImGui::TableNextRow();

                ImGui::TableSetColumnIndex(0);
                ImGui::Text("%zu", i);

                ImGui::TableSetColumnIndex(1);
                ImGui::TextUnformatted(_cmd_list[i].opcode_str);

                ImGui::TableSetColumnIndex(2);
                std::string params_id = "params_" + std::to_string(i);
                ImGui::SetNextItemWidth(params_width);
                ImGui::PushID(params_id.c_str());
                switch (_cmd_list[i].opcode)
                {
                case OPCode::MM_REL:
                case OPCode::MM_ABS: {
                    auto &coord = std::get<Coord>(_cmd_list[i].params);
                    if (ImGui::InputInt2("(x, y)", &coord.x))
                    {
                        _script_file_modified = true;
                    }
                    break;
                }
                case OPCode::NIL: {
                    ImGui::SetNextItemWidth(input_width);
                    if (ImGui::InputInt("ms", &std::get<int>(_cmd_list[i].params)))
                    {
                        _script_file_modified = true;
                    }
                    break;
                }
                case OPCode::MW: {
                    ImGui::SetNextItemWidth(input_width);
                    if (ImGui::InputInt("dist", &std::get<int>(_cmd_list[i].params)))
                    {
                        _script_file_modified = true;
                    }
                    break;
                }
                default:
                    ImGui::TextUnformatted("N/A");
                    break;
                }
                ImGui::PopID();

                ImGui::TableSetColumnIndex(3);
                ImGui::PushID(static_cast<int>(i));
                if (ImGui::Button(" 删除 "))
                {
                    erase_index = i;
                    require_delete = true;
                }
                ImGui::PopID();
            }

            if (require_delete)
            {
                _cmd_list.erase(_cmd_list.begin() + static_cast<long long>(erase_index));
                require_delete = false;
                erase_index = 0;
                _script_file_modified = true;
            }

            ImGui::EndTable();
        }
        ImGui::EndChild();
    }

    ImGui::EndDisabled();
    ImGui::End();
    ImGui::PopFont();
    return true;
}
