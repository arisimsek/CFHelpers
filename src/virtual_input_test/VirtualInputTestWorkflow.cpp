#include "VirtualInputTestWorkflow.hpp"

#include <array>
#include <ostream>
#include <utility>

#include <windows.h>

#include "VirtualInput.hpp"

namespace VirtualInputTest
{
namespace
{
void SleepFor(const Runtime &runtime, int milliseconds)
{
    if (runtime.sleep_for)
    {
        runtime.sleep_for(std::chrono::milliseconds(milliseconds));
    }
}

void Pause(const Runtime &runtime)
{
    if (runtime.pause)
    {
        runtime.pause();
    }
}

void ClearScreen(const Runtime &runtime)
{
    if (runtime.clear_screen)
    {
        runtime.clear_screen();
    }
}
} // namespace

void RunVirtualInputTestWorkflow(const RunConfig &config, Services services, const Runtime &runtime)
{
    auto &vi = services.input;
    auto &out = services.output;

    static constexpr std::array<std::pair<int, int>, 13> kMousePath = {
        {{0, 0},     {100, 100}, {200, 200}, {300, 300}, {400, 400},  {500, 500},  {600, 600},
         {700, 600}, {800, 600}, {900, 600}, {1000, 600}, {1100, 600}, {1200, 600}}};

    out << "准备测试鼠标移动功能....\r\n";
    Pause(runtime);

    for (const auto [x, y] : kMousePath)
    {
        vi.MouseMove(x, y);
        SleepFor(runtime, config.movement_delay_ms);
    }

    out << "您是否注意到鼠标移动了?\r\n";
    Pause(runtime);
    ClearScreen(runtime);

    out << "准备测试键盘模拟功能....\r\n";
    Pause(runtime);

    vi.PressKey(vi.GetKeyCode(VK_LWIN), VI_KEY_DOWN);
    SleepFor(runtime, config.key_delay_ms);
    vi.PressKey(vi.GetKeyCode('S'), VI_KEY_DOWN);
    SleepFor(runtime, config.key_delay_ms);
    vi.PressKey(vi.GetKeyCode('S'), VI_KEY_UP);
    SleepFor(runtime, config.key_delay_ms);
    vi.PressKey(vi.GetKeyCode(VK_LWIN), VI_KEY_UP);
    SleepFor(runtime, config.final_delay_ms);

    auto text = config.test_text;
    vi.InputChar(text.data());

    out << "您是否注意到搜索被打开，并且输入了测试字符串?\r\n";
    Pause(runtime);
}
} // namespace VirtualInputTest
