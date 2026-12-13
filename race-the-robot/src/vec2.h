#pragma once

template<typename T>
struct Vec2 { // struct for position - is public
    T x;
    T y; 

    Vec2(){
        x = 0;
        y = 0; 
    }
    Vec2(T a, T b){ // could also just combine both constructors with (T a = 0, T b = 0)
        x = a;
        y = b;
    }
};
