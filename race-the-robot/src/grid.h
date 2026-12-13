#pragma once

#include <vector> // dynamic list on heap

template<typename T> // T for type of block/cell
class Grid{
private: // actually not needed cause class anyway private
    int width; // width 
    int height; // height
    std::vector<T> block_list; // flexible len vector of the cells 

public:
    Grid (int w, int h, T start_value){ // constructor - start value for each block/cell
        width = w;
        height = h;
        block_list.resize(width * height, start_value);
    }
    int get_width(){ // get acces on value in private class from outside
        return width;
    }
    int get_height(){
        return height;
    }
    T get_cell_value(int x, int y){
        return block_list[y * width + x]; // get to position value in vector according to grid position
    }
    void set_cell_value (int x, int y, T value){ // set a specific value for the cell
        block_list[y * width + x] = value;
    }

    bool is_inside(int x, int y){ // define allowed range of movement
        return x >= 0 && x < width && y >= 0 && y < height; 
    }
};
