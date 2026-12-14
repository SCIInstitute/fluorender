/*
For more information, please see: http://software.sci.utah.edu

The MIT License

Copyright (c) 2026 Scientific Computing and Imaging Institute,
University of Utah.


Permission is hereby granted, free of charge, to any person obtaining a
copy of this software and associated documentation files (the "Software"),
to deal in the Software without restriction, including without limitation
the rights to use, copy, modify, merge, publish, distribute, sublicense,
and/or sell copies of the Software, and to permit persons to whom the
Software is furnished to do so, subject to the following conditions:

The above copyright notice and this permission notice shall be included
in all copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS
OR IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL
THE AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING
FROM, OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER
DEALINGS IN THE SOFTWARE.
*/

#include <GradientBackgroundRenderer.h>
#include <Global.h>
#include <Tokens.h>
#include <RenderView.h>
#include <Color.h>
#include <ShaderProgram.h>
#include <ImgShader.h>
#include <VertexArray.h>

using namespace flrd;

void GradientBackgroundRenderer::render()
{
	auto view = context_->view.lock();
	if (!view)
		return;

	//define colors
	fluo::Color color1, color2;
	auto bg_color = view->GetBackgroundColor();
	fluo::HSVColor hsv_color1(bg_color);
	if (hsv_color1.val() > 0.5)
	{
		if (hsv_color1.sat() > 0.3)
		{
			color1 = fluo::Color(fluo::HSVColor(hsv_color1.hue(),
				hsv_color1.sat() * 0.1,
				std::min(hsv_color1.val() + 0.3, 1.0)));
			color2 = fluo::Color(fluo::HSVColor(hsv_color1.hue(),
				hsv_color1.sat() * 0.3,
				std::min(hsv_color1.val() + 0.1, 1.0)));
		}
		else
		{
			color1 = fluo::Color(fluo::HSVColor(hsv_color1.hue(),
				hsv_color1.sat() * 0.1,
				std::max(hsv_color1.val() - 0.6, 0.0)));
			color2 = fluo::Color(fluo::HSVColor(hsv_color1.hue(),
				hsv_color1.sat() * 0.3,
				std::max(hsv_color1.val() - 0.5, 0.0)));
		}
	}
	else
	{
		color1 = fluo::Color(fluo::HSVColor(hsv_color1.hue(),
			hsv_color1.sat() * 0.1,
			std::min(hsv_color1.val() + 0.7, 1.0)));
		color2 = fluo::Color(fluo::HSVColor(hsv_color1.hue(),
			hsv_color1.sat() * 0.3,
			std::min(hsv_color1.val() + 0.2, 1.0)));
	}

	//compute horizon
	auto mv_mat = view->GetModelView();
	glm::mat4 view_mat = glm::inverse(mv_mat);

	// Extract camera axes from the view matrix
	glm::vec3 cam_right = glm::normalize(glm::vec3(view_mat[0])); // X axis
	glm::vec3 cam_up = glm::normalize(glm::vec3(view_mat[1])); // Y axis
	glm::vec3 cam_forward = glm::normalize(glm::vec3(view_mat[2])); // Z axis

	//ndc transformation
	float horizon = 0.3f;
	float band_width = 0.1f;
	float r = 3.0f; // radius to fully enclose cube
	auto rsize = view->GetRenderSize();
	float aspect = static_cast<float>(rsize.w()) /
		static_cast<float>(rsize.h());
	double v0, v1, v2, v3, vc;//min angle, band 1, band 2, max value
	auto compute_angle =
		[&cam_right, &cam_up, &cam_forward,
		&r, &aspect, &horizon, &band_width]
		(const glm::vec2& tc)
		{
			glm::vec2 ndc = 2.0f * tc - glm::vec2(1.0f);
			ndc.x *= aspect; // Adjust for aspect ratio
			ndc.y += r * horizon * 0.2f; // Adjust for horizon
			glm::vec3 origin = ndc.x * cam_right + ndc.y * cam_up;
			glm::vec3 dir = -glm::normalize(cam_forward);
			glm::vec3 hit = origin + r * dir;
			return glm::degrees(glm::atan(hit.y, glm::length(glm::vec2(hit.x, hit.z))));
		};
	v0 = compute_angle(glm::vec2(0.0, 0.0));
	v1 = compute_angle(glm::vec2(1.0, 0.0));
	v2 = compute_angle(glm::vec2(1.0, 1.0));
	v3 = compute_angle(glm::vec2(0.0, 1.0));
	vc = compute_angle(glm::vec2(0.5, 0.5));
	double mind = std::min({ v0, v1, v2, v3, vc });
	double maxd = std::max({ v0, v1, v2, v3, vc });
	v0 = mind;
	v1 = mind + (horizon - band_width) * (maxd - mind);
	v2 = mind + (horizon + band_width) * (maxd - mind);
	v3 = maxd;

	//set up shader
	auto shader = glbin_shader_manager.shader(gstImgShader,
		flvr::ShaderParams::Img(IMG_SHDR_GRADIENT_BACKGROUND, 0));
	assert(shader);
	shader->bind();

	shader->setLocalParam(0, bg_color.r(), bg_color.g(), bg_color.b(), 1.0);
	shader->setLocalParam(1, color1.r(), color1.g(), color1.b(), 1.0);
	shader->setLocalParam(2, color2.r(), color2.g(), color2.b(), 1.0);
	shader->setLocalParam(3, v0, v1, v2, v3);
	shader->setLocalParam(4, cam_right.x, cam_right.y, cam_right.z, r);
	shader->setLocalParam(5, cam_up.x, cam_up.y, cam_up.z, aspect);
	shader->setLocalParam(6, cam_forward.x, cam_forward.y, cam_forward.z, horizon);

	//draw
	DrawViewQuad();

	//restore
	shader->unbind();
}

void GradientBackgroundRenderer::DrawViewQuad()
{
	auto quad_va =
		glbin_vertex_array_manager.vertex_array(flvr::VAType::VA_Norm_Square);
	assert(quad_va);
	quad_va->draw();
}