#pragma once

#include "planner.h"
#include <queue> // queue for BFS

class BFSPlanner : public Planner {
public:

    Vec2<int> next_step(Grid<int> & map, Vec2<int> current, Vec2<int> goal) // next cell for robot
    {
        if (current.x == goal.x && current.y == goal.y){
            return current;
        }

        Grid<bool> visited(map.get_width(), map.get_height(), false); // cells already found
        Grid<Vec2<int>> parent(map.get_width(), map.get_height(), Vec2<int>(-1, -1)); // cell we came from

        std::queue<Vec2<int>> todo; // cells we still have to check
        todo.push(current);
        visited.set_cell_value(current.x, current.y, true);

        int dx[4] = { 1, -1, 0,  0 }; // x options around position
        int dy[4] = { 0,  0, 1, -1 }; // y options around position

        bool found = false;
        while (!todo.empty()){
            Vec2<int> cell = todo.front();
            todo.pop();

            if (cell.x == goal.x && cell.y == goal.y){
                found = true;
                break;
            }

            for (int i = 0; i < 4; i = i + 1){
                Vec2<int> neighbor(cell.x + dx[i], cell.y + dy[i]);
                if (map.is_inside(neighbor.x, neighbor.y) && map.get_cell_value(neighbor.x, neighbor.y) != 1 && !visited.get_cell_value(neighbor.x, neighbor.y)){
                    visited.set_cell_value(neighbor.x, neighbor.y, true);
                    parent.set_cell_value(neighbor.x, neighbor.y, cell);
                    todo.push(neighbor);
                }
            }
        }

        if (!found){
            return current; // no way to goal, stay
        }

        // go back from goal until the cell right next to current
        Vec2<int> step = goal;
        Vec2<int> before = parent.get_cell_value(step.x, step.y);
        while (before.x != current.x || before.y != current.y){
            step = before;
            before = parent.get_cell_value(step.x, step.y);
        }
        return step;
    }
};