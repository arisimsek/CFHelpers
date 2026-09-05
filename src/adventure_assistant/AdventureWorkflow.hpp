#pragma once

#include <functional>

#include "AdventureSettings.hpp"

class Logger;
class VirtualInput;

namespace AdventureAssistant
{

struct Services
{
    VirtualInput &input;
    Logger &logger;
};

struct Runtime
{
    std::function<bool(int)> sleep_for;
    std::function<bool()> is_running;
    std::function<void()> stop;
};

void RunAdventureWorkflow(const RunConfig &config, Services services, const Runtime &runtime, size_t &loop_count);

} // namespace AdventureAssistant
