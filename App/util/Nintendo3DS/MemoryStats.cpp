// MemoryStats.cpp — Nintendo 3DS implementation

#include "util/Nintendo3DS/MemoryStats.h"

#include <cstdint>

namespace RBX
{
namespace MemoryStats
{

uint64_t getTotalSystemRAMMB()
{
    // 3DS has 128 MB total RAM
    return 128;
}

uint64_t getAvailableSystemRAMMB()
{
    // ~96 MB available to userland titles
    return 96;
}

} // namespace MemoryStats
} // namespace RBX
