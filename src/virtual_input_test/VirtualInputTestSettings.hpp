#pragma once

#include <string>

namespace VirtualInputTest
{
struct RunConfig
{
    int movement_delay_ms = 500;
    int key_delay_ms = 300;
    int final_delay_ms = 500;
    std::string test_text = "Virtual Input Test 123!@#\n";
};
} // namespace VirtualInputTest
