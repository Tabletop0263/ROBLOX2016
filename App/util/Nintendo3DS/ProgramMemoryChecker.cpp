// ProgramMemoryChecker.cpp — Nintendo 3DS implementation

#include "ProgramMemoryChecker.h"

namespace RBX
{

bool isMachO()
{
    // 3DS executables are not Mach-O format
    return false;
}

} // namespace RBX
