#pragma once

#include "grid.h"
#include "vec2.h"

class Planner {
public: // make public
    virtual ~Planner() {}
    // take current map using &, and current robot position
    virtual Vec2<int> next_step(Grid<int> & map, Vec2<int> current, Vec2<int> goal) = 0;
};



