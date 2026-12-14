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
#include <RenderView.h>

using namespace flrd;

void ColormapRenderer::render()
{
	auto view = context_->view.lock();
	if (!view)
		return;

	auto cur_vd = m_cur_vol.lock();
	if (!cur_vd)
		return;
	if (cur_vd->GetMainColorMode() != flvr::ColorMode::Colormap)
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
	if (m_draw_legend)
		offset = static_cast<float>(glbin_text_tex_manager.get_size() + 3.0);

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

	std::wstring wstr;
	std::vector<float> vertex;
	vertex.reserve(98);
	//draw colormap
	if (m_draw_frame)
	{
		float framex = static_cast<float>(glbin_moviemaker.GetCropX());
		float framey = static_cast<float>(glbin_moviemaker.GetCropY());
		float framew = static_cast<float>(glbin_moviemaker.GetCropW());
		float frameh = static_cast<float>(glbin_moviemaker.GetCropH());
		if (m_enlarge)
		{
			framew *= static_cast<float>(m_enlarge_scale);
			frameh *= static_cast<float>(m_enlarge_scale);
			framex *= static_cast<float>(m_enlarge_scale);
			framey *= static_cast<float>(m_enlarge_scale);
		}
		wstr = std::to_wstring(88);
		float textlen =
			m_text_renderer->render_text_length(wstr);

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

	if (m_colormap_disp > 1)
	{
		fluo::Color text_color = GetTextColor();
		double minv, maxv;
		cur_vd->GetColormapRange(minv, maxv);
		int pres = (maxv - minv) < 10 ? 3 : 0;

		auto to_wstring = [](double value, int precision = 0) {
			std::wostringstream oss;
			oss.precision(precision);
			oss << std::fixed << (precision ? value : std::round(value));
			return oss.str();
			};

		px = static_cast<float>(txx - nx / 2.0);
		//value 1
		py = static_cast<float>(txy - ny / 2.0);
		wstr = to_wstring(minv, pres);
		m_text_renderer->render_text(
			wstr, text_color,
			px * sx, py * sy, sx, sy);
		//value 2
		py = static_cast<float>(txy + cmh * m_value_2 - ny / 2.0);
		wstr = to_wstring(m_value_2 * (maxv - minv) + minv, pres);
		m_text_renderer->render_text(
			wstr, text_color,
			px * sx, py * sy, sx, sy);
		//value 4
		py = static_cast<float>(txy + cmh * m_value_4 - ny / 2.0);
		wstr = to_wstring(m_value_4 * (maxv - minv) + minv, pres);
		m_text_renderer->render_text(
			wstr, text_color,
			px * sx, py * sy, sx, sy);
		//value 6
		py = static_cast<float>(txy + cmh * m_value_6 - ny / 2.0);
		wstr = to_wstring(m_value_6 * (maxv - minv) + minv, pres);
		m_text_renderer->render_text(
			wstr, text_color,
			px * sx, py * sy, sx, sy);
		//value 7
		py = static_cast<float>(txy + cmh - ny / 2.0);
		wstr = to_wstring(maxv, pres);
		m_text_renderer->render_text(
			wstr, text_color,
			px * sx, py * sy, sx, sy);
	}

	px = cmx / nx;
	py = cmy / ny;
	pw = cmw / nx;
	ph = cmh / ny;
	if (m_enlarge)
	{
		pw *= static_cast<float>(m_enlarge_scale);
		ph *= static_cast<float>(m_enlarge_scale);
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