#pragma once

#include <functional>

#include "StepRecorderSettings.hpp"

class VirtualInput;

namespace StepRecorder
{

struct Services
{
    VirtualInput &input;
};

struct Runtime
{
    std::function<bool(int)> sleep_for;
    std::function<bool()> is_running;
    std::function<void()> stop;
};

void RunStepRecorderWorkflow(const RunConfig &config, Services services, const Runtime &runtime);

} // namespace StepRecorder
