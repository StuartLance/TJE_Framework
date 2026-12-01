#include "ui.h"
#include "game.h"
#include "framework/input.h"
#include "framework/utils.h"
#include "framework/audio.h"
#include "framework/camera.h"
#include "graphics/mesh.h"
#include "graphics/shader.h"

static Camera ui_camera;

static Mesh* getQuad01()
{
	static Mesh* quad = nullptr;
	if (quad)
		return quad;
	quad = new Mesh();
	const Vector3 v[6] = { Vector3(0, 0, 0), Vector3(1, 0, 0), Vector3(1, 1, 0), Vector3(0, 0, 0), Vector3(1, 1, 0), Vector3(0, 1, 0) };
	for (int i = 0; i < 6; ++i)
	{
		quad->vertices.push_back(v[i]);
		quad->uvs.push_back(Vector2(v[i].x, v[i].y));
	}
	quad->uploadToVRAM();
	return quad;
}

void UI::begin()
{
	Game* game = Game::instance;
	ui_camera.view_matrix = Matrix44();
	ui_camera.setOrthographic(0, (float)game->window_width, (float)game->window_height, 0, -1, 1);
	glDisable(GL_DEPTH_TEST);
	glDisable(GL_CULL_FACE);
	glEnable(GL_BLEND);
	glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
}

void UI::end()
{
	glDisable(GL_BLEND);
	glEnable(GL_DEPTH_TEST);
}

void UI::rect(float x, float y, float w, float h, const Vector4& color)
{
	Shader* shader = Shader::Get("data/shaders/basic.vs", "data/shaders/flat.fs");
	Matrix44 m;
	m.setTranslation(x, y, 0);
	m.scale(w, h, 1);
	shader->enable();
	shader->setUniform("u_viewprojection", ui_camera.viewprojection_matrix);
	shader->setUniform("u_model", m);
	shader->setUniform("u_color", color);
	getQuad01()->render(GL_TRIANGLES);
	shader->disable();
	glEnable(GL_BLEND); //drawText resets some flags
	glDisable(GL_DEPTH_TEST);
}

void UI::text(float x, float y, const std::string& text, const Vector3& color, float scale)
{
	drawText(x, y, text, color, scale);
	glDisable(GL_DEPTH_TEST);
	glDisable(GL_CULL_FACE);
}

float UI::textWidth(const std::string& text, float scale)
{
	return getTextWidth(text, scale);
}

void UI::textCentered(float y, const std::string& str, const Vector3& color, float scale)
{
	text((Game::instance->window_width - textWidth(str, scale)) * 0.5f, y, str, color, scale);
}

bool UI::button(float x, float y, float w, float h, const std::string& label)
{
	Vector2 mouse = Input::mouse_position;
	bool hover = mouse.x >= x && mouse.x <= x + w && mouse.y >= y && mouse.y <= y + h;
	rect(x, y, w, h, hover ? Vector4(0.95f, 0.55f, 0.15f, 0.95f) : Vector4(0.08f, 0.09f, 0.14f, 0.85f));
	rect(x, y + h - 3, w, 3, Vector4(0.95f, 0.55f, 0.15f, 1.0f));
	float scale = 2.0f;
	text(x + (w - textWidth(label, scale)) * 0.5f, y + (h - 7 * scale) * 0.5f, label, hover ? Vector3(0.05f, 0.05f, 0.08f) : Vector3(1, 1, 1), scale);

	bool clicked = hover && Input::wasMousePressed(SDL_BUTTON_LEFT);
	if (clicked)
		Audio::Play("data/sounds/confirm.wav", 0.6f);
	return clicked;
}

bool UI::buttonCentered(float y, float w, float h, const std::string& label)
{
	return button((Game::instance->window_width - w) * 0.5f, y, w, h, label);
}
