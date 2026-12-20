#pragma once
#include "companion.hpp"

namespace companion::ru {
// Validate complete chat messages before display or speech. Never replay a tool call.
Reply askChat(const Connection& connection, const std::wstring& system, std::vector<Turn> turns,
              const Post& transport, int tokens, const Tools* tools = nullptr, Trace* trace = nullptr);
}
