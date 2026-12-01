#include "world.h"
#include "character.h"
#include "game.h"
#include "graphics/mesh.h"
#include "graphics/shader.h"
#include "graphics/texture.h"
#include "framework/camera.h"
#include "framework/audio.h"
#include <fstream>
#include <sstream>
#include <algorithm>
#include <cmath>

World* World::instance = nullptr;

bool GameConfig::load(const char* filename)
{
	std::ifstream file(filename);
	if (!file.is_open())
	{
		std::cerr << "Could not open config: " << filename << ", using defaults" << std::endl;
		return false;
	}

	std::string line;
	while (std::getline(file, line))
	{
		if (line.empty() || line[0] == '#')
			continue;
		std::istringstream ss(line);
		std::string key;
		float value;
		if (!(ss >> key >> value))
			continue;

		if (key == "lives") lives = (int)value;
		else if (key == "pebbles_per_level") pebbles_per_level = (int)value;
		else if (key == "player_speed") player_speed = value;
		else if (key == "sprint_speed") sprint_speed = value;
		else if (key == "stamina_max") stamina_max = value;
		else if (key == "stamina_regen") stamina_regen = value;
		else if (key == "guard_speed") guard_speed = value;
		else if (key == "guard_chase_speed") guard_chase_speed = value;
		else if (key == "view_range") view_range = value;
		else if (key == "view_angle") view_angle = value;
		else if (key == "noise_radius") noise_radius = value;
		else if (key == "pebble_noise_radius") pebble_noise_radius = value;
	}
	return true;
}

static void deleteTree(Entity* e)
{
	for (Entity* child : e->children)
		deleteTree(child);
	delete e;
}

World::World()
{
	instance = this;
	config.load("data/config.txt");

	std::ifstream file("data/levels/levels.txt");
	std::string line;
	while (std::getline(file, line))
	{
		if (!line.empty() && line.back() == '\r')
			line.pop_back();
		if (!line.empty())
			levels.push_back("data/levels/" + line);
	}

	lit_shader = Shader::Get("data/shaders/basic.vs", "data/shaders/lit.fs");
	flat_shader = Shader::Get("data/shaders/basic.vs", "data/shaders/flat.fs");
	sky_shader = Shader::Get("data/shaders/basic.vs", "data/shaders/sky.fs");
	cone_shader = Shader::Get("data/shaders/basic.vs", "data/shaders/cone.fs");

	sky_texture = new Texture();
	sky_texture->loadCubemap("night_sky", {
		"data/textures/sky/px.png", "data/textures/sky/nx.png",
		"data/textures/sky/ny.png", "data/textures/sky/py.png",
		"data/textures/sky/pz.png", "data/textures/sky/nz.png" });
}

// ---------- level management ----------

void World::clearLevel()
{
	for (Entity* child : root.children)
		deleteTree(child);
	root.children.clear();
	guards.clear();
	doors.clear();
	keys_on_map.clear();
	player = nullptr;
	walls = floor = exit_pad = nullptr;
}

void World::newGame()
{
	lives = config.lives;
	times_caught = 0;
	total_time = 0.0f;
	loadLevel(0);
}

bool World::loadLevel(int index)
{
	if (index < 0 || index >= (int)levels.size())
		return false;

	std::ifstream file(levels[index]);
	if (!file.is_open())
	{
		std::cerr << "Could not open level: " << levels[index] << std::endl;
		return false;
	}
	std::vector<std::string> rows;
	std::string line;
	while (std::getline(file, line))
	{
		if (!line.empty() && line.back() == '\r')
			line.pop_back();
		if (!line.empty())
			rows.push_back(line);
	}

	clearLevel();
	level_index = index;
	keys = 0;
	pebbles = config.pebbles_per_level;

	height = (int)rows.size();
	width = 0;
	for (const std::string& r : rows)
		width = std::max(width, (int)r.size());
	cells.assign(width * height, '#');
	for (int y = 0; y < height; ++y)
		for (int x = 0; x < (int)rows[y].size(); ++x)
			cells[y * width + x] = rows[y][x];

	buildWalls();

	//floor covering the whole map with a tiled concrete texture
	Material floor_mat;
	floor_mat.shader = lit_shader;
	floor_mat.diffuse = Texture::Get("data/textures/concrete.png");
	Mesh* floor_mesh = new Mesh();
	const bool top[6] = { false, false, true, false, false, false };
	MeshBuilder::addBox(floor_mesh, Vector3(0, 0, 0), Vector3(width * CELL_SIZE, 0, height * CELL_SIZE), top, 0.25f);
	floor_mesh->updateBoundingBox();
	floor_mesh->uploadToVRAM();
	floor = new EntityMesh(floor_mesh, floor_mat);
	root.addChild(floor);

	Material door_mat;
	door_mat.shader = lit_shader;
	door_mat.diffuse = Texture::Get("data/textures/door.png");
	Material key_mat;
	key_mat.shader = lit_shader;
	key_mat.color = Vector4(1.0f, 0.85f, 0.2f, 1.0f);

	for (int y = 0; y < height; ++y)
		for (int x = 0; x < width; ++x)
		{
			char c = cells[y * width + x];
			Cell cell = { x, y };
			if (c == 'P') spawn = cell;
			else if (c == 'E')
			{
				exit_cell = cell;
				Material m;
				m.shader = lit_shader;
				m.color = Vector4(0.3f, 1.0f, 0.45f, 1.0f);
				exit_pad = new EntityMesh(MeshBuilder::getUnitBox(), m);
				exit_pad->emissive = 1.0f;
				exit_pad->model.setTranslation(cellCenter(cell) + Vector3(0, 0.05f, 0));
				exit_pad->model.scale(CELL_SIZE * 0.8f, 0.1f, CELL_SIZE * 0.8f);
				root.addChild(exit_pad);
			}
			else if (c == 'K')
			{
				KeyItem k;
				k.position = cellCenter(cell) + Vector3(0, 0.8f, 0);
				k.entity = new EntityMesh(MeshBuilder::getUnitBox(), key_mat);
				k.entity->emissive = 0.4f;
				root.addChild(k.entity);
				keys_on_map.push_back(k);
			}
			else if (c == 'D')
			{
				Door d;
				d.cell = cell;
				d.entity = new EntityMesh(MeshBuilder::getUnitBox(), door_mat);
				root.addChild(d.entity);
				doors.push_back(d);
			}
		}

	player = new Player();
	root.addChild(player);
	respawn();
	rebuildNavigation();
	std::cout << " + Level loaded: " << levels[index] << " (" << width << "x" << height << ")" << std::endl;
	return true;
}

void World::respawn()
{
	for (Guard* g : guards)
	{
		root.removeChild(g);
		deleteTree(g);
	}
	guards.clear();

	for (int y = 0; y < height; ++y)
		for (int x = 0; x < width; ++x)
		{
			char c = cells[y * width + x];
			if (c == 'H' || c == 'V')
			{
				Guard* g = new Guard(x, y, c == 'V');
				root.addChild(g);
				guards.push_back(g);
			}
		}

	player->position = cellCenter(spawn);
	player->stamina = config.stamina_max;
	player->speed_now = 0.0f;
	pebble.active = false;
	player_caught = false;
	level_completed = false;
}

void World::buildWalls()
{
	//all wall cells merged in a single mesh: one draw call and one collision model
	Mesh* mesh = new Mesh();
	for (int y = 0; y < height; ++y)
		for (int x = 0; x < width; ++x)
		{
			if (getCell(x, y) != '#')
				continue;
			//only faces next to a walkable cell are visible
			bool faces[6] = {
				getCell(x + 1, y) != '#', getCell(x - 1, y) != '#',
				true, false,
				getCell(x, y + 1) != '#', getCell(x, y - 1) != '#' };
			Vector3 a(x * CELL_SIZE, 0.0f, y * CELL_SIZE);
			Vector3 b = a + Vector3(CELL_SIZE, WALL_HEIGHT, CELL_SIZE);
			MeshBuilder::addBox(mesh, a, b, faces, 0.5f);
		}
	mesh->updateBoundingBox();
	mesh->uploadToVRAM();
	mesh->createCollisionModel(true);

	Material m;
	m.shader = lit_shader;
	m.diffuse = Texture::Get("data/textures/brick.png");
	walls = new EntityMesh(mesh, m);
	root.addChild(walls);
}

void World::rebuildNavigation()
{
	std::vector<bool> walkable(width * height);
	for (int y = 0; y < height; ++y)
		for (int x = 0; x < width; ++x)
			walkable[y * width + x] = !isBlocked(x, y);
	nav.build(width, height, walkable);
}

// ---------- queries ----------

char World::getCell(int x, int y) const
{
	if (x < 0 || y < 0 || x >= width || y >= height)
		return '#';
	return cells[y * width + x];
}

bool World::isBlocked(int x, int y) const
{
	char c = getCell(x, y);
	if (c == '#')
		return true;
	if (c == 'D')
		for (const Door& d : doors)
			if (d.cell.x == x && d.cell.y == y)
				return !d.open;
	return false;
}

Vector3 World::cellCenter(Cell c) const
{
	return Vector3((c.x + 0.5f) * CELL_SIZE, 0.0f, (c.y + 0.5f) * CELL_SIZE);
}

Cell World::worldToCell(Vector3 p) const
{
	return { (int)std::floor(p.x / CELL_SIZE), (int)std::floor(p.z / CELL_SIZE) };
}

// ---------- collisions ----------

void World::resolveCollisions(Vector3& p, float radius)
{
	//circle vs the AABB of every blocked cell around us, pushing out along the shortest axis
	for (int iteration = 0; iteration < 2; ++iteration)
	{
		Cell c = worldToCell(p);
		for (int y = c.y - 1; y <= c.y + 1; ++y)
			for (int x = c.x - 1; x <= c.x + 1; ++x)
			{
				if (!isBlocked(x, y))
					continue;
				float min_x = x * CELL_SIZE, max_x = min_x + CELL_SIZE;
				float min_z = y * CELL_SIZE, max_z = min_z + CELL_SIZE;
				float cx = clamp(p.x, min_x, max_x);
				float cz = clamp(p.z, min_z, max_z);
				float dx = p.x - cx, dz = p.z - cz;
				float dist2 = dx * dx + dz * dz;
				if (dist2 >= radius * radius)
					continue;
				if (dist2 > 0.00001f)
				{
					float dist = sqrtf(dist2);
					p.x += dx / dist * (radius - dist);
					p.z += dz / dist * (radius - dist);
				}
				else //center inside the box: leave by the closest side
				{
					float exits[4] = { p.x - min_x, max_x - p.x, p.z - min_z, max_z - p.z };
					int best = (int)(std::min_element(exits, exits + 4) - exits);
					if (best == 0) p.x = min_x - radius;
					else if (best == 1) p.x = max_x + radius;
					else if (best == 2) p.z = min_z - radius;
					else p.z = max_z + radius;
				}
			}
	}
}

bool World::rayHitsWalls(Vector3 origin, Vector3 dir, float max_dist, Vector3& hit)
{
	Vector3 normal;
	return walls->mesh->testRayCollision(walls->model, origin, normalize(dir), hit, normal, max_dist, false);
}

bool World::hasLineOfSight(Vector3 from, Vector3 to)
{
	Vector3 delta = to - from;
	float dist = delta.length();
	Vector3 hit;
	if (rayHitsWalls(from, delta, dist, hit))
		return false;
	//closed doors are not part of the wall mesh, check them on the grid
	for (float t = 0.0f; t < dist; t += 0.3f)
	{
		Vector3 p = from + delta * (t / dist);
		Cell c = worldToCell(p);
		if (getCell(c.x, c.y) == 'D' && isBlocked(c.x, c.y))
			return false;
	}
	return true;
}

// ---------- gameplay ----------

bool World::guardCanSee(const Guard& guard)
{
	if (background_mode)
		return false;
	Vector3 to = player->position - guard.position;
	to.y = 0;
	float dist = to.length();
	float range = config.view_range * (guard.state == Guard::CHASE ? 1.4f : 1.0f);
	if (dist > range)
		return false;

	//outside the vision cone only very close prisoners are noticed (or any while chasing)
	if (dist > 1.6f && guard.state != Guard::CHASE)
	{
		float cos_angle = dot(to * (1.0f / dist), guard.front());
		if (cos_angle < cosf(config.view_angle * DEG2RAD))
			return false;
	}
	return hasLineOfSight(guard.eyePosition(), player->position + Vector3(0, 1.0f, 0));
}

void World::makeNoise(Vector3 position, float radius)
{
	Cell c = worldToCell(position);
	for (Guard* g : guards)
		if ((g->position - position).length() <= radius)
			g->hearNoise(c);
}

void World::throwPebble(Vector3 direction)
{
	if (pebbles <= 0 || pebble.active)
		return;
	direction.y = 0;
	direction.normalize();
	pebbles--;
	pebble.active = true;
	pebble.position = player->position + Vector3(0, 1.4f, 0);
	pebble.velocity = direction * 10.0f + Vector3(0, 4.0f, 0);
	Audio::Play("data/sounds/throw.wav", 0.5f);
}

void World::updatePebble(float dt)
{
	if (!pebble.active)
		return;
	pebble.velocity.y -= 14.0f * dt;
	Vector3 next = pebble.position + pebble.velocity * dt;
	Cell c = worldToCell(next);
	bool landed = next.y <= 0.05f || (isBlocked(c.x, c.y) && next.y < WALL_HEIGHT);
	if (!landed)
		pebble.position = next;
	else
	{
		pebble.active = false;
		makeNoise(pebble.position, config.pebble_noise_radius);
		Audio::Play("data/sounds/land.wav", 0.6f);
	}
}

void World::tryOpenDoorsNear(Vector3 position)
{
	for (Door& d : doors)
	{
		if (d.open || keys <= 0)
			continue;
		Vector3 delta = cellCenter(d.cell) - position;
		delta.y = 0;
		if (delta.length() < CELL_SIZE * 0.95f)
		{
			d.open = true;
			keys--;
			Audio::Play("data/sounds/door.wav", 0.7f);
			rebuildNavigation();
		}
	}
}

void World::updateBackground(float dt)
{
	//used behind the menus: guards keep patrolling, nobody gets caught
	background_mode = true;
	for (Guard* g : guards)
		g->update(dt);
	background_mode = false;
	player->updateTransforms(0.0f);
}

void World::update(float dt)
{
	total_time += dt;
	float time = Game::instance->time;

	player->update(dt);
	updatePebble(dt);

	for (Guard* g : guards)
	{
		g->update(dt);
		Vector3 d = g->position - player->position;
		d.y = 0;
		if (!god_mode && d.length() < 0.9f)
			player_caught = true;
	}

	for (KeyItem& k : keys_on_map)
	{
		if (k.taken)
			continue;
		k.entity->model.setIdentity();
		k.entity->model.setTranslation(k.position + Vector3(0, sinf(time * 3.0f) * 0.15f, 0));
		k.entity->model.rotate(time * 2.0f, Vector3(0, 1, 0));
		k.entity->model.scale(0.25f, 0.5f, 0.1f);
		Vector3 d = k.position - player->position;
		d.y = 0;
		if (d.length() < 1.0f)
		{
			k.taken = true;
			k.entity->visible = false;
			keys++;
			Audio::Play("data/sounds/key.wav", 0.7f);
		}
	}

	for (Door& d : doors)
	{
		if (d.open)
			d.open_amount = std::min(1.0f, d.open_amount + dt * 1.2f);
		d.entity->model.setIdentity();
		d.entity->model.setTranslation(cellCenter(d.cell) + Vector3(0, WALL_HEIGHT * (0.5f - d.open_amount), 0));
		d.entity->model.scale(CELL_SIZE, WALL_HEIGHT, CELL_SIZE);
		d.entity->visible = d.open_amount < 1.0f;
	}

	if (exit_pad)
		exit_pad->material.color = Vector4(0.3f, 0.8f + sinf(time * 4.0f) * 0.2f, 0.45f, 1.0f);

	Cell pc = worldToCell(player->position);
	if (pc.x == exit_cell.x && pc.y == exit_cell.y)
		level_completed = true;
}

// ---------- rendering ----------

void World::setupShader(Shader* shader, Camera* camera)
{
	shader->setUniform("u_viewprojection", camera->viewprojection_matrix);
	shader->setUniform("u_camera_pos", camera->eye);
	shader->setUniform("u_light_dir", Vector3(0.4f, 1.0f, 0.3f));
	shader->setUniform("u_ambient", Vector3(0.2f, 0.22f, 0.3f));
	shader->setUniform("u_fog_color", Vector3(0.03f, 0.04f, 0.09f));
	shader->setUniform("u_fog_distance", 40.0f);
	shader->setUniform("u_lamp_pos", player ? player->position + Vector3(0, 2.2f, 0) : Vector3());
	shader->setUniform("u_lamp_radius", 8.0f);
}

void World::renderSky(Camera* camera)
{
	Matrix44 m;
	m.setTranslation(camera->eye);
	m.scale(10.0f, 10.0f, 10.0f);

	glDisable(GL_DEPTH_TEST);
	sky_shader->enable();
	sky_shader->setUniform("u_viewprojection", camera->viewprojection_matrix);
	sky_shader->setUniform("u_camera_pos", camera->eye);
	sky_shader->setUniform("u_model", m);
	sky_shader->setUniform("u_texture", sky_texture, 0);
	MeshBuilder::getUnitBox()->render(GL_TRIANGLES);
	sky_shader->disable();
	glEnable(GL_DEPTH_TEST);
}

void World::renderVisionCones(Camera* camera)
{
	static Mesh cone;
	const int rays = 28;
	float half = config.view_angle * DEG2RAD;

	glEnable(GL_BLEND);
	glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
	glDepthMask(GL_FALSE);
	cone_shader->enable();
	setupShader(cone_shader, camera);
	cone_shader->setUniform("u_model", Matrix44());

	for (Guard* g : guards)
	{
		cone.vertices.clear();
		cone.colors.clear();
		Vector3 origin = g->position + Vector3(0, 0.04f, 0);
		Vector3 prev;
		for (int i = 0; i < rays; ++i)
		{
			float a = g->yaw - half + 2.0f * half * i / (rays - 1);
			Vector3 dir(sinf(a), 0.0f, cosf(a));
			float r = 0.3f;
			while (r < config.view_range)
			{
				Cell c = worldToCell(origin + dir * r);
				if (isBlocked(c.x, c.y))
					break;
				r += 0.1f;
			}
			Vector3 p = origin + dir * r;
			if (i > 0)
			{
				cone.vertices.push_back(origin); cone.colors.push_back(Vector4(1, 1, 1, 0.45f));
				cone.vertices.push_back(prev);   cone.colors.push_back(Vector4(1, 1, 1, 0.05f));
				cone.vertices.push_back(p);      cone.colors.push_back(Vector4(1, 1, 1, 0.05f));
			}
			prev = p;
		}
		cone_shader->setUniform("u_color", g->isAlerted() ? Vector4(1.0f, 0.15f, 0.1f, 1.0f) : Vector4(1.0f, 0.9f, 0.45f, 1.0f));
		cone.render(GL_TRIANGLES);
	}

	cone_shader->disable();
	glDepthMask(GL_TRUE);
	glDisable(GL_BLEND);
}

void World::render(Camera* camera)
{
	renderSky(camera);
	glDisable(GL_CULL_FACE);
	root.render(camera);
	renderVisionCones(camera);

	if (pebble.active)
	{
		Matrix44 m;
		m.setTranslation(pebble.position);
		m.scale(0.15f, 0.15f, 0.15f);
		lit_shader->enable();
		setupShader(lit_shader, camera);
		lit_shader->setUniform("u_model", m);
		lit_shader->setUniform("u_color", Vector4(0.7f, 0.7f, 0.75f, 1.0f));
		lit_shader->setUniform("u_texture", Texture::getWhiteTexture(), 0);
		lit_shader->setUniform("u_emissive", 0.3f);
		MeshBuilder::getUnitBox()->render(GL_TRIANGLES);
		lit_shader->disable();
	}
}

void World::renderMinimap(int x, int y, int size)
{
	Game* game = Game::instance;
	//top-down orthographic view around the player, rotated with the camera
	Camera map_cam;
	float half = 16.0f;
	map_cam.setOrthographic(-half, half, -half, half, 0.1f, 100.0f);
	Vector3 center = player->position;
	Vector3 up(sinf(player->cam_yaw), 0.0f, cosf(player->cam_yaw));
	map_cam.lookAt(center + Vector3(0, 50.0f, 0), center, up);

	//window coords may differ from framebuffer pixels (high-DPI screens)
	GLint previous[4];
	glGetIntegerv(GL_VIEWPORT, previous);
	float dpi = previous[2] / (float)game->window_width;
	glViewport((int)(x * dpi), (int)((game->window_height - y - size) * dpi), (int)(size * dpi), (int)(size * dpi));
	glClear(GL_DEPTH_BUFFER_BIT);
	glEnable(GL_DEPTH_TEST);

	Shader* shader = flat_shader;
	shader->enable();
	shader->setUniform("u_viewprojection", map_cam.viewprojection_matrix);

	auto drawBox = [&](Vector3 pos, float s, Vector4 color) {
		Matrix44 m;
		m.setTranslation(pos);
		m.scale(s, 0.2f, s);
		shader->setUniform("u_model", m);
		shader->setUniform("u_color", color);
		MeshBuilder::getUnitBox()->render(GL_TRIANGLES);
	};

	shader->setUniform("u_model", floor->model);
	shader->setUniform("u_color", Vector4(0.12f, 0.13f, 0.17f, 1.0f));
	floor->mesh->render(GL_TRIANGLES);
	shader->setUniform("u_model", walls->model);
	shader->setUniform("u_color", Vector4(0.55f, 0.55f, 0.65f, 1.0f));
	walls->mesh->render(GL_TRIANGLES);

	for (const Door& d : doors)
		if (!d.open)
			drawBox(cellCenter(d.cell) + Vector3(0, 3, 0), CELL_SIZE, Vector4(0.6f, 0.35f, 0.15f, 1));
	for (const KeyItem& k : keys_on_map)
		if (!k.taken)
			drawBox(k.position + Vector3(0, 3, 0), 1.2f, Vector4(1, 0.85f, 0.2f, 1));
	drawBox(cellCenter(exit_cell) + Vector3(0, 3, 0), 1.6f, Vector4(0.3f, 1, 0.45f, 1));
	for (Guard* g : guards)
		drawBox(g->position + Vector3(0, 3.2f, 0), 1.2f, g->isAlerted() ? Vector4(1, 0.1f, 0.1f, 1) : Vector4(0.4f, 0.6f, 1, 1));
	drawBox(player->position + Vector3(0, 3.4f, 0), 1.3f, Vector4(1, 0.55f, 0.1f, 1));

	shader->disable();
	glViewport(previous[0], previous[1], previous[2], previous[3]);
}
