#include "entity_mesh.h"
#include "world.h"
#include "graphics/mesh.h"
#include "graphics/shader.h"
#include "graphics/texture.h"
#include "framework/camera.h"

void EntityMesh::render(Camera* camera)
{
	if (visible && mesh && material.shader)
	{
		Shader* shader = material.shader;
		shader->enable();
		World::instance->setupShader(shader, camera);
		shader->setUniform("u_model", getGlobalMatrix());
		shader->setUniform("u_color", material.color);
		shader->setUniform("u_texture", material.diffuse ? material.diffuse : Texture::getWhiteTexture(), 0);
		shader->setUniform("u_emissive", emissive);
		mesh->render(GL_TRIANGLES);
		shader->disable();
	}

	Entity::render(camera);
}

void MeshBuilder::addBox(Mesh* mesh, Vector3 a, Vector3 b, const bool faces[6], float s)
{
	struct Face { Vector3 n; Vector3 v[4]; Vector2 uv[4]; };
	//corners in counter-clockwise order seen from outside, uvs in world units
	const Face list[6] = {
		{ Vector3(1, 0, 0),  { Vector3(b.x, a.y, b.z), Vector3(b.x, a.y, a.z), Vector3(b.x, b.y, a.z), Vector3(b.x, b.y, b.z) }, { Vector2(b.z, a.y), Vector2(a.z, a.y), Vector2(a.z, b.y), Vector2(b.z, b.y) } },
		{ Vector3(-1, 0, 0), { Vector3(a.x, a.y, a.z), Vector3(a.x, a.y, b.z), Vector3(a.x, b.y, b.z), Vector3(a.x, b.y, a.z) }, { Vector2(a.z, a.y), Vector2(b.z, a.y), Vector2(b.z, b.y), Vector2(a.z, b.y) } },
		{ Vector3(0, 1, 0),  { Vector3(a.x, b.y, b.z), Vector3(b.x, b.y, b.z), Vector3(b.x, b.y, a.z), Vector3(a.x, b.y, a.z) }, { Vector2(a.x, b.z), Vector2(b.x, b.z), Vector2(b.x, a.z), Vector2(a.x, a.z) } },
		{ Vector3(0, -1, 0), { Vector3(a.x, a.y, a.z), Vector3(b.x, a.y, a.z), Vector3(b.x, a.y, b.z), Vector3(a.x, a.y, b.z) }, { Vector2(a.x, a.z), Vector2(b.x, a.z), Vector2(b.x, b.z), Vector2(a.x, b.z) } },
		{ Vector3(0, 0, 1),  { Vector3(a.x, a.y, b.z), Vector3(b.x, a.y, b.z), Vector3(b.x, b.y, b.z), Vector3(a.x, b.y, b.z) }, { Vector2(a.x, a.y), Vector2(b.x, a.y), Vector2(b.x, b.y), Vector2(a.x, b.y) } },
		{ Vector3(0, 0, -1), { Vector3(b.x, a.y, a.z), Vector3(a.x, a.y, a.z), Vector3(a.x, b.y, a.z), Vector3(b.x, b.y, a.z) }, { Vector2(b.x, a.y), Vector2(a.x, a.y), Vector2(a.x, b.y), Vector2(b.x, b.y) } },
	};
	const int tri[6] = { 0, 1, 2, 0, 2, 3 };

	for (int f = 0; f < 6; ++f)
	{
		if (!faces[f])
			continue;
		for (int i = 0; i < 6; ++i)
		{
			mesh->vertices.push_back(list[f].v[tri[i]]);
			mesh->normals.push_back(list[f].n);
			mesh->uvs.push_back(list[f].uv[tri[i]] * s);
		}
	}
}

Mesh* MeshBuilder::getUnitBox()
{
	static Mesh* mesh = nullptr;
	if (mesh)
		return mesh;
	mesh = new Mesh();
	const bool all[6] = { true, true, true, true, true, true };
	addBox(mesh, Vector3(-0.5f, -0.5f, -0.5f), Vector3(0.5f, 0.5f, 0.5f), all, 1.0f);
	mesh->updateBoundingBox();
	mesh->uploadToVRAM();
	return mesh;
}

Mesh* MeshBuilder::getFloorQuad()
{
	static Mesh* mesh = nullptr;
	if (mesh)
		return mesh;
	mesh = new Mesh();
	const bool top[6] = { false, false, true, false, false, false };
	addBox(mesh, Vector3(0, 0, 0), Vector3(1, 0, 1), top, 1.0f);
	mesh->updateBoundingBox();
	mesh->uploadToVRAM();
	return mesh;
}
