#include "eu/editor/grid.h"


namespace // internal
{
    namespace internal
    {
        float
        get_lower_bound(float num, float gran)
        {
            return std::floor(num / gran) * gran;
        }


        float
        get_upper_bound(float num, float gran)
        {
            return std::ceil(num / gran) * gran;
        }

        float
        round(float num, float gran)
        {
            const float lower = get_lower_bound(num, gran);
            const float upper = get_upper_bound(num, gran);
            const float percent = (num - lower) / gran;
            // 1.0 is upper, 0.0 is lower, 0.25 is 25% between
            // lower and upper, moving from lower to upper

            if (percent >= 0.5f)
            {
                return upper;
            }

            return lower;
        }
    }
}

namespace eu::editor
{
    float
    snap_to(float val, float step)
    {
        return internal::round(val, step);
    }
}
