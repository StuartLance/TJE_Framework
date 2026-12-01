/*  World (singleton): the level loaded from a text grid, its entities (scene graph under root),
	collisions, perception helpers for the AI and the run progress.
*/
#pragma once

#include <vector>
#include <string>
#include "entity_mesh.h"
#include "navgrid.h"

class Camera;
class Shader;
class Texture;
class Player;
class Guard;

#define CELL_SIZE 2.0f
#define WALL_HEIGHT 2.6f

//gameplay tuning read from data/config.txt
struct GameConfig
{
	int lives = 3;
	int pebbles_per_level = 3;
	float player_speed = 3.6f;
	float sprint_speed = 6.5f;
	float stamina_max = 2.0f;
	float stamina_regen = 0.6f;
	float guard_speed = 2.0f;
	float guard_chase_speed = 4.6f;
	float view_range = 9.0f;
	float view_angle = 38.0f; //half angle in degrees
	float noise_radius = 7.0f;
	float pebble_noise_radius = 9.0f;

	bool load(const char* filename);
};

struct Door
{
	Cell cell;
	bool open = false;
	float open_amount = 0.0f; //0 closed .. 1 fully sunk in the floor
	EntityMesh* entity = nullptr;
};

struct KeyItem
{
	Vector3 position;
	bool taken = false;
	EntityMesh* entity = nullptr;
};

struct Pebble
{
	bool active = false;
	Vector3 position;
	Vector3 velocity;
};

class World
{
public:
	static World* instance;

	GameConfig config;
	std::vector<std::string> levels;

	//shared resources
	Shader* lit_shader = nullptr;
	Shader* flat_shader = nullptr;
	Shader* sky_shader = nullptr;
	Shader* cone_shader = nullptr;
	Texture* sky_texture = nullptr;

	//level
	int width = 0;
	int height = 0;
	std::vector<char> cells;
	Entity root;
	EntityMesh* walls = nullptr;
	EntityMesh* floor = nullptr;
	EntityMesh* exit_pad = nullptr;
	Player* player = nullptr;
	std::vector<Guard*> guards;
	std::vector<Door> doors;
	std::vector<KeyItem> keys_on_map;
	Pebble pebble;
	NavGrid nav;
	Cell spawn;
	Cell exit_cell;

	//progress
	int level_index = 0;
	int lives = 0;
	int keys = 0;
	int pebbles = 0;
	int times_caught = 0;
	float total_time = 0.0f;
	bool god_mode = false;
	bool player_caught = false;
	bool level_completed = false;
	bool background_mode = false; //guards ignore the player while behind the menus

	World();

	void newGame();
	bool loadLevel(int index);
	bool isLastLevel() const { return level_index >= (int)levels.size() - 1; }
	void respawn();

	void update(float dt);
	void updateBackground(float dt);
	void render(Camera* camera);
	void renderMinimap(int x, int y, int size);
	void setupShader(Shader* shader, Camera* camera);

	//map queries
	char getCell(int x, int y) const;
	bool isBlocked(int x, int y) const; //wall or closed door
	Vector3 cellCenter(Cell c) const;
	Cell worldToCell(Vector3 p) const;

	//collisions
	void resolveCollisions(Vector3& position, float radius);
	bool rayHitsWalls(Vector3 origin, Vector3 dir, float max_dist, Vector3& hit);
	bool hasLineOfSight(Vector3 from, Vector3 to);

	//gameplay
	bool guardCanSee(const Guard& guard);
	void makeNoise(Vector3 position, float radius);
	void throwPebble(Vector3 direction);
	void tryOpenDoorsNear(Vector3 position);

private:
	void clearLevel();
	void buildWalls();
	void rebuildNavigation();
	void updatePebble(float dt);
	void renderSky(Camera* camera);
	void renderVisionCones(Camera* camera);
};
