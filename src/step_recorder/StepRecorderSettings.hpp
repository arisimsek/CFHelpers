#pragma once

#include <variant>
#include <vector>

namespace StepRecorder
{

struct Coord
{
    int x = 0;
    int y = 0;
};

struct Command
{
    int opcode = 0;
    std::variant<int, Coord> params{};
};

struct RunConfig
{
    std::vector<Command> commands{};
};

} // namespace StepRecorder
