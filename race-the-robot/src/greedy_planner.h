#pragma once

#include "planner.h"
#include <cstdlib> // to calculate abs value

class GreedyPlanner : public Planner {

private: 
    Grid<int> visits; // used to check how often the robot was already at a field

public:
    GreedyPlanner(int w, int h) : visits(w, h, 0) {}

    int distance(Vec2<int> a, Vec2<int> b){ // used to calculate distance to goal
        return (std::abs(a.x - b.x) + std::abs(a.y - b.y)); // manhattan distance
    }

    Vec2<int> next_step(Grid<int> & map, Vec2<int> current, Vec2<int> goal) // next cell for robot
    {
        
        if (current.x == goal.x && current.y == goal.y){  
            return current; 
        }

        int old_count = visits.get_cell_value(current.x, current.y); // current count value
        visits.set_cell_value(current.x, current.y, old_count+1); // increase count for each block  


        Vec2<int> best = current; // stay only if every neighbor is a wall
        int best_distance = 1000000;
        int best_visits = 1000000; 

        int dx[4] = { 1, -1, 0,  0 }; // x options around position
        int dy[4] = { 0,  0, 1, -1 }; // y options around position

        for (int i = 0; i < 4; i = i + 1){
            Vec2<int> neighbor(current.x + dx[i], current.y + dy[i]);
            if (map.is_inside(neighbor.x, neighbor.y) && map.get_cell_value(neighbor.x, neighbor.y) != 1){ // movement constraint
				int d = distance(neighbor, goal);
                int v = visits.get_cell_value(neighbor.x, neighbor.y);
                if (v < best_visits || (v == best_visits && d < best_distance)){ // prefer fewer visits, then shorter distance
                    best = neighbor;
                    best_distance = d;
                    best_visits = v; 
                }
    		}
        }

        return best;
    }
};