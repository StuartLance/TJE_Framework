/*  Entities with a visual representation, plus helpers to build the procedural meshes of the game.
*/
#pragma once

#include "framework/entities/entity.h"
#include "graphics/material.h"

class Mesh;

class EntityMesh : public Entity
{
public:
	Mesh* mesh = nullptr;
	Material material;
	float emissive = 0.0f; //1 = ignores lighting (glowing objects)
	bool visible = true;

	EntityMesh() {}
	EntityMesh(Mesh* mesh, const Material& material) : mesh(mesh), material(material) {}

	void render(Camera* camera) override;
};

//procedural meshes shared by the whole game (created once, registered in the Mesh manager)
namespace MeshBuilder
{
	//appends an axis aligned box with normals/uvs; faces[] = {+x,-x,+y,-y,+z,-z}, uv_scale tiles the texture per world unit
	void addBox(Mesh* mesh, Vector3 min, Vector3 max, const bool faces[6], float uv_scale);
	Mesh* getUnitBox();		//box from -0.5 to 0.5 with normals
	Mesh* getFloorQuad();	//1x1 quad on XZ facing up
}
