#include "eu/core/stringutils.h"

#include <algorithm>

namespace internal
{
    namespace
    {
        char
        to_lower_char(char b)
        {
            if(b >= 'A' && b <= 'Z')
            {
                return static_cast<char>((static_cast<int>(b) - 'A') + 'a');
            }
            else
            {
                return b;
            }
        }
    }
}

namespace eu::core
{
std::string
to_lower(const std::string& str)
{
    std::string result = str;
    std::transform(result.begin(), result.end(), result.begin(), internal::to_lower_char);
    return result;
}
}