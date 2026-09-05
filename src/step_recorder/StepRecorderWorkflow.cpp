#include "StepRecorderWorkflow.hpp"

#include <algorithm>
#include <array>

#include <windows.h>
#include <winuser.h>

#include "Debug.h"
#include "VirtualInput.hpp"

namespace StepRecorder
{

namespace
{
constexpr int FIRST_KEYBOARD_OPCODE = 14;
constexpr std::array<int, 90> KEYBOARD_VK_CODES = {
    VK_ESCAPE,
    VK_F1,
    VK_F2,
    VK_F3,
    VK_F4,
    VK_F5,
    VK_F6,
    VK_F7,
    VK_F8,
    VK_F9,
    VK_F10,
    VK_F11,
    VK_F12,
    VK_SNAPSHOT,
    VK_SCROLL,
    VK_PAUSE,
    VK_CANCEL,
    VK_OEM_3,
    '1',
    '2',
    '3',
    '4',
    '5',
    '6',
    '7',
    '8',
    '9',
    '0',
    VK_OEM_MINUS,
    VK_OEM_PLUS,
    VK_BACK,
    VK_TAB,
    'Q',
    'W',
    'E',
    'R',
    'T',
    'Y',
    'U',
    'I',
    'O',
    'P',
    VK_OEM_4,
    VK_OEM_6,
    VK_OEM_5,
    VK_CAPITAL,
    'A',
    'S',
    'D',
    'F',
    'G',
    'H',
    'J',
    'K',
    'L',
    VK_OEM_1,
    VK_OEM_7,
    VK_RETURN,
    VK_LSHIFT,
    'Z',
    'X',
    'C',
    'V',
    'B',
    'N',
    'M',
    VK_OEM_COMMA,
    VK_OEM_PERIOD,
    VK_OEM_2,
    VK_RSHIFT,
    VK_LCONTROL,
    VK_LWIN,
    VK_LMENU,
    VK_SPACE,
    VK_RMENU,
    VK_RWIN,
    VK_APPS,
    0,
    VK_RCONTROL,
    VK_INSERT,
    VK_HOME,
    VK_PRIOR,
    VK_DELETE,
    VK_END,
    VK_NEXT,
    VK_UP,
    VK_LEFT,
    VK_RIGHT,
    VK_DOWN,
    VK_NUMLOCK,
};

bool SleepOrStop(const Runtime &runtime, const int milliseconds)
{
    return runtime.sleep_for(std::max(0, milliseconds));
}

void ExecuteKeyboardCommand(VirtualInput &input, const int opcode)
{
    const int index = (opcode - FIRST_KEYBOARD_OPCODE) / 2;
    if (index < 0 || index >= static_cast<int>(KEYBOARD_VK_CODES.size()))
    {
        return;
    }

    const int vk = KEYBOARD_VK_CODES[static_cast<size_t>(index)];
    if (vk == 0)
    {
        return;
    }

    const int flag = ((opcode - FIRST_KEYBOARD_OPCODE) % 2 == 0) ? VI_KEY_DOWN : VI_KEY_UP;
    input.PressKey(input.GetKeyCode(vk), flag);
}

} // namespace

void RunStepRecorderWorkflow(const RunConfig &config, Services services, const Runtime &runtime)
{
    auto &virtual_input = services.input;

    Debug::Print("开始运行.");

    for (const auto &cmd : config.commands)
    {
        if (!runtime.is_running())
        {
            break;
        }

        switch (cmd.opcode)
        {
        case 0:
            if (!SleepOrStop(runtime, std::get<int>(cmd.params)))
            {
                runtime.stop();
                Debug::Print("结束运行");
                return;
            }
            break;

        case 1:
            virtual_input.MouseWheel(std::get<int>(cmd.params));
            break;

        case 2: {
            const auto &[x, y] = std::get<Coord>(cmd.params);
            virtual_input.MouseMoveRelative(x, y);
            break;
        }

        case 3: {
            const auto &[x, y] = std::get<Coord>(cmd.params);
            virtual_input.MouseMove(x, y);
            break;
        }

        case 4:
            virtual_input.MouseButton(VI_MOUSE_LEFT_DOWN);
            break;
        case 5:
            virtual_input.MouseButton(VI_MOUSE_LEFT_UP);
            break;
        case 6:
            virtual_input.MouseButton(VI_MOUSE_MIDDLE_DOWN);
            break;
        case 7:
            virtual_input.MouseButton(VI_MOUSE_MIDDLE_UP);
            break;
        case 8:
            virtual_input.MouseButton(VI_MOUSE_RIGHT_DOWN);
            break;
        case 9:
            virtual_input.MouseButton(VI_MOUSE_RIGHT_UP);
            break;
        case 10:
        case 11:
        case 12:
        case 13:
            break;
        default:
            ExecuteKeyboardCommand(virtual_input, cmd.opcode);
            break;
        }
    }

    runtime.stop();
    Debug::Print("结束运行");
}

} // namespace StepRecorder
