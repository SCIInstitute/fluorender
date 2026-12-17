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

#include <BrushOutlineRenderer.h>
#include <Global.h>
#include <Tokens.h>
#include <VolumeSelector.h>
#include <RenderView.h>
#include <Color.h>
#include <Framebuffer.h>
#include <RendererFactory.h>
#include <TextRenderer.h>
#include <ShaderProgram.h>
#include <ImgShader.h>
#include <VertexArray.h>

using namespace flrd;

void BrushOutlineRenderer::render()
{
	auto view = context_->view.lock();
	if (!view)
		return;

	double pressure = glbin_vol_selector.GetNormPress();
	auto rsize = view->GetRenderSize();
	int nx = rsize.w();
	int ny = rsize.h();
	float sx = static_cast<float>(2.0 / nx);
	float sy = static_cast<float>(2.0 / ny);
	int mx = view->GetMouseX();
	int my = view->GetMouseY();

	//draw the circles
	//set up the matrices
	glm::mat4 proj_mat;
	double cx, cy;
	if (glbin_vol_selector.GetBrushSizeData())
	{
		double l = view->GetOrthoLeft();
		double r = view->GetOrthoRight();
		double t = view->GetOrthoTop();
		double b = view->GetOrthoBottom();
		proj_mat = glm::ortho(
			float(l),
			float(r),
			float(t),
			float(b));
		cx = l + mx * (r - l) / nx;
		cy = b + my * (t - b) / ny;
	}
	else
	{
		proj_mat = glm::ortho(float(0), float(nx), float(0), float(ny));
		cx = mx;
		cy = ny - my;
	}

	//attributes
	auto base_buffer = glbin_framebuffer_manager.current();
	assert(base_buffer);
	flvr::FramebufferStateGuard fbg(*base_buffer);
	base_buffer->set_depth_test_enabled(false);
	base_buffer->apply_state();

	flrd::SelectMode sel_mode = glbin_vol_selector.GetSelectMode();

	fluo::Color text_color = view->GetTextColor();

	double br1 = glbin_vol_selector.GetBrushSize1();
	double br2 = glbin_vol_selector.GetBrushSize2();

	if (sel_mode == flrd::SelectMode::SingleSelect ||
		sel_mode == flrd::SelectMode::Append ||
		sel_mode == flrd::SelectMode::Segment ||
		sel_mode == flrd::SelectMode::Mesh)
	{
		br1 *= pressure;
		br2 *= pressure;
	}
	else if (sel_mode == flrd::SelectMode::Solid)
	{
		br1 *= pressure;
		br2 = -1.0;
	}
	else if (sel_mode == flrd::SelectMode::Eraser ||
		sel_mode == flrd::SelectMode::Diffuse)
	{
		br1 = -1.0;
		br2 *= pressure;
	}
	DrawBrushCircles(cx, cy, br1, br2, text_color, proj_mat);

	//draw text
	auto base = glbin_renderer_factory.getOrCreate(gstTextRenderer);
	auto text_renderer = std::dynamic_pointer_cast<TextRenderer>(base);
	if (!text_renderer)
		return;
	auto text_context = std::dynamic_pointer_cast<TextRenderContext>(text_renderer->getContext());
	if (!text_context)
		return;

	float cx2 = static_cast<float>(mx);
	float cy2 = static_cast<float>(ny - my);
	float px, py;
	px = static_cast<float>(cx2 - 7 - nx / 2.0);
	py = static_cast<float>(cy2 - 3 - ny / 2.0);
	std::wstring wstr;
	switch (sel_mode)
	{
	case flrd::SelectMode::SingleSelect:
		wstr = L"1";
		break;
	case flrd::SelectMode::Append:
	case flrd::SelectMode::Segment:
	case flrd::SelectMode::Mesh:
		wstr = L"+";
		break;
	case flrd::SelectMode::Eraser:
		wstr = L"-";
		break;
	case flrd::SelectMode::Diffuse:
		wstr = L"*";
		break;
	}
	text_context->text = wstr;
	text_context->color = text_color;
	text_context->x = px * sx;
	text_context->y = py * sy;
	text_context->sx = sx;
	text_context->sy = sy;
	text_renderer->render();
}

void BrushOutlineRenderer::DrawBrushCircles(double cx, double cy,
	double r1, double r2, fluo::Color& color, glm::mat4& matrix)
{
	auto shader = glbin_shader_manager.shader(gstImgShader,
		flvr::ShaderParams::Img(IMG_SHDR_DRAW_GEOMETRY, 0));
	assert(shader);
	shader->bind();

	shader->setLocalParam(0, color.r(), color.g(), color.b(), 1.0);
	//apply translate first
	glm::mat4 mat0 = matrix * glm::translate(
		glm::mat4(1), glm::vec3(cx, cy, 0.0));
	shader->setLocalParamMatrix(0, glm::value_ptr(mat0));

	auto va_circles =
		glbin_vertex_array_manager.vertex_array(flvr::VAType::VA_Brush_Circles);
	assert(va_circles);
	//set parameters
	std::vector<std::pair<unsigned int, double>> params;
	params.push_back(std::pair<unsigned int, double>(0, r1));
	params.push_back(std::pair<unsigned int, double>(1, r2));
	params.push_back(std::pair<unsigned int, double>(2, 60.0));
	va_circles->set_param(params);
	va_circles->draw();

	shader->unbind();
}

