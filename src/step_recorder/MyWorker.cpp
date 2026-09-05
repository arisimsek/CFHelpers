#include "MyWorker.hpp"

#include <utility>

#include "Global.h"
#include "StepRecorderWorkflow.hpp"

MyWorker &MyWorker::New()
{
    static MyWorker worker;
    return worker;
}

void MyWorker::SetRunConfig(StepRecorder::RunConfig config)
{
    if (!IsRunning())
    {
        _config = std::move(config);
    }
}

void MyWorker::Start()
{
    Worker::Start();
}

void MyWorker::Start(StepRecorder::RunConfig config)
{
    SetRunConfig(std::move(config));
    Start();
}

void MyWorker::inner_func()
{
    using namespace Global;

    StepRecorder::Services services{virtual_input};
    StepRecorder::Runtime runtime{
        [this](const int milliseconds) { return SleepFor(milliseconds); },
        [this]() { return _running.load(); },
        [this]() { _running = false; },
    };

    StepRecorder::RunStepRecorderWorkflow(_config, services, runtime);
}
