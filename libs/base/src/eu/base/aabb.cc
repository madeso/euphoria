#include "eu/base/aabb.h"

#include "eu/base/numeric.h"
#include "eu/base/range.h"

namespace eu
{
    Aabb::Aabb(const v3& amin, const v3& amax) : min(amin), max(amax)
    {
        ASSERT(is_valid());
    }


    v3
    Aabb::wrap(const v3& vec) const
    {
        ASSERT(is_valid());
#define COMP(C) \
    const auto C = ::eu::wrap(make_range(min.C, max.C), vec.C)
        COMP(x);
        COMP(y);
        COMP(z);
#undef COMP
        return v3 {x, y, z};
    }


    void
    Aabb::extend(const v3& vec)
    {
        ASSERT(is_valid());
        min = eu::min(min, vec);
        max = eu::max(max, vec);
    }


    void
    Aabb::extend(const Aabb& aabb)
    {
        ASSERT(is_valid());
        min = eu::min(min, aabb.min);
        max = eu::max(max, aabb.max);
    }


    Aabb
    Aabb::create_empty()
    {
        return Aabb {zero3f, zero3f};
    }


    v3
    Aabb::get_size() const
    {
        ASSERT(is_valid());
        return v3::From_To(min, max);
    }


    bool
    Aabb::is_valid() const
    {
#define M(var) min.var <= max.var
        return M(x) && M(y) && M(z);
#undef M
    }


    v3
    Aabb::get_offset() const
    {
        ASSERT(is_valid());
        return min;
    }


    void
    Aabb::offset(const v3& vec)
    {
        min += vec;
        max += vec;
    }


    Aabb
    Aabb::offset_copy(const v3& vec) const
    {
        auto self = *this;
        self.offset(vec);
        return self;
    }


    [[nodiscard]] std::vector<v3>
    Aabb::calc_all_corners() const
    {
        return
        {
            {min.x, min.y, min.z}, {max.x, min.y, min.z},
            {min.x, min.y, max.z}, {max.x, min.y, max.z},
            {min.x, max.y, min.z}, {max.x, max.y, min.z},
            {min.x, max.y, max.z}, {max.x, max.y, max.z},
        };
    }

    std::string
    to_string(const Aabb& a)
    {
        return fmt::format("{{ {}, {} }}", a.min, a.max);
    }
}
