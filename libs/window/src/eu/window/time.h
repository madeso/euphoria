#pragma once

namespace eu::window
{

struct Time
{
    u64 now;
    u64 last;
    
    Time();
    float calculate();
};


}
