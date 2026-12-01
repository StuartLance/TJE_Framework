/*  Characters of the game. Their bodies are a small scene graph of boxes (torso, head, arms, legs)
	so limbs can swing while walking. Player = third person controller, Guard = AI state machine.
*/
#pragma once

#include "entity_mesh.h"
#include "navgrid.h"

class Camera;

class Character : public Entity
{
public:
	Vector3 position;
	float yaw = 0.0f;			//body orientation, 0 looks to +Z
	float walk_phase = 0.0f;
	float speed_now = 0.0f;		//used to animate the limbs

	Vector3 front() const { return Vector3(sinf(yaw), 0.0f, cosf(yaw)); }
	Vector3 eyePosition() const { return position + Vector3(0, 1.5f, 0); }

	void buildBody(const Vector4& shirt, const Vector4& pants, const Vector4& skin, bool cap);
	void updateTransforms(float dt);

protected:
	EntityMesh* torso = nullptr;
	EntityMesh* head = nullptr;
	EntityMesh* arm_l = nullptr;
	EntityMesh* arm_r = nullptr;
	EntityMesh* leg_l = nullptr;
	EntityMesh* leg_r = nullptr;

	EntityMesh* addPart(const Vector4& color);
};

class Player : public Character
{
public:
	float cam_yaw = 0.0f;
	float cam_pitch = 0.6f;
	float view_pitch = 0.6f;	//pitch actually used, raised to look over walls
	float stamina = 0.0f;
	bool sprinting = false;
	float noise_timer = 0.0f;

	Player();
	void update(float dt) override;
	void updateCamera(Camera* camera, float dt);
	Vector3 cameraFront() const;
};

class Guard : public Character
{
public:
	enum eState { PATROL, ALERT, CHASE, INVESTIGATE, SEARCH, RETURN };

	eState state = PATROL;
	float state_timer = 0.0f;
	Cell home;
	Cell cell;					//cell we are standing on / walking from
	Cell next;					//cell we are walking to
	Cell target;				//destination for CHASE / INVESTIGATE / RETURN
	int patrol_dx = 0, patrol_dy = 0;
	std::vector<Cell> path;
	float repath_timer = 0.0f;

	Guard(int x, int y, bool vertical);
	void update(float dt) override;
	void hearNoise(Cell where);
	bool isAlerted() const { return state == ALERT || state == CHASE; }

private:
	void setState(eState s, float timer = 0.0f);
	void chooseNextCell();
	void faceTowards(Vector3 dir, float dt, float speed);
};
