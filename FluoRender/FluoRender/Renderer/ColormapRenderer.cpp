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

#include <ColormapRenderer.h>
#include <Global.h>
#include <Tokens.h>
#include <RenderView.h>
#include <VolumeData.h>
#include <ShaderProgram.h>
#include <FontGlyph.h>
#include <MovieMaker.h>
#include <RendererFactory.h>
#include <TextRenderer.h>
#include <ImgShader.h>
#include <VertexArray.h>

using namespace flrd;

void ColormapRenderer::render()
{
	auto view = context_->view.lock();
	if (!view)
		return;

	auto cur_vd = view->GetCurrentVolume();
	if (!cur_vd)
		return;
	if (cur_vd->GetMainColorMode() != flvr::ColorMode::Colormap)
		return;

	auto base = glbin_renderer_factory.getOrCreate(gstTextRenderer);
	auto text_renderer = std::dynamic_pointer_cast<TextRenderer>(base);
	if (!text_renderer)
		return;
	auto text_context = std::dynamic_pointer_cast<TextRenderContext>(text_renderer->getContext());
	if (!text_context)
		return;

	double max_val = 255.0;
	bool enable_alpha = false;

	double low, high;
	cur_vd->GetColormapValues(low, high);
	m_value_2 = low;
	m_value_6 = high;
	m_value_4 = (low + high) / 2.0;
	m_value_3 = (low + m_value_4) / 2.0;
	m_value_5 = (m_value_4 + high) / 2.0;
	max_val = cur_vd->GetMaxValue();
	enable_alpha = cur_vd->GetAlphaEnable();
	SetColormapColors(
		cur_vd->GetColormap(),
		cur_vd->GetColor(),
		cur_vd->GetMaskColor(),
		cur_vd->GetColormapInv());

	float offset = 0;
	if (view->GetDrawLegend())
		offset = static_cast<float>(glbin_font_glyph_manager.get_size() + 3.0);

	auto rsize = view->GetRenderSize();
	int nx = rsize.w();
	int ny = rsize.h();
	float sx, sy;//normalized size
	sx = static_cast<float>(2.0 / nx);
	sy = static_cast<float>(2.0 / ny);
	float px, py, ph, pw;//normalized pos
	float cmx, cmy, cmw, cmh;//pixel pos and size
	cmw = 40;
	float txx, txy;//pixel pos of text
	bool enlarge = view->GetEnlarge();
	double enlarge_scale = view->GetEnlargeScale();

	std::wstring wstr;
	std::vector<float> vertex;
	vertex.reserve(98);
	//draw colormap
	if (view->GetDrawCropFrame())
	{
		float framex = static_cast<float>(glbin_moviemaker.GetCropX());
		float framey = static_cast<float>(glbin_moviemaker.GetCropY());
		float framew = static_cast<float>(glbin_moviemaker.GetCropW());
		float frameh = static_cast<float>(glbin_moviemaker.GetCropH());
		if (enlarge)
		{
			framew *= static_cast<float>(enlarge_scale);
			frameh *= static_cast<float>(enlarge_scale);
			framex *= static_cast<float>(enlarge_scale);
			framey *= static_cast<float>(enlarge_scale);
		}
		wstr = std::to_wstring(88);
		text_context->text = wstr;
		float textlen =
			text_renderer->predict_length();

		switch (glbin_moviemaker.GetScalebarPos())
		{
		case 0:
		case 2:
			cmx = framex + framew - glbin_moviemaker.GetScalebarX() - cmw;
			cmy = framey + 20 + glbin_moviemaker.GetScalebarY() + offset;
			txx = cmx - cmw;
			break;
		case 1:
		case 3:
		default:
			cmx = framex + glbin_moviemaker.GetScalebarX();
			cmy = framey + 20 + glbin_moviemaker.GetScalebarY() + offset;
			txx = cmx + cmw;
			break;
		}
		cmh = frameh > 300 ? 300 : frameh - 40 - glbin_moviemaker.GetScalebarY() - offset;
		cmh = std::max(cmh, 40.0f);
		txy = cmy;
	}
	else
	{
		cmx = 20;
		cmy = 20 + offset;
		cmh = static_cast<float>(std::min(ny, 300));
		txx = cmx + cmw;
		txy = cmy;
	}

	if (view->GetColormapDisp() > 1)
	{
		fluo::Color text_color = view->GetTextColor();
		double minv, maxv;
		cur_vd->GetColormapRange(minv, maxv);
		int pres = (maxv - minv) < 10 ? 3 : 0;

		auto to_wstring = [](double value, int precision = 0) {
			std::wostringstream oss;
			oss.precision(precision);
			oss << std::fixed << (precision ? value : std::round(value));
			return oss.str();
			};

		text_context->sx = sx;
		text_context->sy = sy;
		text_context->color = text_color;

		px = static_cast<float>(txx - nx / 2.0);
		//value 1
		py = static_cast<float>(txy - ny / 2.0);
		wstr = to_wstring(minv, pres);
		text_context->text = wstr;
		text_context->x = px * sx;
		text_context->y = py * sy;
		text_renderer->render();
		//value 2
		py = static_cast<float>(txy + cmh * m_value_2 - ny / 2.0);
		wstr = to_wstring(m_value_2 * (maxv - minv) + minv, pres);
		text_context->text = wstr;
		text_context->x = px * sx;
		text_context->y = py * sy;
		text_renderer->render();
		//value 4
		py = static_cast<float>(txy + cmh * m_value_4 - ny / 2.0);
		wstr = to_wstring(m_value_4 * (maxv - minv) + minv, pres);
		text_context->text = wstr;
		text_context->x = px * sx;
		text_context->y = py * sy;
		text_renderer->render();
		//value 6
		py = static_cast<float>(txy + cmh * m_value_6 - ny / 2.0);
		wstr = to_wstring(m_value_6 * (maxv - minv) + minv, pres);
		text_context->text = wstr;
		text_context->x = px * sx;
		text_context->y = py * sy;
		text_renderer->render();
		//value 7
		py = static_cast<float>(txy + cmh - ny / 2.0);
		wstr = to_wstring(maxv, pres);
		text_context->text = wstr;
		text_context->x = px * sx;
		text_context->y = py * sy;
		text_renderer->render();
	}

	px = cmx / nx;
	py = cmy / ny;
	pw = cmw / nx;
	ph = cmh / ny;
	if (enlarge)
	{
		pw *= static_cast<float>(enlarge_scale);
		ph *= static_cast<float>(enlarge_scale);
	}
	vertex.push_back(static_cast<float>(px));				vertex.push_back(static_cast<float>(py));					vertex.push_back(0.0f);
	vertex.push_back(static_cast<float>(m_color_1.r()));	vertex.push_back(static_cast<float>(m_color_1.g()));		vertex.push_back(static_cast<float>(m_color_1.b())); vertex.push_back(enable_alpha ? 0.0f : 1.0f);
	vertex.push_back(static_cast<float>(px + pw));			vertex.push_back(static_cast<float>(py));					vertex.push_back(0.0f);
	vertex.push_back(static_cast<float>(m_color_1.r()));	vertex.push_back(static_cast<float>(m_color_1.g()));		vertex.push_back(static_cast<float>(m_color_1.b())); vertex.push_back(enable_alpha ? 0.0f : 1.0f);
	vertex.push_back(static_cast<float>(px));				vertex.push_back(static_cast<float>(py + ph * m_value_2));	vertex.push_back(0.0f);
	vertex.push_back(static_cast<float>(m_color_2.r()));	vertex.push_back(static_cast<float>(m_color_2.g()));		vertex.push_back(static_cast<float>(m_color_2.b())); vertex.push_back(enable_alpha ? static_cast<float>(m_value_2) : 1.0f);
	vertex.push_back(static_cast<float>(px + pw));			vertex.push_back(static_cast<float>(py + ph * m_value_2));	vertex.push_back(0.0f);
	vertex.push_back(static_cast<float>(m_color_2.r()));	vertex.push_back(static_cast<float>(m_color_2.g()));		vertex.push_back(static_cast<float>(m_color_2.b())); vertex.push_back(enable_alpha ? static_cast<float>(m_value_2) : 1.0f);
	vertex.push_back(static_cast<float>(px));				vertex.push_back(static_cast<float>(py + ph * m_value_3));	vertex.push_back(0.0f);
	vertex.push_back(static_cast<float>(m_color_3.r()));	vertex.push_back(static_cast<float>(m_color_3.g()));		vertex.push_back(static_cast<float>(m_color_3.b())); vertex.push_back(enable_alpha ? static_cast<float>(m_value_3) : 1.0f);
	vertex.push_back(static_cast<float>(px + pw));			vertex.push_back(static_cast<float>(py + ph * m_value_3));	vertex.push_back(0.0f);
	vertex.push_back(static_cast<float>(m_color_3.r()));	vertex.push_back(static_cast<float>(m_color_3.g()));		vertex.push_back(static_cast<float>(m_color_3.b())); vertex.push_back(enable_alpha ? static_cast<float>(m_value_3) : 1.0f);
	vertex.push_back(static_cast<float>(px));				vertex.push_back(static_cast<float>(py + ph * m_value_4));	vertex.push_back(0.0f);
	vertex.push_back(static_cast<float>(m_color_4.r()));	vertex.push_back(static_cast<float>(m_color_4.g()));		vertex.push_back(static_cast<float>(m_color_4.b())); vertex.push_back(enable_alpha ? static_cast<float>(m_value_4) : 1.0f);
	vertex.push_back(static_cast<float>(px + pw));			vertex.push_back(static_cast<float>(py + ph * m_value_4));	vertex.push_back(0.0f);
	vertex.push_back(static_cast<float>(m_color_4.r()));	vertex.push_back(static_cast<float>(m_color_4.g()));		vertex.push_back(static_cast<float>(m_color_4.b())); vertex.push_back(enable_alpha ? static_cast<float>(m_value_4) : 1.0f);
	vertex.push_back(static_cast<float>(px));				vertex.push_back(static_cast<float>(py + ph * m_value_5));	vertex.push_back(0.0f);
	vertex.push_back(static_cast<float>(m_color_5.r()));	vertex.push_back(static_cast<float>(m_color_5.g()));		vertex.push_back(static_cast<float>(m_color_5.b())); vertex.push_back(enable_alpha ? static_cast<float>(m_value_5) : 1.0f);
	vertex.push_back(static_cast<float>(px + pw));			vertex.push_back(static_cast<float>(py + ph * m_value_5));	vertex.push_back(0.0f);
	vertex.push_back(static_cast<float>(m_color_5.r()));	vertex.push_back(static_cast<float>(m_color_5.g()));		vertex.push_back(static_cast<float>(m_color_5.b())); vertex.push_back(enable_alpha ? static_cast<float>(m_value_5) : 1.0f);
	vertex.push_back(static_cast<float>(px));				vertex.push_back(static_cast<float>(py + ph * m_value_6));	vertex.push_back(0.0f);
	vertex.push_back(static_cast<float>(m_color_6.r()));	vertex.push_back(static_cast<float>(m_color_6.g()));		vertex.push_back(static_cast<float>(m_color_6.b())); vertex.push_back(enable_alpha ? static_cast<float>(m_value_6) : 1.0f);
	vertex.push_back(static_cast<float>(px + pw));			vertex.push_back(static_cast<float>(py + ph * m_value_6));	vertex.push_back(0.0f);
	vertex.push_back(static_cast<float>(m_color_6.r()));	vertex.push_back(static_cast<float>(m_color_6.g()));		vertex.push_back(static_cast<float>(m_color_6.b())); vertex.push_back(enable_alpha ? static_cast<float>(m_value_6) : 1.0f);
	vertex.push_back(static_cast<float>(px));				vertex.push_back(static_cast<float>(py + ph));				vertex.push_back(0.0f);
	vertex.push_back(static_cast<float>(m_color_7.r()));	vertex.push_back(static_cast<float>(m_color_7.g()));		vertex.push_back(static_cast<float>(m_color_7.b())); vertex.push_back(1.0f);
	vertex.push_back(static_cast<float>(px + pw));			vertex.push_back(static_cast<float>(py + ph));				vertex.push_back(0.0f);
	vertex.push_back(static_cast<float>(m_color_7.r()));	vertex.push_back(static_cast<float>(m_color_7.g()));		vertex.push_back(static_cast<float>(m_color_7.b())); vertex.push_back(1.0f);

	auto shader = glbin_shader_manager.shader(gstImgShader,
		flvr::ShaderParams::Img(IMG_SHDR_DRAW_GEOMETRY_COLOR4, 0));
	assert(shader);
	shader->bind();

	glm::mat4 proj_mat = glm::ortho(0.0f, 1.0f, 0.0f, 1.0f);
	shader->setLocalParamMatrix(0, glm::value_ptr(proj_mat));

	auto va_colormap =
		glbin_vertex_array_manager.vertex_array(flvr::VAType::VA_Color_Map);
	assert(va_colormap);
	va_colormap->set_param(vertex);
	va_colormap->draw();

	shader->unbind();
}

void ColormapRenderer::SetColormapColors(int colormap, const fluo::Color& c1, const fluo::Color& c2, double inv)
{
	switch (colormap)
	{
	case 0://rainbow
		if (inv > 0.0)
		{
			m_color_1 = fluo::Color(0.0, 0.0, 1.0);
			m_color_2 = fluo::Color(0.0, 0.0, 1.0);
			m_color_3 = fluo::Color(0.0, 1.0, 1.0);
			m_color_4 = fluo::Color(0.0, 1.0, 0.0);
			m_color_5 = fluo::Color(1.0, 1.0, 0.0);
			m_color_6 = fluo::Color(1.0, 0.0, 0.0);
			m_color_7 = fluo::Color(1.0, 0.0, 0.0);
		}
		else
		{
			m_color_1 = fluo::Color(1.0, 0.0, 0.0);
			m_color_2 = fluo::Color(1.0, 0.0, 0.0);
			m_color_3 = fluo::Color(1.0, 1.0, 0.0);
			m_color_4 = fluo::Color(0.0, 1.0, 0.0);
			m_color_5 = fluo::Color(0.0, 1.0, 1.0);
			m_color_6 = fluo::Color(0.0, 0.0, 1.0);
			m_color_7 = fluo::Color(0.0, 0.0, 1.0);
		}
		break;
	case 1://primary secondary
		if (inv > 0.0)
		{
			m_color_1 = c2;
			m_color_2 = c2;
			m_color_3 = c2 * 0.75 + c1 * 0.25;
			m_color_4 = (c1 + c2) * 0.5;
			m_color_5 = c1 * 0.75 + c2 * 0.25;
			m_color_6 = c1;
			m_color_7 = c1;
		}
		else
		{
			m_color_1 = c1;
			m_color_2 = c1;
			m_color_3 = c1 * 0.75 + c2 * 0.25;
			m_color_4 = (c1 + c2) * 0.5;
			m_color_5 = c2 * 0.75 + c1 * 0.25;
			m_color_6 = c2;
			m_color_7 = c2;
		}
		break;
	case 2://hot
		if (inv > 0.0)
		{
			m_color_1 = fluo::Color(0.0, 0.0, 0.0);
			m_color_2 = fluo::Color(0.0, 0.0, 0.0);
			m_color_3 = fluo::Color(0.5, 0.0, 0.0);
			m_color_4 = fluo::Color(1.0, 0.0, 0.0);
			m_color_5 = fluo::Color(1.0, 1.0, 0.0);
			m_color_6 = fluo::Color(1.0, 1.0, 1.0);
			m_color_7 = fluo::Color(1.0, 1.0, 1.0);
		}
		else
		{
			m_color_1 = fluo::Color(1.0, 1.0, 1.0);
			m_color_2 = fluo::Color(1.0, 1.0, 1.0);
			m_color_3 = fluo::Color(1.0, 1.0, 0.0);
			m_color_4 = fluo::Color(1.0, 0.0, 0.0);
			m_color_5 = fluo::Color(0.5, 0.0, 0.0);
			m_color_6 = fluo::Color(0.0, 0.0, 0.0);
			m_color_7 = fluo::Color(0.0, 0.0, 0.0);
		}
		break;
	case 3://cool
		if (inv > 0.0)
		{
			m_color_1 = fluo::Color(0.0, 1.0, 1.0);
			m_color_2 = fluo::Color(0.0, 1.0, 1.0);
			m_color_3 = fluo::Color(0.25, 0.75, 1.0);
			m_color_4 = fluo::Color(0.5, 0.5, 1.0);
			m_color_5 = fluo::Color(0.75, 0.25, 1.0);
			m_color_6 = fluo::Color(1.0, 0.0, 1.0);
			m_color_7 = fluo::Color(1.0, 0.0, 1.0);
		}
		else
		{
			m_color_1 = fluo::Color(1.0, 0.0, 1.0);
			m_color_2 = fluo::Color(1.0, 0.0, 1.0);
			m_color_3 = fluo::Color(0.75, 0.25, 1.0);
			m_color_4 = fluo::Color(0.5, 0.5, 1.0);
			m_color_5 = fluo::Color(0.25, 0.75, 1.0);
			m_color_6 = fluo::Color(0.0, 1.0, 1.0);
			m_color_7 = fluo::Color(0.0, 1.0, 1.0);
		}
		break;
	case 4://diverging
		if (inv > 0.0)
		{
			m_color_1 = fluo::Color(0.25, 0.3, 0.75);
			m_color_2 = fluo::Color(0.25, 0.3, 0.75);
			m_color_3 = fluo::Color(0.475, 0.5, 0.725);
			m_color_4 = fluo::Color(0.7, 0.7, 0.7);
			m_color_5 = fluo::Color(0.7, 0.35, 0.425);
			m_color_6 = fluo::Color(0.7, 0.0, 0.15);
			m_color_7 = fluo::Color(0.7, 0.0, 0.15);
		}
		else
		{
			m_color_1 = fluo::Color(0.7, 0.0, 0.15);
			m_color_2 = fluo::Color(0.7, 0.0, 0.15);
			m_color_3 = fluo::Color(0.7, 0.35, 0.425);
			m_color_4 = fluo::Color(0.7, 0.7, 0.7);
			m_color_5 = fluo::Color(0.475, 0.5, 0.725);
			m_color_6 = fluo::Color(0.25, 0.3, 0.75);
			m_color_7 = fluo::Color(0.25, 0.3, 0.75);
		}
		break;
	case 5://monochrome
		if (inv > 0.0)
		{
			m_color_1 = fluo::Color(0.0, 0.0, 0.0);
			m_color_2 = fluo::Color(0.0, 0.0, 0.0);
			m_color_3 = fluo::Color(0.25, 0.25, 0.25);
			m_color_4 = fluo::Color(0.5, 0.5, 0.5);
			m_color_5 = fluo::Color(0.75, 0.75, 0.75);
			m_color_6 = fluo::Color(1.0, 1.0, 1.0);
			m_color_7 = fluo::Color(1.0, 1.0, 1.0);
		}
		else
		{
			m_color_1 = fluo::Color(1.0, 1.0, 1.0);
			m_color_2 = fluo::Color(1.0, 1.0, 1.0);
			m_color_3 = fluo::Color(0.75, 0.75, 0.75);
			m_color_4 = fluo::Color(0.5, 0.5, 0.5);
			m_color_5 = fluo::Color(0.25, 0.25, 0.25);
			m_color_6 = fluo::Color(0.0, 0.0, 0.0);
			m_color_7 = fluo::Color(0.0, 0.0, 0.0);
		}
		break;
	case 6://high-key
		if (inv > 0.0)
		{
			m_color_1 = fluo::Color(1.0, 1.0, 1.0);
			m_color_2 = fluo::Color(1.0, 1.0, 1.0);
			m_color_3 = c1 * 0.25 + fluo::Color(1.0, 1.0, 1.0) * 0.75;
			m_color_4 = (c1 + fluo::Color(1.0, 1.0, 1.0)) * 0.5;
			m_color_5 = c1 * 0.75 + fluo::Color(1.0, 1.0, 1.0) * 0.25;
			m_color_6 = c1;
			m_color_7 = c1;
		}
		else
		{
			m_color_1 = c1;
			m_color_2 = c1;
			m_color_3 = c1 * 0.75 + fluo::Color(1.0, 1.0, 1.0) * 0.25;
			m_color_4 = (c1 + fluo::Color(1.0, 1.0, 1.0)) * 0.5;
			m_color_5 = c1 * 0.25 + fluo::Color(1.0, 1.0, 1.0) * 0.75;
			m_color_6 = fluo::Color(1.0, 1.0, 1.0);
			m_color_7 = fluo::Color(1.0, 1.0, 1.0);
		}
		break;
	case 7://low-key
		if (inv > 0.0)
		{
			m_color_1 = c1;
			m_color_2 = c1;
			m_color_3 = c1 * (0.025 + 0.75);
			m_color_4 = c1 * 0.55;
			m_color_5 = c1 * (0.075 + 0.25);
			m_color_6 = c1 * 0.1;
			m_color_7 = c1 * 0.1;
		}
		else
		{
			m_color_1 = c1 * 0.1;
			m_color_2 = c1 * 0.1;
			m_color_3 = c1 * (0.075 + 0.25);
			m_color_4 = c1 * 0.55;
			m_color_5 = c1 * (0.025 + 0.75);
			m_color_6 = c1;
			m_color_7 = c1;
		}
		break;
	case 8://high transparency
		if (inv > 0.0)
		{
			m_color_1 = fluo::Color(0.0, 0.0, 0.0);
			m_color_2 = fluo::Color(0.0, 0.0, 0.0);
			m_color_3 = c1 * 0.25 + fluo::Color(0.0, 0.0, 0.0) * 0.75;
			m_color_4 = c1 * 0.5 + fluo::Color(0.0, 0.0, 0.0) * 0.5;
			m_color_5 = c1 * 0.75 + fluo::Color(0.0, 0.0, 0.0) * 0.25;
			m_color_6 = c1;
			m_color_7 = c1;
		}
		else
		{
			m_color_1 = c1;
			m_color_2 = c1;
			m_color_3 = c1 * 0.75 + fluo::Color(0.0, 0.0, 0.0) * 0.25;
			m_color_4 = c1 * 0.5 + fluo::Color(0.0, 0.0, 0.0) * 0.5;
			m_color_5 = c1 * 0.25 + fluo::Color(0.0, 0.0, 0.0) * 0.75;
			m_color_6 = fluo::Color(0.0, 0.0, 0.0);
			m_color_7 = fluo::Color(0.0, 0.0, 0.0);
		}
		break;
	}
}

