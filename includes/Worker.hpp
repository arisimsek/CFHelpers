#pragma once

#include <windows.h>

#include <atomic>
#include <chrono>
#include <memory>
#include <mutex>
#include <thread>

#include "Debug.h"
#include "Logger.hpp"
#include "NonCopyable.h"

class Worker: public NonCopyable
{
  public:
    Worker() = default;
    virtual ~Worker()
    {
        Stop();
        Reset();
    }

    virtual void inner_func() = 0;

    bool SleepFor(const int milliseconds) const
    {
        // return WaitForSingleObject(_interrupt_sleeping, milliseconds) != WAIT_OBJECT_0;
        if (!_interrupt_sleeping)
        {
            return false;
        }

        const DWORD result = WaitForSingleObject(_interrupt_sleeping, milliseconds);
        ResetEvent(_interrupt_sleeping);
        return result == WAIT_TIMEOUT;
    }

    explicit operator bool() const
    {
        return _running && (_thread != nullptr);
    }

    bool IsRunning() const
    {
        return _running && (_thread != nullptr);
    }

    void Reset()
    {
        _running = false;

        if (_interrupt_sleeping != nullptr)
        {
            SetEvent(_interrupt_sleeping);
        }

        if (_thread && _thread->joinable())
        {
            _thread->join();
            _thread.reset();
        }

        if (_interrupt_sleeping != nullptr)
        {
            CloseHandle(_interrupt_sleeping);
            _interrupt_sleeping = nullptr;
        }
    }

    void Start()
    {
        std::lock_guard<std::mutex> lock(_mutex);

        if (IsRunning())
        {
            Debug::Print("Worker thread is already running.");
            return;
        }

        Reset();
        Debug::Print("Starting worker thread...");

        // set the running flag
        _running = true;

        _interrupt_sleeping = CreateEvent(nullptr, TRUE, FALSE, nullptr);

        // create the worker thread
        try
        {
            _thread = std::make_unique<std::thread>([this]() { this->inner_func(); });
            Debug::Print("Worker thread started.");
        }
        catch (const std::exception &e)
        {
            _running = false;
            Debug::Print("Failed to start worker thread: " + std::string(e.what()));
            Reset();
        }
    }

    void Stop()
    {
        std::lock_guard<std::mutex> lock(_mutex);

        if (!IsRunning())
        {
            Debug::Print("Worker thread is not running.");
            Reset();
            return;
        }

        Debug::Print("Stopping worker thread...");

        // signal the worker thread to stop
        _running = false;

        // interrupt the sleep state of the worker thread
        if (_interrupt_sleeping)
        {
            SetEvent(_interrupt_sleeping);
        }

        // release resources
        Reset();

        Debug::Print("Worker thread stopped.");
    }

    mutable std::mutex _mutex;
    std::atomic<bool> _running{false};
    HANDLE _interrupt_sleeping{nullptr};
    std::unique_ptr<std::thread> _thread;
};
