/*  Immediate mode GUI: 2D quads, text and mouse buttons drawn with an orthographic camera in pixels.
*/
#pragma once

#include <string>
#include "framework/framework.h"

namespace UI
{
	void begin();	//2D state: pixel coordinates, no depth test, alpha blending
	void end();

	void rect(float x, float y, float w, float h, const Vector4& color);
	void text(float x, float y, const std::string& text, const Vector3& color = Vector3(1, 1, 1), float scale = 2.0f);
	void textCentered(float y, const std::string& text, const Vector3& color = Vector3(1, 1, 1), float scale = 2.0f);
	float textWidth(const std::string& text, float scale);

	//draws a button and returns true the frame it gets clicked
	bool button(float x, float y, float w, float h, const std::string& label);
	bool buttonCentered(float y, float w, float h, const std::string& label);
}
