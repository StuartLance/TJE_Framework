#include "stage.h"
#include "game.h"
#include "world.h"
#include "character.h"
#include "ui.h"
#include "framework/input.h"
#include "framework/camera.h"
#include "framework/audio.h"
#include <cmath>
#include <cstdio>

static std::string formatTime(float seconds)
{
	int s = (int)seconds;
	char buffer[16];
	snprintf(buffer, sizeof(buffer), "%02d:%02d", s / 60, s % 60);
	return buffer;
}

void renderMenuBackground(Camera* camera, float time)
{
	World* world = World::instance;
	Vector3 center((float)world->width * CELL_SIZE * 0.5f, 0.0f, (float)world->height * CELL_SIZE * 0.5f);
	float radius = world->width * CELL_SIZE * 0.45f;
	Vector3 eye = center + Vector3(sinf(time * 0.08f) * radius, 16.0f, cosf(time * 0.08f) * radius);
	camera->lookAt(eye, center, Vector3(0, 1, 0));
	camera->enable();
	world->render(camera);
}

static void dimScreen(float alpha)
{
	Game* game = Game::instance;
	UI::rect(0, 0, (float)game->window_width, (float)game->window_height, Vector4(0.0f, 0.0f, 0.03f, alpha));
}

// ---------- IntroStage ----------

void IntroStage::onEnter()
{
	Game::instance->setMouseLocked(false);
	World* world = World::instance;
	if (!world->player)
		world->newGame(); //needed to have a level as background
}

void IntroStage::update(float dt)
{
	World::instance->updateBackground(dt);
	if (Input::wasKeyPressed(SDL_SCANCODE_ESCAPE))
		Game::instance->must_exit = true;
}

void IntroStage::render()
{
	Game* game = Game::instance;
	renderMenuBackground(game->camera, game->time);

	UI::begin();
	dimScreen(0.45f);
	float cy = game->window_height * 0.22f;
	UI::textCentered(cy + 3, "JAILBREAK 3D", Vector3(0, 0, 0), 7.0f);
	UI::textCentered(cy, "JAILBREAK 3D", Vector3(1.0f, 0.6f, 0.15f), 7.0f);
	UI::textCentered(cy + 60, "Sneak out of the prison without being seen", Vector3(0.85f, 0.85f, 0.9f), 2.0f);

	float y = game->window_height * 0.5f;
	if (UI::buttonCentered(y, 260, 48, "PLAY")) game->setStage(STAGE_LOADING);
	if (UI::buttonCentered(y + 62, 260, 48, "HOW TO PLAY")) game->setStage(STAGE_HELP);
	if (UI::buttonCentered(y + 124, 260, 48, "EXIT")) game->must_exit = true;
	UI::end();
}

// ---------- HelpStage ----------

void HelpStage::onEnter()
{
	Game::instance->setMouseLocked(false);
}

void HelpStage::update(float dt)
{
	World::instance->updateBackground(dt);
	if (Input::wasKeyPressed(SDL_SCANCODE_ESCAPE))
		Game::instance->setStage(STAGE_INTRO);
}

void HelpStage::render()
{
	Game* game = Game::instance;
	renderMenuBackground(game->camera, game->time);

	UI::begin();
	dimScreen(0.75f);
	UI::textCentered(60, "HOW TO PLAY", Vector3(1.0f, 0.6f, 0.15f), 4.0f);
	const char* lines[] = {
		"GOAL: grab a key, open the locked door and reach the green exit.",
		"",
		"WASD / Arrows ........ move",
		"Mouse ................ look around",
		"Left Shift ........... sprint (guards hear you running!)",
		"Left click ........... throw a pebble: guards go to check the noise",
		"ESC .................. back to the menu",
		"",
		"Guards see inside their cone (yellow). Red = they spotted you.",
		"If they catch you, you lose a life. 3 lives per escape.",
		"The minimap (top right) shows guards, keys and the exit.",
	};
	float y = 140;
	for (const char* l : lines)
	{
		UI::text(game->window_width * 0.5f - 330, y, l, Vector3(0.9f, 0.9f, 0.95f), 2.0f);
		y += 30;
	}
	if (UI::button(game->window_width * 0.5f - 270, y + 30, 250, 48, "BACK")) game->setStage(STAGE_INTRO);
	if (UI::button(game->window_width * 0.5f + 20, y + 30, 250, 48, "PLAY")) game->setStage(STAGE_LOADING);
	UI::end();
}

// ---------- LoadingStage ----------

void LoadingStage::onEnter()
{
	frames = 0;
	Game::instance->setMouseLocked(false);
}

void LoadingStage::update(float dt)
{
	//wait until the loading screen has been shown before doing the heavy work
	if (++frames < 3)
		return;
	World::instance->newGame();
	Game::instance->setStage(STAGE_PLAY);
}

void LoadingStage::render()
{
	Game* game = Game::instance;
	glClearColor(0.02f, 0.02f, 0.05f, 1.0f);
	glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
	UI::begin();
	UI::textCentered(game->window_height * 0.35f, "LOADING...", Vector3(1.0f, 0.6f, 0.15f), 5.0f);
	UI::textCentered(game->window_height * 0.5f, "Objective: key -> door -> green exit", Vector3(0.9f, 0.9f, 0.95f), 2.5f);
	UI::textCentered(game->window_height * 0.5f + 40, "WASD move  |  Mouse look  |  Shift sprint  |  Click throw pebble", Vector3(0.7f, 0.7f, 0.8f), 2.0f);
	UI::end();
}

// ---------- PlayStage ----------

void PlayStage::onEnter()
{
	Game::instance->setMouseLocked(true);
	startLevel(World::instance->level_index);
}

void PlayStage::startLevel(int index)
{
	World* world = World::instance;
	if (index != world->level_index || !world->player)
		world->loadLevel(index);
	banner_timer = 2.0f;
	caught_timer = exit_timer = 0.0f;
	//start the camera behind the prisoner
	world->player->cam_yaw = world->player->yaw;
}

static void goToEnd(bool won)
{
	Game* game = Game::instance;
	((EndStage*)game->stages[STAGE_END])->won = won;
	game->setStage(STAGE_END);
}

void PlayStage::update(float dt)
{
	Game* game = Game::instance;
	World* world = World::instance;

	if (Input::wasKeyPressed(SDL_SCANCODE_ESCAPE)) { game->setStage(STAGE_INTRO); return; }

	//debug keys for the presentation
	if (Input::wasKeyPressed(SDL_SCANCODE_F1))
	{
		if (world->isLastLevel()) goToEnd(true);
		else startLevel(world->level_index + 1);
		return;
	}
	if (Input::wasKeyPressed(SDL_SCANCODE_F2))
		world->god_mode = !world->god_mode;

	if (banner_timer > 0.0f)
	{
		banner_timer -= dt;
		world->player->update(0.0f); //allow looking around
		return;
	}
	if (caught_timer > 0.0f)
	{
		caught_timer -= dt;
		if (caught_timer <= 0.0f)
		{
			if (world->lives <= 0) goToEnd(false);
			else { world->respawn(); banner_timer = 1.0f; }
		}
		return;
	}
	if (exit_timer > 0.0f)
	{
		exit_timer -= dt;
		if (exit_timer <= 0.0f)
		{
			if (world->isLastLevel()) goToEnd(true);
			else startLevel(world->level_index + 1);
		}
		return;
	}

	if (Input::wasMousePressed(SDL_BUTTON_LEFT))
		world->throwPebble(world->player->cameraFront());

	world->update(dt);

	if (world->player_caught)
	{
		world->lives--;
		world->times_caught++;
		caught_timer = 1.5f;
		Audio::Play("data/sounds/caught.wav", 0.7f);
	}
	else if (world->level_completed)
	{
		exit_timer = 1.5f;
		Audio::Play(world->isLastLevel() ? "data/sounds/win.wav" : "data/sounds/exit.wav", 0.7f);
	}
}

void PlayStage::render()
{
	Game* game = Game::instance;
	World* world = World::instance;

	world->player->updateCamera(game->camera, game->elapsed_time);
	game->camera->enable();
	world->render(game->camera);

	renderHUD();
}

void PlayStage::renderHUD()
{
	Game* game = Game::instance;
	World* world = World::instance;
	float w = (float)game->window_width, h = (float)game->window_height;

	int map_size = (int)(h * 0.28f);
	world->renderMinimap((int)w - map_size - 16, 16, map_size);

	UI::begin();
	//minimap frame
	UI::rect(w - map_size - 20, 12, (float)map_size + 8, 4, Vector4(0.95f, 0.55f, 0.15f, 1));
	UI::rect(w - map_size - 20, 16.0f + map_size, (float)map_size + 8, 4, Vector4(0.95f, 0.55f, 0.15f, 1));

	//top-left panel: lives, keys, pebbles, stamina
	UI::rect(12, 12, 300, 112, Vector4(0, 0, 0.05f, 0.6f));
	for (int i = 0; i < world->config.lives; ++i)
		UI::rect(24.0f + i * 30, 24, 22, 22, i < world->lives ? Vector4(0.9f, 0.15f, 0.2f, 1) : Vector4(0.3f, 0.1f, 0.12f, 1));
	UI::text(130, 27, "BLOCK " + std::to_string(world->level_index + 1) + "/" + std::to_string(world->levels.size()), Vector3(1, 1, 1), 2.0f);
	UI::rect(24, 58, 14, 22, Vector4(1, 0.85f, 0.2f, 1));
	UI::text(46, 62, "x" + std::to_string(world->keys), Vector3(1, 1, 1), 2.0f);
	UI::rect(100, 62, 14, 14, Vector4(0.7f, 0.7f, 0.75f, 1));
	UI::text(122, 62, "x" + std::to_string(world->pebbles), Vector3(1, 1, 1), 2.0f);
	UI::text(190, 62, formatTime(world->total_time), Vector3(1, 1, 1), 2.0f);
	float ratio = world->player->stamina / world->config.stamina_max;
	UI::rect(24, 96, 276, 12, Vector4(0.2f, 0.2f, 0.25f, 1));
	UI::rect(24, 96, 276 * ratio, 12, ratio > 0.3f ? Vector4(0.3f, 0.85f, 0.45f, 1) : Vector4(0.9f, 0.7f, 0.15f, 1));

	//objective hint
	std::string objective = world->keys > 0 ? "Open the locked door" : "Find a key";
	bool all_doors_open = true;
	for (const Door& d : world->doors) all_doors_open = all_doors_open && d.open;
	if (all_doors_open) objective = "Reach the green exit";
	UI::textCentered(h - 50, objective, Vector3(0.95f, 0.95f, 1.0f), 2.5f);

	bool spotted = false;
	for (Guard* g : world->guards) spotted = spotted || g->isAlerted();
	if (spotted)
		UI::textCentered(140, "! SPOTTED !", Vector3(1.0f, 0.25f, 0.2f), 3.0f);
	if (world->god_mode)
		UI::text(24, 130, "GOD MODE", Vector3(1, 1, 0), 2.0f);

	if (caught_timer > 0.0f)
	{
		UI::rect(0, 0, w, h, Vector4(0.6f, 0.0f, 0.0f, caught_timer / 1.5f * 0.5f));
		UI::textCentered(h * 0.4f, world->lives > 0 ? "CAUGHT!" : "BUSTED!", Vector3(1, 1, 1), 6.0f);
	}
	else if (exit_timer > 0.0f)
		UI::textCentered(h * 0.4f, "ESCAPED!", Vector3(0.4f, 1.0f, 0.5f), 6.0f);
	else if (banner_timer > 0.0f)
	{
		UI::rect(0, h * 0.4f - 20, w, 100, Vector4(0, 0, 0, 0.6f));
		UI::textCentered(h * 0.4f, "CELL BLOCK " + std::to_string(world->level_index + 1), Vector3(1.0f, 0.6f, 0.15f), 5.0f);
		UI::textCentered(h * 0.4f + 50, "Get a key, open the door, reach the green exit", Vector3(1, 1, 1), 2.0f);
	}
	UI::end();
}

// ---------- EndStage ----------

void EndStage::onEnter()
{
	Game::instance->setMouseLocked(false);
}

void EndStage::update(float dt)
{
	World::instance->updateBackground(dt);
	if (Input::wasKeyPressed(SDL_SCANCODE_ESCAPE))
		Game::instance->setStage(STAGE_INTRO);
}

void EndStage::render()
{
	Game* game = Game::instance;
	World* world = World::instance;
	renderMenuBackground(game->camera, game->time);

	UI::begin();
	dimScreen(0.6f);
	UI::rect(0, 0, (float)game->window_width, (float)game->window_height, won ? Vector4(0.1f, 0.5f, 0.2f, 0.25f) : Vector4(0.5f, 0.05f, 0.1f, 0.25f));
	float y = game->window_height * 0.2f;
	UI::textCentered(y, won ? "FREEDOM!" : "BUSTED!", won ? Vector3(0.4f, 1.0f, 0.5f) : Vector3(1.0f, 0.3f, 0.3f), 8.0f);
	UI::textCentered(y + 110, "Time: " + formatTime(world->total_time), Vector3(1, 1, 1), 3.0f);
	UI::textCentered(y + 150, "Times caught: " + std::to_string(world->times_caught), Vector3(1, 1, 1), 2.5f);
	if (!won)
		UI::textCentered(y + 185, "Reached cell block " + std::to_string(world->level_index + 1), Vector3(1, 1, 1), 2.5f);

	float by = game->window_height * 0.62f;
	if (UI::buttonCentered(by, 260, 48, "PLAY AGAIN")) game->setStage(STAGE_LOADING);
	if (UI::buttonCentered(by + 62, 260, 48, "MAIN MENU")) game->setStage(STAGE_INTRO);
	UI::end();
}
