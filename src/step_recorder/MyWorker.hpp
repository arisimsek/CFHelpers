#pragma once

#include "StepRecorderSettings.hpp"
#include "Worker.hpp"

class MyWorker final : private Worker
{
public:
    using Worker::IsRunning;
    using Worker::Stop;

    static MyWorker& New();
    void SetRunConfig(StepRecorder::RunConfig config);
    void Start();
    void Start(StepRecorder::RunConfig config);

private:
    using Worker::Worker;
    void inner_func() override;

    StepRecorder::RunConfig _config{};
};
