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

#include <ScaleBarRenderer.h>
#include <Global.h>
#include <Tokens.h>
#include <RenderView.h>
#include <VertexArray.h>
#include <MainSettings.h>
#include <TextRenderer.h>
#include <RendererFactory.h>
#include <MovieMaker.h>
#include <ShaderProgram.h>
#include <ImgShader.h>
#include <FontGlyph.h>

using namespace flrd;

void ScaleBarRenderer::render()
{
	auto view = context_->view.lock();
	if (!view)
		return;
	auto base = glbin_renderer_factory.getOrCreate(gstTextRenderer);
	auto text_renderer = std::dynamic_pointer_cast<TextRenderer>(base);
	if (!text_renderer)
		return;
	auto text_context = std::dynamic_pointer_cast<TextRenderContext>(text_renderer->getContext());
	if (!text_context)
		return;

	auto va_scale_bar =
		glbin_vertex_array_manager.vertex_array(flvr::VAType::VA_Scale_Bar);
	assert(va_scale_bar);

	bool draw_text = view->GetScalebarDisp() > 1;

	auto rsize = view->GetRenderSize();
	int nx = rsize.w();
	int ny = rsize.h();
	float sb_x, sb_y, sb_w, sb_h;
	float sx, sy;
	sx = static_cast<float>(2.0 / nx);
	sy = static_cast<float>(2.0 / ny);
	float px, py, ph;
	glm::mat4 proj_mat = glm::ortho(0.0f, 1.0f, 0.0f, 1.0f);
	float len = static_cast<float>(
		view->GetScaleBarLen() /
		(view->GetOrthoRight() -
		view->GetOrthoLeft()));
	sb_w = len * nx;
	sb_h = static_cast<float>(glbin_settings.m_line_width * 3);
	text_context->text = view->GetScaleBarText();
	float textlen = text_renderer->predict_length();
	fluo::Color text_color = view->GetTextColor();
	float font_height = 0;
	if (draw_text)
		font_height = static_cast<float>(glbin_font_glyph_manager.get_size() + 3.0);

	std::vector<std::pair<unsigned int, double>> params;
	if (view->GetDrawCropFrame())
	{
		float framex = static_cast<float>(glbin_moviemaker.GetCropX());
		float framey = static_cast<float>(glbin_moviemaker.GetCropY());
		float framew = static_cast<float>(glbin_moviemaker.GetCropW());
		float frameh = static_cast<float>(glbin_moviemaker.GetCropH());
		if (view->GetEnlarge())
		{
			double scale = view->GetEnlargeScale();
			framew *= static_cast<float>(scale);
			frameh *= static_cast<float>(scale);
			framex *= static_cast<float>(scale);
			framey *= static_cast<float>(scale);
		}
		switch (glbin_moviemaker.GetScalebarPos())
		{
		case 0:
			sb_x = framex + glbin_moviemaker.GetScalebarX() + sb_w;
			sb_y = framey + frameh - glbin_moviemaker.GetScalebarY() - 1.1f * font_height;
			break;
		case 1:
			sb_x = framex + framew - glbin_moviemaker.GetScalebarX();
			sb_y = framey + frameh - glbin_moviemaker.GetScalebarY() - 1.1f * font_height;
			break;
		case 2:
			sb_x = framex + glbin_moviemaker.GetScalebarX() + sb_w;
			sb_y = framey + glbin_moviemaker.GetScalebarY() + sb_h;
			break;
		case 3:
		default:
			sb_x = framex + framew - glbin_moviemaker.GetScalebarX();
			sb_y = framey + glbin_moviemaker.GetScalebarY() + sb_h;
			break;
		}
	}
	else
	{
		sb_x = static_cast<float>(nx - 20);
		sb_y = 20;
	}
	px = sb_x / nx;
	py = sb_y / ny;
	ph = sb_h / ny;
	if (view->GetEnlarge())
		ph *= static_cast<float>(view->GetEnlargeScale());
	params.push_back(std::pair<unsigned int, double>(0, px));
	params.push_back(std::pair<unsigned int, double>(1, py));
	params.push_back(std::pair<unsigned int, double>(2, len));
	params.push_back(std::pair<unsigned int, double>(3, ph));

	if (draw_text)
	{
		px = sb_x - 0.5f * (sb_w + textlen + nx);
		py = sb_y + 0.5f * font_height - ny / 2.0f;
		text_context->color = text_color;
		text_context->x = px * sx;
		text_context->y = py * sy;
		text_context->sx = sx;
		text_context->sy = sy;
		text_renderer->render();
	}

	auto shader =
		glbin_shader_manager.shader(gstImgShader,
			flvr::ShaderParams::Img(IMG_SHDR_DRAW_GEOMETRY, 0));
	assert(shader);
	shader->bind();

	shader->setLocalParamMatrix(0, glm::value_ptr(proj_mat));
	shader->setLocalParam(0, text_color.r(), text_color.g(), text_color.b(), 1.0);
	va_scale_bar->set_param(params);
	va_scale_bar->draw();

	shader->unbind();
}