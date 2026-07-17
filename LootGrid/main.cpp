#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>
#include <cstdlib>
#include <ctime>
#include <map>
#include <unordered_map>
#include <utility> // std::pair
#include <vector>

const int CELL_SIZE = 50;
const int GRID_COLS = 16;
const int GRID_ROWS = 12;

const int WINDOW_WIDTH = GRID_COLS * CELL_SIZE;	 // 800
const int WINDOW_HEIGHT = GRID_ROWS * CELL_SIZE;	 // 600

const int ITEM_COUNT = 20; // Number of items to spawn

enum class ItemType {
	Coin,
	Gem,
	Key,
	Potion,
	Heart
};

//****************************************
// HELPERS
//****************************************
const char* itemName(ItemType t) 
{
	switch (t)
	{	
		case ItemType::Coin:
			return "Coin";
		case ItemType::Gem:
			return "Gem";
		case ItemType::Key:
			return "Key";
		case ItemType::Potion:
			return "Potion";
		case ItemType::Heart:
			return "Heart";
		default:
			return "Unknown";
	}
}

// Cell is a type alias for a pair of integers representing a grid cell (row, col)
using Cell = std::pair<int, int>; // (row, col) 

ItemType randomItem() 
{
	switch (rand() % 5)
	{
		case 0:
			return ItemType::Coin;
		case 1:
			return ItemType::Gem;
		case 2:
			return ItemType::Key;
		case 3:
			return ItemType::Potion;
		default:
			return ItemType::Heart;
	}
}

void seedWorld(std::map<Cell, ItemType>& world, const Cell& playerCell) 
{
	world.clear();
	int placed = 0;
	while (placed < ITEM_COUNT)
	{
		Cell c{ rand() % GRID_COLS, rand() % GRID_ROWS };
		if(c == playerCell) continue;
		if (world.find(c) != world.end()) continue; // already occupied
		world[c] = randomItem();
		++placed;
	}
}

void resetGame(Cell& player, std::map<ItemType, int>& inventory, std::map<Cell, ItemType>& world) 
{
	player = { GRID_COLS / 2, GRID_ROWS / 2 }; // Reset player position to center
	inventory.clear(); // Clear the player's inventory
	seedWorld(world, player); // Re-seed the world with items
}

//****************************************
// GAME LOOP
//****************************************
int main(int argc, char* argv[])
{
	srand((unsigned)time(nullptr)); // Seed random number generator

	// Initialize SDL
	if (!SDL_Init(SDL_INIT_VIDEO))
	{
		SDL_Log("Failed to initialize SDL: %s", SDL_GetError());
		return 1;
	}
	SDL_Window* window = SDL_CreateWindow(
		"Loot Grid", 
		WINDOW_WIDTH, WINDOW_HEIGHT, 
		0 // flags: 0 means a plain default window
	);
	if (!window)
	{
		SDL_Log("Failed to create window: %s", SDL_GetError());
		SDL_Quit();
		return 1;
	}
	SDL_Renderer* renderer = SDL_CreateRenderer(window, nullptr);
	if (!renderer)
	{
		SDL_Log("Failed to create renderer: %s", SDL_GetError());
		SDL_DestroyWindow(window);
		SDL_Quit();
		return 1;
	}

	std::unordered_map<ItemType, SDL_Color> itemColors = {
		{ ItemType::Coin, {230, 200, 50, 255} },  // Gold
		{ ItemType::Gem, {80, 220, 220, 255} },	  // Cyan
		{ ItemType::Key, {220, 220, 220, 255} },  // Silver
		{ ItemType::Potion, {180, 80, 220, 255} },// Purple
		{ ItemType::Heart, {230, 70, 90, 255} }   // Red
	};

	std::map<Cell, ItemType> world;
	std::map<ItemType, int> inventory;
	Cell player;

	resetGame(player, inventory, world);

	Uint64 lastTime = SDL_GetTicks(); // get the current time in milliseconds

	bool running = true;
	SDL_Event event;

	while (running)
	{
		// -- Events --
		while (SDL_PollEvent(&event))
		{
			if (event.type == SDL_EVENT_QUIT)
			{
				running = false;
			}

			if (event.type == SDL_EVENT_KEY_DOWN)
			{
				if (event.key.key == SDLK_ESCAPE)
				{
					running = false;
				}				

				Cell next = player;
				switch (event.key.scancode)
				{
				case SDL_SCANCODE_W: // Up
					next.second -= 1;
					break;
				case SDL_SCANCODE_S: // Down
					next.second += 1;
					break;
				case SDL_SCANCODE_A: // Left
					next.first -= 1;
					break;
				case SDL_SCANCODE_D: // Right
					next.first += 1;
					break;
				case SDL_SCANCODE_R: // Reset
					SDL_Log("--- New Game ---");
					resetGame(player, inventory, world);
					break;
				case SDL_SCANCODE_TAB:
					SDL_Log("--- Inventory ---");
					if (inventory.empty())
					{
						SDL_Log("(nothing yet)");
					}
					else
					{
						for (const auto& [type, count] : inventory)
						{
							SDL_Log("%-7s x %d", itemName(type), count);
						}
					}
					SDL_Log("Items remaining in world: %d", (int)world.size());
					break;
				default:
					break;
				}

				// Clamp the candidate move to the grid boundaries
				if (next.first < 0) next.first = 0;
				if (next.first >= GRID_COLS) next.first = GRID_COLS - 1;
				if (next.second < 0) next.second = 0;
				if (next.second >= GRID_ROWS) next.second = GRID_ROWS - 1;

				player = next;

				auto it = world.find(player);
				if (it != world.end())
				{
					ItemType picked = it->second;
					inventory[picked]++;
					world.erase(it);
					SDL_Log("Picked up a %s (have %d)", itemName(picked), inventory[picked]);

					if (world.empty())
					{
						SDL_Log("All loot collected! Press R for a new world.");
					}
				}
			}
		}

		// -- Delta time --
		Uint64 now = SDL_GetTicks();
		float deltaTime = (now - lastTime) / 1000.0f; // seconds
		lastTime = now;		

		// Clear the screen
		SDL_SetRenderDrawColor(renderer, 25, 25, 30, 255); // dark background
		SDL_RenderClear(renderer);

		// Draw the square in orange
		SDL_SetRenderDrawColor(renderer, 45, 45, 55, 255); // dark gray for grid background

		// Draw the vertical grid lines
		for (int c = 0; c <= GRID_COLS; ++c)
		{
			SDL_RenderLine(renderer, (float)(c * CELL_SIZE), 0.0f, (float)(c * CELL_SIZE), (float)WINDOW_HEIGHT);
		}
		// Draw the horizontal grid lines
		for (int r = 0; r <= GRID_ROWS; ++r)
		{
			SDL_RenderLine(renderer, 0.0f, (float)(r * CELL_SIZE), (float)WINDOW_WIDTH, (float)(r * CELL_SIZE));
		}

		// Draw every item in the world
		for (const auto& [cell, type] : world)
		{
			SDL_Color col = itemColors[type];
			SDL_SetRenderDrawColor(renderer, col.r, col.g, col.b, col.a);
			SDL_FRect rect = { 
				(float)(cell.first * CELL_SIZE + 12), 
				(float)(cell.second * CELL_SIZE + 12), 
				(float)CELL_SIZE - 24, 
				(float)CELL_SIZE - 24
			};
			SDL_RenderFillRect(renderer, &rect);
		}

		// Draw the player square
		SDL_SetRenderDrawColor(renderer, 80, 220, 100, 255); // green
		SDL_FRect playerRect = {
			(float)(player.first * CELL_SIZE + 6),
			(float)(player.second * CELL_SIZE + 6),
			(float)CELL_SIZE - 12,
			(float)CELL_SIZE - 12
		};
		SDL_RenderFillRect(renderer, &playerRect);

		// Present the rendered frame
		SDL_RenderPresent(renderer);
	}

	SDL_DestroyRenderer(renderer);
	SDL_DestroyWindow(window);
	SDL_Quit();

	return 0;
}