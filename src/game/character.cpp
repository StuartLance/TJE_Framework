#include "character.h"
#include "world.h"
#include "game.h"
#include "framework/input.h"
#include "framework/camera.h"
#include "framework/audio.h"
#include "graphics/mesh.h"
#include <algorithm>
#include <cmath>

// ---------- Character ----------

EntityMesh* Character::addPart(const Vector4& color)
{
	Material material;
	material.shader = World::instance->lit_shader;
	material.color = color;
	EntityMesh* part = new EntityMesh(MeshBuilder::getUnitBox(), material);
	addChild(part);
	return part;
}

void Character::buildBody(const Vector4& shirt, const Vector4& pants, const Vector4& skin, bool cap)
{
	torso = addPart(shirt);
	head = addPart(skin);
	arm_l = addPart(shirt);
	arm_r = addPart(shirt);
	leg_l = addPart(pants);
	leg_r = addPart(pants);

	//details attached to the head so they follow it
	Vector4 dark(0.1f, 0.1f, 0.12f, 1.0f);
	EntityMesh* eye_l = new EntityMesh(MeshBuilder::getUnitBox(), torso->material);
	EntityMesh* eye_r = new EntityMesh(MeshBuilder::getUnitBox(), torso->material);
	eye_l->material.color = eye_r->material.color = dark;
	eye_l->model.setTranslation(-0.22f, 0.1f, 0.5f); eye_l->model.scale(0.18f, 0.18f, 0.05f);
	eye_r->model.setTranslation(0.22f, 0.1f, 0.5f); eye_r->model.scale(0.18f, 0.18f, 0.05f);
	head->addChild(eye_l);
	head->addChild(eye_r);
	if (cap)
	{
		EntityMesh* hat = new EntityMesh(MeshBuilder::getUnitBox(), torso->material);
		hat->material.color = Vector4(0.08f, 0.1f, 0.2f, 1.0f);
		hat->model.setTranslation(0.0f, 0.55f, 0.1f);
		hat->model.scale(1.1f, 0.25f, 1.3f);
		head->addChild(hat);
	}
}

static void setLimb(EntityMesh* part, Vector3 pivot, float swing, Vector3 size)
{
	//rotate around the shoulder/hip, the box hangs below the pivot
	part->model.setIdentity();
	part->model.setTranslation(pivot);
	part->model.rotate(swing, Vector3(1, 0, 0));
	part->model.translate(0.0f, -size.y * 0.5f, 0.0f);
	part->model.scale(size.x, size.y, size.z);
}

void Character::updateTransforms(float dt)
{
	walk_phase += dt * speed_now * 2.2f;
	float swing = sinf(walk_phase) * std::min(1.0f, speed_now / 3.0f) * 0.7f;
	float bob = fabs(sinf(walk_phase)) * std::min(1.0f, speed_now / 3.0f) * 0.05f;

	model.setIdentity();
	model.setTranslation(position + Vector3(0, bob, 0));
	model.rotate(yaw, Vector3(0, 1, 0));

	if (!torso)
		return;
	torso->model.setIdentity();
	torso->model.setTranslation(0.0f, 1.05f, 0.0f);
	torso->model.scale(0.62f, 0.7f, 0.36f);

	head->model.setIdentity();
	head->model.setTranslation(0.0f, 1.62f, 0.0f);
	head->model.scale(0.42f, 0.42f, 0.42f);

	setLimb(arm_l, Vector3(-0.42f, 1.38f, 0.0f), swing, Vector3(0.2f, 0.66f, 0.22f));
	setLimb(arm_r, Vector3(0.42f, 1.38f, 0.0f), -swing, Vector3(0.2f, 0.66f, 0.22f));
	setLimb(leg_l, Vector3(-0.16f, 0.7f, 0.0f), -swing, Vector3(0.24f, 0.7f, 0.26f));
	setLimb(leg_r, Vector3(0.16f, 0.7f, 0.0f), swing, Vector3(0.24f, 0.7f, 0.26f));
}

// ---------- Player ----------

Player::Player()
{
	buildBody(Vector4(0.95f, 0.5f, 0.12f, 1), Vector4(0.8f, 0.4f, 0.1f, 1), Vector4(0.95f, 0.75f, 0.6f, 1), false);
	stamina = World::instance->config.stamina_max;
}

Vector3 Player::cameraFront() const
{
	return Vector3(sinf(cam_yaw) * cosf(cam_pitch), -sinf(cam_pitch), cosf(cam_yaw) * cosf(cam_pitch));
}

void Player::update(float dt)
{
	World* world = World::instance;
	const GameConfig& cfg = world->config;

	//mouse look
	if (Game::instance->mouse_locked)
	{
		cam_yaw -= Input::mouse_delta.x * 0.004f;
		cam_pitch = clamp(cam_pitch + Input::mouse_delta.y * 0.003f, -0.1f, 1.3f);
	}

	//movement relative to the camera
	Vector3 forward(sinf(cam_yaw), 0.0f, cosf(cam_yaw));
	Vector3 right(-forward.z, 0.0f, forward.x);
	Vector3 move;
	if (Input::isKeyPressed(SDL_SCANCODE_W) || Input::isKeyPressed(SDL_SCANCODE_UP)) move = move + forward;
	if (Input::isKeyPressed(SDL_SCANCODE_S) || Input::isKeyPressed(SDL_SCANCODE_DOWN)) move = move - forward;
	if (Input::isKeyPressed(SDL_SCANCODE_D) || Input::isKeyPressed(SDL_SCANCODE_RIGHT)) move = move + right;
	if (Input::isKeyPressed(SDL_SCANCODE_A) || Input::isKeyPressed(SDL_SCANCODE_LEFT)) move = move - right;
	bool moving = move.length() > 0.01f;

	sprinting = moving && Input::isKeyPressed(SDL_SCANCODE_LSHIFT) && stamina > 0.0f;
	if (sprinting)
		stamina = std::max(0.0f, stamina - dt);
	else
		stamina = std::min(cfg.stamina_max, stamina + dt * cfg.stamina_regen);

	float target_speed = moving ? (sprinting ? cfg.sprint_speed : cfg.player_speed) : 0.0f;
	speed_now = lerp(speed_now, target_speed, explerpFactor(dt, 12.0f));

	if (moving)
	{
		move.normalize();
		position = position + move * speed_now * dt;
		yaw = lerpAngleRad(yaw, atan2f(move.x, move.z), explerpFactor(dt, 14.0f));
	}
	world->tryOpenDoorsNear(position);
	world->resolveCollisions(position, 0.38f);

	//running is loud
	noise_timer -= dt;
	if (sprinting && noise_timer <= 0.0f)
	{
		world->makeNoise(position, cfg.noise_radius);
		noise_timer = 0.3f;
	}

	updateTransforms(dt);
}

void Player::updateCamera(Camera* camera, float dt)
{
	World* world = World::instance;
	Vector3 target = position + Vector3(0.0f, 1.4f, 0.0f);
	float dist = 6.0f;

	//if a wall is between the camera and the player, raise the camera over it instead of zooming in
	float pitch = cam_pitch;
	Vector3 hit;
	while (pitch < 1.45f)
	{
		Vector3 dir(sinf(cam_yaw) * cosf(pitch), -sinf(pitch), cosf(cam_yaw) * cosf(pitch));
		if (!world->rayHitsWalls(target, dir * -1.0f, dist, hit))
			break;
		pitch += 0.08f;
	}
	view_pitch = dt > 0.0f ? lerp(view_pitch, pitch, explerpFactor(dt, 8.0f)) : pitch;

	Vector3 dir(sinf(cam_yaw) * cosf(view_pitch), -sinf(view_pitch), cosf(cam_yaw) * cosf(view_pitch));
	if (world->rayHitsWalls(target, dir * -1.0f, dist, hit))
		dist = std::max(1.2f, (float)(hit - target).length() - 0.3f);

	Vector3 eye = target - dir * dist;
	camera->lookAt(eye, target, Vector3(0, 1, 0));
}

// ---------- Guard ----------

Guard::Guard(int x, int y, bool vertical)
{
	buildBody(Vector4(0.2f, 0.32f, 0.7f, 1), Vector4(0.12f, 0.16f, 0.35f, 1), Vector4(0.9f, 0.72f, 0.58f, 1), true);
	home = cell = next = { x, y };
	position = World::instance->cellCenter(cell);
	patrol_dx = vertical ? 0 : 1;
	patrol_dy = vertical ? 1 : 0;
	yaw = atan2f((float)patrol_dx, (float)patrol_dy);
	updateTransforms(0.0f);
}

void Guard::setState(eState s, float timer)
{
	state = s;
	state_timer = timer;
	path.clear();
	repath_timer = 0.0f;
}

void Guard::hearNoise(Cell where)
{
	if (isAlerted())
		return;
	setState(INVESTIGATE);
	target = where;
}

void Guard::faceTowards(Vector3 dir, float dt, float speed)
{
	if (dir.x == 0 && dir.z == 0)
		return;
	yaw = lerpAngleRad(yaw, atan2f(dir.x, dir.z), explerpFactor(dt, speed));
}

void Guard::chooseNextCell()
{
	World* world = World::instance;

	if (state == PATROL)
	{
		Cell ahead = { cell.x + patrol_dx, cell.y + patrol_dy };
		if (world->isBlocked(ahead.x, ahead.y))
		{
			//turn around and stand for a moment
			patrol_dx = -patrol_dx;
			patrol_dy = -patrol_dy;
			state_timer = 1.0f;
			return;
		}
		next = ahead;
		return;
	}

	if (cell.x == target.x && cell.y == target.y)
	{
		if (state == RETURN)
			setState(PATROL);
		else
			setState(SEARCH, 2.5f);
		return;
	}

	if (path.empty() || repath_timer <= 0.0f)
	{
		repath_timer = 0.4f;
		if (!world->nav.findPath(cell, target, path) || path.empty())
		{
			setState(SEARCH, 1.5f);
			return;
		}
	}
	next = path.front();
	path.erase(path.begin());
}

void Guard::update(float dt)
{
	World* world = World::instance;
	const GameConfig& cfg = world->config;
	state_timer -= dt;
	repath_timer -= dt;

	Vector3 to_player = world->player->position - position;
	bool sees = world->guardCanSee(*this);

	switch (state)
	{
		case PATROL: case INVESTIGATE: case SEARCH: case RETURN:
			if (sees)
			{
				setState(ALERT, 0.6f);
				Audio::Play("data/sounds/alert.wav", 0.6f);
			}
			break;
		case CHASE:
			if (sees)
			{
				Cell pc = world->worldToCell(world->player->position);
				if (pc.x != target.x || pc.y != target.y)
				{
					target = pc;
					path.clear();
				}
			}
			break;
		case ALERT:
			break;
	}

	float speed = 0.0f;
	if (state == ALERT)
	{
		faceTowards(to_player, dt, 10.0f);
		if (state_timer <= 0.0f)
		{
			setState(CHASE);
			target = world->worldToCell(world->player->position);
		}
	}
	else if (state == SEARCH)
	{
		yaw += dt * 2.2f; //look around
		if (state_timer <= 0.0f)
		{
			setState(RETURN);
			target = home;
		}
	}
	else if (!(state == PATROL && state_timer > 0.0f))
	{
		speed = cfg.guard_speed;
		if (state == CHASE) speed = cfg.guard_chase_speed;
		else if (state == INVESTIGATE) speed = (cfg.guard_speed + cfg.guard_chase_speed) * 0.5f;

		Vector3 goal = world->cellCenter(next);
		Vector3 delta = goal - position;
		delta.y = 0;
		float dist = delta.length();
		float step = speed * dt;
		if (dist <= step)
		{
			position = goal;
			cell = next;
			chooseNextCell();
		}
		else
		{
			position = position + delta * (step / dist);
			faceTowards(delta, dt, 10.0f);
		}
	}

	speed_now = lerp(speed_now, speed, explerpFactor(dt, 10.0f));
	updateTransforms(dt);
}
