#pragma once

#include "eu/base/vec3.h"
#include "eu/base/mat4.h"

namespace eu
{
    /// normalized ray in 3d
    struct nr3
    {
        v3 from;
        n3 dir;

        nr3(const v3& from, const n3& dir);

        [[nodiscard]] static std::optional<nr3> From_To(const v3& from, const v3& to);
        [[nodiscard]] static nr3 From_Direction(const n3& dir);

        [[nodiscard]] v3 get_point(float at) const;
        [[nodiscard]] nr3 get_transform(const m4& m) const;
    };

    /// ray in 3d
    struct r3
    {
        v3 from;
        v3 dir;

        r3(const v3& from, const v3& dir);

        [[nodiscard]] static r3 From_To(const v3& from, const v3& to);
        [[nodiscard]] static r3 From_Direction(const v3& dir);

        [[nodiscard]] v3 get_point(float at) const;
        [[nodiscard]] std::optional<nr3> get_normalized() const;
    };

}
