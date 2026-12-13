

#ifdef _WIN32
#include <SDL.h>

#define not !

#else

#include <SDL2/SDL.h>

#endif

#include "it_s_work.h"

#include <iostream>
#include <random>
#include <vector>
#include <cmath>

#include "vec2.h" // inlcude the position vector 
#include "grid.h"
#include <fstream> // read from txt file 
#include <string> 
#include <stdexcept> // for exceptions
#include "greedy_planner.h" // greedy planner virtual

int const WIDTH = 800;
int const HEIGHT = 600;
float const PI = 3.1415927; // TODO: better PI
int const block_size = 50; // size of one block

struct global_t {
	SDL_Window * window = NULL;
	SDL_Renderer * renderer = NULL;

	// random
	std::random_device rd;
	std::default_random_engine eng;
	std::uniform_real_distribution<float> rand;

};

global_t g; // global variable - static 

Vec2<int> player_pos(1, 10); // measured as blocks, not pixels, initial start block
Vec2<int> goal_pos(6, 15); // end goal position
Vec2<int> start_pos(1,10); // start position
Grid<int> map(16, 12, 0); // create grid from grid.h class

Vec2<int> robot_pos(1,10); // initial roboto position

int const ROBOT_STEP_MS = 300;
Uint32 last_robot_step = 0; 

Planner * planner = NULL; // pointer on planner


// rendering 
void do_render() {
	SDL_SetRenderDrawColor(g.renderer, 255u, 255u, 255u, SDL_ALPHA_OPAQUE);
	SDL_RenderClear(g.renderer);

	// paint_it_s_work(0, 0, 20); // ox, oy, scale, print "work"

	// render map 
	for (int y = 0; y < map.get_height(); y = y + 1){ // used variable get_height instead of fixed grid value 12 in case it changes
		for (int x = 0; x < map.get_width(); x = x + 1){ // variable instead of value 16 of grid
			if (map.get_cell_value(x, y) == 1) {
				SDL_SetRenderDrawColor(g.renderer, 0u, 0u, 0u, SDL_ALPHA_OPAQUE);
				SDL_Rect wall = {x * block_size, y * block_size, block_size, block_size}; // create 50x50 pixels, in render we think in pixels and not blocks thus multiplication
				SDL_RenderFillRect(g.renderer, &wall); // render object
			}
		}
	}

	// Goal Position 
	SDL_SetRenderDrawColor(g.renderer, 0u, 255u, 0u, SDL_ALPHA_OPAQUE);
	SDL_Rect goal = {goal_pos.x * block_size, goal_pos.y * block_size, block_size, block_size}; // create 50x50 pixels, in render we think in pixels and not blocks thus multiplication
	SDL_RenderFillRect(g.renderer, &goal); // render object

	// Start Position 
	SDL_SetRenderDrawColor(g.renderer, 255u, 0u, 0u, SDL_ALPHA_OPAQUE);
	SDL_Rect start = {start_pos.x * block_size, start_pos.y * block_size, block_size, block_size}; // create 50x50 pixels, in render we think in pixels and not blocks thus multiplication
	SDL_RenderFillRect(g.renderer, &start); // render object

	// blue box - player
	SDL_SetRenderDrawColor(g.renderer, 0u, 0u, 255u, SDL_ALPHA_OPAQUE);
	SDL_Rect r = {player_pos.x * block_size, player_pos.y * block_size, block_size, block_size}; // create 50x50 pixels, in render we think in pixels and not blocks thus multiplication
	SDL_RenderFillRect(g.renderer, &r); // render object

	// orange box - robot
	SDL_SetRenderDrawColor(g.renderer, 200u, 100u, 0u, SDL_ALPHA_OPAQUE);
	SDL_Rect robot = {robot_pos.x * block_size, robot_pos.y * block_size, block_size, block_size}; // create 50x50 pixels, in render we think in pixels and not blocks thus multiplication
	SDL_RenderFillRect(g.renderer, &robot); // render object



	SDL_RenderPresent(g.renderer);
}

void do_update() { // do update each interval
	Uint32 now = SDL_GetTicks();
	if (now - last_robot_step >= ROBOT_STEP_MS){
		last_robot_step = now;

		Vec2<int> robot_target = robot_pos; // copy of current robot position
		//robot_target.x = robot_target.x + 1;

		if (map.is_inside(robot_target.x, robot_target.y) && map.get_cell_value(robot_target.x, robot_target.y) != 1){ // movement constraint also for robot
				robot_pos = robot_target; // move there if constrainst fulfilled
		}

		robot_pos = planner -> next_step(map, robot_pos, goal_pos); // go to address
	

	}
}

void load_map(std::string filename){ // function for the map, load from file
	std::ifstream file (filename);

	if (file.is_open() == false){
		throw std::runtime_error("Could not open map file: " + filename);
		//std::cout << "File not open" << std::endl;
		//return;
	}
	std::string line; // line variable

	bool found_start = false; // in case start is not given
	bool found_goal = false;

	int y = 0; 
	while (std::getline(file, line)){
		if (y == map.get_height()){ // in case input has wrong height
			throw std::runtime_error("Too many lines");
		}
		if (line.size() != map.get_width()){ // in case input has wrong length
			throw std::runtime_error("Line has wrong length");
		}

		for (int x = 0; x < map.get_width(); x = x + 1){
			if (line[x] == '#'){
				map.set_cell_value(x,y,1);
			}
			else{
				map.set_cell_value(x,y,0);
			}
			if (line[x] == 'S'){
				found_start = true;
				player_pos.x = x;
				player_pos.y = y;
				start_pos.x = x;
				start_pos.y = y; 
				robot_pos.x = x; // added initial robot position also at S
				robot_pos.y = y;
			}
			if (line[x] == 'G'){
				found_goal = true;
				goal_pos.x = x;
				goal_pos.y = y;
			}
		}
		y = y+1;
		std::cout << line << std::endl;
	}
	if (y != map.get_height()){
		throw std::runtime_error("The height of the input map does not correspond to grid");
	}
	if (found_start != true){
		throw std::runtime_error("Start not available in .txt map");
	}
	if (found_goal != true){
		throw std::runtime_error("Goal not available in .txt map");
	}
}





int main(int argc, char ** argv)
{


	int status;

	if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_AUDIO | SDL_INIT_EVENTS | SDL_INIT_TIMER) != 0) {
		return 1;
	}

	g.window = SDL_CreateWindow("Robo Race",
			SDL_WINDOWPOS_UNDEFINED, SDL_WINDOWPOS_UNDEFINED,
			WIDTH, HEIGHT, SDL_WINDOW_SHOWN);
	if (not g.window) {
		return 1;
	}

	// get the default renderer
	g.renderer = SDL_CreateRenderer(g.window, -1, 0);
	if (not g.renderer) {
		return 1;
	}

	// grid definition
	map.set_cell_value(11, 5, 1);
	for (int x = 0; x < map.get_width(); x = x + 1){ // create walls
		map.set_cell_value(x, 0, 1);
		map.set_cell_value(x, map.get_height() - 1, 1);
	}
	for (int y = 0; y < map.get_height(); y = y + 1){ // create walls
		map.set_cell_value(0, y, 1);
		map.set_cell_value(map.get_width() - 1, y, 1);
	}
	// load map
	try {
		load_map("maps/level1.txt");
	}
	catch (std::runtime_error & e){
		std::cout << "Error: " << e.what() << std::endl;
		return 1; 
	}

	planner = new GreedyPlanner(); //  create planner with address

	// game loop
	bool end = false;
	while (not end) {
		SDL_Event event;
		if (SDL_WaitEventTimeout(&event, 20)) {
			switch (event.type) {
			case SDL_WINDOWEVENT:
				switch (event.window.event) {
					case SDL_WINDOWEVENT_CLOSE:
						end = true;
						break;
					case SDL_WINDOWEVENT_SIZE_CHANGED:
						// Should never happen
						break;
					default:
						break;
				}
				break;
			case SDL_KEYDOWN: {
				if (event.key.keysym.sym == SDLK_ESCAPE) {
					end = true;
				}
				Vec2<int> target = player_pos; // used to check if movement is allowed

				if (event.key.keysym.sym == SDLK_RIGHT){
					std::cout << "right" << std::endl;
					target.x = target.x + 1; 
				}
				if (event.key.keysym.sym == SDLK_LEFT){
					std::cout << "left" << std::endl;
					target.x = target.x - 1; 
				}
				if (event.key.keysym.sym == SDLK_UP){
					std::cout << "up" << std::endl;
					target.y = target.y - 1; 
				}
				if (event.key.keysym.sym == SDLK_DOWN){
					std::cout << "down" << std::endl;
					target.y = target.y + 1; 
				}
				if (map.is_inside(target.x, target.y) && map.get_cell_value(target.x, target.y) != 1){
					player_pos = target; // move there if constrainst fulfilled
				}
				break;
				}
			
			case SDL_KEYUP:
				break;
			}

		} else {
			// Got time out or error
			char const * e = SDL_GetError();
			if (e != NULL) {
				if (strlen(e) != 0) {
					// Got error
					return 1;
				}
			}

			do_update();
			do_render();
		}
	}
	
	delete planner; 
	SDL_DestroyRenderer(g.renderer);
	SDL_DestroyWindow(g.window);
	SDL_CloseAudio();
	SDL_Quit();
	return 0;
}

