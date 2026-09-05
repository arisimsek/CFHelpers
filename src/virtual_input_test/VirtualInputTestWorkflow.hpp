#pragma once

#include "VirtualInputTestSettings.hpp"

#include <chrono>
#include <functional>
#include <iosfwd>

class VirtualInput;

namespace VirtualInputTest
{
struct Services
{
    VirtualInput &input;
    std::ostream &output;
};

struct Runtime
{
    std::function<void(std::chrono::milliseconds)> sleep_for;
    std::function<void()> pause;
    std::function<void()> clear_screen;
};

void RunVirtualInputTestWorkflow(const RunConfig &config, Services services, const Runtime &runtime);
} // namespace VirtualInputTest
