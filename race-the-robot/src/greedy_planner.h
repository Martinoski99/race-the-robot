#pragma once

#include "planner.h"
#include <cstdlib> // to calculate abs value

class GreedyPlanner : public Planner {
public:

    int distance(Vec2<int> a, Vec2<int> b){ // used to calculate distance to goal
        return (std::abs(a.x - b.x) + std::abs(a.y - b.y)); // manhattan distance
    }

    Vec2<int> next_step(Grid<int> & map, Vec2<int> current, Vec2<int> goal) // next cell for robot
    {
        Vec2<int> best = current; // stay if no neighbor is closer
        int best_distance = distance(current, goal);

        int dx[4] = { 1, -1, 0,  0 }; // x options around position
        int dy[4] = { 0,  0, 1, -1 }; // y options around position

        for (int i = 0; i < 4; i = i + 1){
            Vec2<int> neighbor(current.x + dx[i], current.y + dy[i]);
            if (map.is_inside(neighbor.x, neighbor.y) && map.get_cell_value(neighbor.x, neighbor.y) != 1){ // movement constraint
				int d = distance(neighbor, goal);
                if (d < best_distance){
                    best = neighbor;
                    best_distance = d;
                }
    		}
        }

        return best;
    }
};