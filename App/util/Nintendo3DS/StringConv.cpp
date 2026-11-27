// StringConv.cpp — Nintendo 3DS implementation

#include "util/Nintendo3DS/StringConv.h"

#include <string>

namespace RBX
{

std::string StringConv(const std::string &input)
{
    // On 3DS, strings are UTF-8; no conversion needed for now
    return input;
}

} // namespace RBX
