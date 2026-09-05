#pragma once

#include "Worker.hpp"
#include "TradeSettings.hpp"

class MyWorker final : private Worker
{
public:
    using Worker::IsRunning;
    using Worker::Stop;

    static MyWorker &New();
    void Start(TradeHelper::RunConfig config);

private:
    using Worker::Worker;
    void inner_func() override;

    TradeHelper::RunConfig _config{};
};
