#include <chrono>
#include <cstdlib>
#include <exception>
#include <iostream>

#include <windows.h>

#include "VirtualInput.hpp"
#include "VirtualInputTestWorkflow.hpp"

int main()
{
    std::system("chcp 65001 > nul");

    try
    {
        auto &vi = VirtualInput::New();

        VirtualInputTest::RunConfig config{};
        VirtualInputTest::Services services{vi, std::cout};
        VirtualInputTest::Runtime runtime{
            [](std::chrono::milliseconds duration) { ::Sleep(static_cast<DWORD>(duration.count())); },
            [] { std::system("pause"); },
            [] { std::system("cls"); },
        };

        VirtualInputTest::RunVirtualInputTestWorkflow(config, services, runtime);
    }
    catch (const std::exception &e)
    {
        std::cout << "Error: " << e.what() << std::endl;
        return -1;
    }

    return 0;
}
