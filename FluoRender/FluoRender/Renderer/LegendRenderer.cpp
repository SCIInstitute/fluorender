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

#include <LegendRenderer.h>
#include <Global.h>
#include <Tokens.h>
#include <RenderView.h>
#include <RendererFactory.h>
#include <TextRenderer.h>
#include <Moviemaker.h>
#include <VolumeData.h>
#include <MeshData.h>
#include <CurrentObjects.h>
#include <VertexArray.h>
#include <ShaderProgram.h>
#include <ImgShader.h>
#include <FontGlyph.h>

using namespace flrd;

void LegendRenderer::render()
{
	auto base = glbin_renderer_factory.getOrCreate(gstTextRenderer);
	text_renderer_ = std::dynamic_pointer_cast<TextRenderer>(base);
	if (!text_renderer_)
		return;
	auto context = std::dynamic_pointer_cast<TextRenderContext>(text_renderer_->getContext());
	if (!context)
		return;
	auto view = context_->view.lock();
	if (!view)
		return;

	float font_height =
		glbin_font_glyph_manager.get_size() + 3.0f;

	auto rsize = view->GetRenderSize();
	int nx = rsize.w();
	int ny = rsize.h();

	bool draw_frame = view->GetDrawCropFrame();

	float xoffset = static_cast<float>(glbin_moviemaker.GetScalebarX());
	float yoffset = static_cast<float>(glbin_moviemaker.GetScalebarY());
	if (draw_frame)
	{
		xoffset += glbin_moviemaker.GetCropX();
		yoffset += glbin_moviemaker.GetCropY();
		if (view->GetScalebarDisp())
			if (glbin_moviemaker.GetScalebarPos() == 2 ||
				glbin_moviemaker.GetScalebarPos() == 3)
				yoffset += font_height * 1.5f;
	}

	float length = 0;
	float name_len = 0;
	float gap_width = font_height * 1.5f;
	float w = static_cast<float>(glbin_moviemaker.GetCropW());
	int lines = 0;

	auto& vd_list = view->GetVolumeList();
	auto& md_list = view->GetMeshList();
	//first pass
	for (auto& it : vd_list)
	{
		auto vd = it.lock();
		if (vd && vd->GetLegend())
		{
			std::wstring vd_name = vd->GetName();
			context->text = vd_name;
			name_len = text_renderer_->predict_length() + font_height;
			length += name_len;
			if (length < float(draw_frame ? w : nx) - gap_width)
			{
				length += gap_width;
			}
			else
			{
				length = name_len + gap_width;
				lines++;
			}
		}
	}
	for (auto& it : md_list)
	{
		auto md = it.lock();
		if (md && md->GetLegend())
		{
			std::wstring md_name = md->GetName();
			context->text = md_name;
			name_len = text_renderer_->predict_length() + font_height;
			length += name_len;
			if (length < float(draw_frame ? w : nx) - gap_width)
			{
				length += gap_width;
			}
			else
			{
				length = name_len + gap_width;
				lines++;
			}
		}
	}

	//second pass
	int cur_line = 0;
	float xpos, ypos;
	length = 0.0;
	for (auto& it : vd_list)
	{
		auto vd = it.lock();
		if (vd && vd->GetLegend())
		{
			std::wstring vd_name = vd->GetName();
			xpos = length;
			context->text = vd_name;
			name_len = text_renderer_->predict_length() + font_height;
			length += name_len;
			if (length < double(draw_frame ? w : nx) - gap_width)
			{
				length += gap_width;
			}
			else
			{
				length = name_len + gap_width;
				xpos = 0.0;
				cur_line++;
			}
			bool highlighted = false;
			auto cur_vd = glbin_current.vol_data.lock();
			if (glbin_current.GetType() == 2 &&
				cur_vd &&
				cur_vd->GetName() == vd_name)
				highlighted = true;
			xpos += xoffset;
			ypos = ny - (lines - cur_line + 0.1f) * font_height - yoffset;
			draw_text(
				xpos, ypos, nx, ny,
				vd_name,
				vd->GetColor(),
				view->GetTextColor(),
				font_height, highlighted);
		}
	}
	for (auto& it : md_list)
	{
		auto md = it.lock();
		if (md && md->GetLegend())
		{
			std::wstring md_name = md->GetName();
			xpos = length;
			context->text = md_name;
			name_len = text_renderer_->predict_length() + font_height;
			length += name_len;
			if (length < double(draw_frame ? w : nx) - gap_width)
			{
				length += gap_width;
			}
			else
			{
				length = name_len + gap_width;
				xpos = 0.0;
				cur_line++;
			}
			bool highlighted = false;
			auto cur_md = glbin_current.mesh_data.lock();
			if (glbin_current.GetType() == 3 &&
				md &&
				md->GetName() == md_name)
				highlighted = true;
			xpos += xoffset;
			ypos = ny - (lines - cur_line + 0.1f) * font_height - yoffset;
			draw_text(
				xpos, ypos, nx, ny,
				md_name,
				md->GetColor(),
				view->GetTextColor(),
				font_height,
				highlighted);
		}
	}

	view->SetScaleBarHeight((lines + 1) * font_height);
}

void LegendRenderer::draw_text(
	double x, double y, int nx, int ny,
	const std::wstring& name,
	const fluo::Color& color,
	const fluo::Color& text_color,
	double font_height,
	bool hilighted)
{
	auto va_legend_squares =
		glbin_vertex_array_manager.vertex_array(flvr::VAType::VA_Legend_Squares);
	assert(va_legend_squares);

	float sx, sy;
	sx = static_cast<float>(2.0 / nx);
	sy = static_cast<float>(2.0 / ny);
	glm::mat4 proj_mat = glm::ortho(0.0f, float(nx), 0.0f, float(ny));

	auto shader = glbin_shader_manager.shader(gstImgShader,
		flvr::ShaderParams::Img(IMG_SHDR_DRAW_GEOMETRY, 0));
	assert(shader);
	shader->bind();

	shader->setLocalParamMatrix(0, glm::value_ptr(proj_mat));

	std::vector<std::pair<unsigned int, double>> params;
	params.push_back(std::pair<unsigned int, double>(0, x + 0.2 * font_height));
	params.push_back(std::pair<unsigned int, double>(1, ny - y + 0.2 * font_height));
	params.push_back(std::pair<unsigned int, double>(2, x + 0.8 * font_height));
	params.push_back(std::pair<unsigned int, double>(3, ny - y + 0.8 * font_height));
	va_legend_squares->set_param(params);
	va_legend_squares->draw_begin();
	shader->setLocalParam(0, text_color.r(), text_color.g(), text_color.b(), 1.0);
	va_legend_squares->draw_legend_square(0);
	shader->setLocalParam(0, color.r(), color.g(), color.b(), 1.0);
	va_legend_squares->draw_legend_square(1);
	va_legend_squares->draw_end();

	shader->unbind();

	float px1 = static_cast<float>(x + font_height - nx / 2.0);
	float py1 = static_cast<float>(ny / 2.0 - y + 0.25 * font_height);
	auto context = std::dynamic_pointer_cast<TextRenderContext>(text_renderer_->getContext());
	if (context)
	{
		context->text = name;
		context->color = text_color;
		context->x = px1 * sx;
		context->y = py1 * sy;
		context->sx = sx;
		context->sy = sy;
	}
	text_renderer_->render();
	if (hilighted)
	{
		px1 -= 0.5;
		py1 += 0.5;
		if (context)
		{
			context->color = color;
			context->x = px1 * sx;
			context->y = py1 * sy;
		}
		text_renderer_->render();
	}
}

