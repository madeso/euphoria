#pragma once

#include "eu/base/vec3.h"


namespace eu
{
    struct Aabb
    {
        v3 min;
        v3 max;

        Aabb(const v3& amin, const v3& amax);
        [[nodiscard]] static Aabb create_empty();

        void extend(const v3& vec);
        void extend(const Aabb& aabb);
        void offset(const v3& vec);

        [[nodiscard]] v3 wrap(const v3& vec) const;
        [[nodiscard]] Aabb offset_copy(const v3& vec) const;

        [[nodiscard]] v3 get_size() const;
        [[nodiscard]] bool is_valid() const;
        [[nodiscard]] v3 get_offset() const;


        [[nodiscard]] std::vector<v3> calc_all_corners() const;
    };

    std::string to_string(const Aabb& a);
}

ADD_DEFAULT_FORMATTER(eu::Aabb, std::string, eu::to_string);
