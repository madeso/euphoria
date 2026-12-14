#include "eu/base/ray.h"



namespace eu
{


nr3::nr3(const v3& f, const n3& d)
    : from(f)
    , dir(d)
{
}


[[nodiscard]] std::optional<nr3>
nr3::From_To(const v3& afrom, const v3& ato)
{
    const auto normalized = v3::From_To(afrom, ato).get_normalized();
    if (normalized.has_value() == false)
    {
        return std::nullopt;
    }
    return nr3{afrom, *normalized};
}


[[nodiscard]] nr3
nr3::From_Direction(const n3& adir)
{
    return {zero3f, adir};
}


v3
nr3::get_point(float at) const
{
    return from + dir * at;
}


[[nodiscard]] nr3
nr3::get_transform(const m4& m) const
{
    return
    {
        m.get_transformed_point(from),
        m.get_transformed_vec(dir)
    };
}


r3::r3(const v3& f, const v3& d)
    : from(f)
    , dir(d)
{
}


[[nodiscard]] r3
r3::From_To(const v3& from, const v3& to)
{
    return r3{from, v3::From_To(from, to)};
}


[[nodiscard]] r3
r3::From_Direction(const v3& dir)
{
    return r3{zero3f, dir};
}


v3
r3::get_point(float at) const
{
    return from + dir * at;
}

std::optional<nr3>
r3::get_normalized() const
{
    const auto normalized = dir.get_normalized();
    if (normalized.has_value() == false)
    {
        return std::nullopt;
    }
    return nr3{from, *normalized};
}


}

