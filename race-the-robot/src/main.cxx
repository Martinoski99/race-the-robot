

#ifdef _WIN32
#include <SDL.h>

#define not !

#else

#include <SDL2/SDL.h>

#endif

#include <iostream>
#include <vector>

#include "vec2.h" // inlcude the position vector 
#include "grid.h"
#include <fstream> // read from txt file 
#include <string> 
#include <stdexcept> // for exceptions
#include "greedy_planner.h" // greedy planner virtual
#include "bfs_planner.h" // bfs path planner virtual

int const WIDTH = 800;
int const HEIGHT = 600;
int const block_size = 50; // size of one block

struct global_t {
	SDL_Window * window = NULL;
	SDL_Renderer * renderer = NULL;
};

global_t g; // global variable - static


Vec2<int> player_pos; // measured as blocks, not pixels, initial start block
Vec2<int> goal_pos; // end goal position
Vec2<int> start_pos; // start position
Grid<int> map(16, 12, 0); // create grid from grid.h class

Vec2<int> robot_pos; // initial roboto position

Uint32 robot_step_ms = 200; // delay in robot, set by level
Uint32 last_robot_step = 0; 

Planner * planner = NULL; // pointer on planner
int winner = 0; // 0 = race running, 1 = player won, 2 = robot won



// rendering 
void do_render() {
	SDL_SetRenderDrawColor(g.renderer, 255u, 255u, 255u, SDL_ALPHA_OPAQUE);
	SDL_RenderClear(g.renderer);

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
	// face of player, position relative to player block
	SDL_SetRenderDrawColor(g.renderer, 255u, 255u, 255u, SDL_ALPHA_OPAQUE);
	SDL_Rect player_left_eye = {player_pos.x * block_size + 12, player_pos.y * block_size + 14, 8, 8};
	SDL_Rect player_right_eye = {player_pos.x * block_size + 30, player_pos.y * block_size + 14, 8, 8};
	SDL_Rect mouth = {player_pos.x * block_size + 15, player_pos.y * block_size + 34, 20, 4};
	SDL_RenderFillRect(g.renderer, &player_left_eye);
	SDL_RenderFillRect(g.renderer, &player_right_eye);
	SDL_RenderFillRect(g.renderer, &mouth);

	// grey box - robot, lower than block so antenna sticks out on top
	SDL_SetRenderDrawColor(g.renderer, 130u, 130u, 140u, SDL_ALPHA_OPAQUE);
	SDL_Rect robot = {robot_pos.x * block_size, robot_pos.y * block_size + 10, block_size, block_size - 10};
	SDL_RenderFillRect(g.renderer, &robot); // render object
	// frame around eyes and antenna
	SDL_SetRenderDrawColor(g.renderer, 0u, 0u, 0u, SDL_ALPHA_OPAQUE);
	SDL_Rect head = {robot_pos.x * block_size + 9, robot_pos.y * block_size + 20, 32, 14};
	SDL_Rect antenna = {robot_pos.x * block_size + 23, robot_pos.y * block_size + 3, 4, 7};
	SDL_RenderDrawRect(g.renderer, &head);
	SDL_RenderFillRect(g.renderer, &antenna);
	// red light on antenna
	SDL_SetRenderDrawColor(g.renderer, 255u, 0u, 0u, SDL_ALPHA_OPAQUE);
	SDL_Rect light = {robot_pos.x * block_size + 20, robot_pos.y * block_size, 10, 5};
	SDL_RenderFillRect(g.renderer, &light);
	// eyes of robot
	SDL_SetRenderDrawColor(g.renderer, 255u, 255u, 255u, SDL_ALPHA_OPAQUE);
	SDL_Rect robot_left_eye = {robot_pos.x * block_size + 12, robot_pos.y * block_size + 23, 8, 8};
	SDL_Rect robot_right_eye = {robot_pos.x * block_size + 30, robot_pos.y * block_size + 23, 8, 8};
	SDL_RenderFillRect(g.renderer, &robot_left_eye);
	SDL_RenderFillRect(g.renderer, &robot_right_eye);



	SDL_RenderPresent(g.renderer);
}

void do_update() { // do update each interval

	if (winner != 0){ // race is over, nothing moves
		return;
	}

	if (player_pos.x == goal_pos.x && player_pos.y == goal_pos.y){
		winner = 1;
		std::cout << "You win!" << std::endl;
		SDL_SetWindowTitle(g.window, "You win! Press 1 (easy) or 2 (hard) for a new race");	
		return;
	}

	Uint32 now = SDL_GetTicks();
	if (now - last_robot_step >= robot_step_ms){
		last_robot_step = now;

		Vec2<int> robot_target = robot_pos; // copy of current robot position
		//robot_target.x = robot_target.x + 1;
		robot_pos = planner -> next_step(map, robot_pos, goal_pos); // go to address
	
	if (robot_pos.x == goal_pos.x && robot_pos.y == goal_pos.y){
			winner = 2;
			std::cout << "Robot wins!" << std::endl;
			SDL_SetWindowTitle(g.window, "Robot wins! Press 1 (easy) or 2 (hard) for a new race");
		}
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

void start_level(int level){ // reset everything for a new race
		player_pos = start_pos;
		robot_pos = start_pos;
		winner = 0;
		last_robot_step = SDL_GetTicks();

		delete planner; // free old planner before creating a new one
		if (level == 1){
				planner = new GreedyPlanner(map.get_width(), map.get_height()); // easy: dumb but fast
				robot_step_ms = 100;
		}
		else {
				planner = new BFSPlanner(); // hard: shortest path but slower
				robot_step_ms = 200;
		}
		SDL_SetWindowTitle(g.window, "Robo Race");
}

int main(int argc, char ** argv)
{
	int level = 1; // default level
	std::cout << "Choose level: 1 = easy (greedy robot), 2 = hard (bfs robot)" << std::endl;
	std::cin >> level; // input which level
	if (level != 2){ // wrong input -> easy level
		level = 1;
	}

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

	// grid definition old
	// map.set_cell_value(11, 5, 1);
	// for (int x = 0; x < map.get_width(); x = x + 1){ // create walls
	// 	map.set_cell_value(x, 0, 1);
	// 	map.set_cell_value(x, map.get_height() - 1, 1);
	// }
	// for (int y = 0; y < map.get_height(); y = y + 1){ // create walls
	// 	map.set_cell_value(0, y, 1);
	// 	map.set_cell_value(map.get_width() - 1, y, 1);
	// }

	// load map
	try {
		load_map("maps/level1.txt");
	}
	catch (std::runtime_error & e){
		std::cout << "Error: " << e.what() << std::endl;
		return 1; 
	}

	//planner = new GreedyPlanner(map.get_width(), map.get_height()); //  create planner with address
	//planner = new BFSPlanner(); // create planner with address
	start_level(level);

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
				if (winner != 0 && event.key.keysym.sym == SDLK_1){ // select 1 for level 1
					start_level(1);
				}
				if (winner != 0 && event.key.keysym.sym == SDLK_2){ // select 2 for level 2
					start_level(2);
				}

				Vec2<int> target = player_pos; // used to check if movement is allowed

				if (event.key.keysym.sym == SDLK_RIGHT){
					//std::cout << "right" << std::endl;
					target.x = target.x + 1; 
				}
				if (event.key.keysym.sym == SDLK_LEFT){
					//std::cout << "left" << std::endl;
					target.x = target.x - 1; 
				}
				if (event.key.keysym.sym == SDLK_UP){
					//std::cout << "up" << std::endl;
					target.y = target.y - 1; 
				}
				if (event.key.keysym.sym == SDLK_DOWN){
					//std::cout << "down" << std::endl;
					target.y = target.y + 1; 
				}
				if (winner == 0 && map.is_inside(target.x, target.y) && map.get_cell_value(target.x, target.y) != 1){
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

