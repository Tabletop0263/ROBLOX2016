#pragma once

#include <cstdint>

namespace RBX
{
namespace MemoryStats
{

/// Get total system RAM in MB.
uint64_t getTotalSystemRAMMB();

/// Get available system RAM in MB.
uint64_t getAvailableSystemRAMMB();

} // namespace MemoryStats
} // namespace RBX
