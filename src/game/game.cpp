#include "game.h"
#include "framework/utils.h"
#include "graphics/mesh.h"
#include "graphics/texture.h"
#include "graphics/fbo.h"
#include "graphics/shader.h"
#include "framework/input.h"
#include "framework/audio.h"
#include "world.h"
#include <algorithm>

#include <cmath>

Game* Game::instance = NULL;

static const char* SOUNDS[] = { "select", "confirm", "key", "door", "alert", "caught", "throw", "land", "exit", "win" };

Game::Game(int window_width, int window_height, SDL_Window* window)
{
	this->window_width = window_width;
	this->window_height = window_height;
	this->window = window;
	instance = this;
	must_exit = false;

	fps = 0;
	frame = 0;
	time = 0.0f;
	elapsed_time = 0.0f;
	mouse_locked = false;

	// OpenGL flags
	glEnable( GL_CULL_FACE ); //render both sides of every triangle
	glEnable( GL_DEPTH_TEST ); //check the occlusions using the Z buffer

	// Create our camera
	camera = new Camera();
	camera->lookAt(Vector3(0.f,10.f, 10.f),Vector3(0.f,0.f,0.f), Vector3(0.f,1.f,0.f));
	camera->setPerspective(70.f,window_width/(float)window_height,0.1f,500.f);

	// Audio: preload every sample once and start the music
	Audio::Init();
	for (const char* name : SOUNDS)
		Audio::Get(std::string("data/sounds/") + name + ".wav");
	Audio::Play("data/sounds/music.wav", 0.25f, BASS_SAMPLE_LOOP);

	world = new World();
	stages[STAGE_INTRO] = new IntroStage();
	stages[STAGE_HELP] = new HelpStage();
	stages[STAGE_LOADING] = new LoadingStage();
	stages[STAGE_PLAY] = new PlayStage();
	stages[STAGE_END] = new EndStage();
	current_stage = NULL;
	next_stage = NULL;
	setStage(STAGE_INTRO);
}

void Game::setStage(eStageId id)
{
	next_stage = stages[id];
}

//what to do when the image has to be draw
void Game::render(void)
{
	glClearColor(0.02f, 0.03f, 0.07f, 1.0f);
	glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

	if (current_stage)
		current_stage->render();


	// Swap between front buffer and back buffer
	SDL_GL_SwapWindow(this->window);
}

void Game::update(double seconds_elapsed)
{
	if (next_stage)
	{
		current_stage = next_stage;
		next_stage = NULL;
		current_stage->time_in_stage = 0.0f;
		current_stage->onEnter();
	}

	//avoid huge steps (e.g. when dragging the window)
	float dt = (float)std::min(seconds_elapsed, 0.05);
	current_stage->time_in_stage += dt;
	current_stage->update(dt);
}

//Keyboard event handler (sync input)
void Game::onKeyDown( SDL_KeyboardEvent event )
{
	switch(event.keysym.sym)
	{
		case SDLK_F5: Shader::ReloadAll(); break;
	}
}

void Game::onKeyUp(SDL_KeyboardEvent event)
{

}

void Game::onMouseButtonDown( SDL_MouseButtonEvent event )
{
}

void Game::onMouseButtonUp(SDL_MouseButtonEvent event)
{

}

void Game::onMouseWheel(SDL_MouseWheelEvent event)
{
}

void Game::onGamepadButtonDown(SDL_JoyButtonEvent event)
{

}

void Game::onGamepadButtonUp(SDL_JoyButtonEvent event)
{

}

void Game::onResize(int width, int height)
{
    std::cout << "window resized: " << width << "," << height << std::endl;
	glViewport( 0,0, width, height );
	camera->aspect =  width / (float)height;
	window_width = width;
	window_height = height;
}

void Game::setMouseLocked(bool must_lock)
{
	SDL_ShowCursor(!must_lock);

	SDL_SetRelativeMouseMode((SDL_bool)must_lock);

	mouse_locked = must_lock;
}