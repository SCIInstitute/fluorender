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

#include <CompBoxRenderer.h>
#include <Global.h>
#include <Tokens.h>
#include <RenderView.h>
#include <ShaderProgram.h>
#include <ImgShader.h>
#include <Color.h>
#include <VertexArray.h>

using namespace flrd;

void CompBoxRenderer::render()
{
	auto view = context_->view.lock();
	if (!view)
		return;

	if (m_cell_list->empty())
		return;
	double width = glbin_settings.m_line_width;

	auto shader = glbin_shader_manager.shader(gstImgShader,
		flvr::ShaderParams::Img(IMG_SHDR_DRAW_THICK_LINES, 0));
	assert(shader);
	shader->bind();

	glm::mat4 matrix = glm::ortho(float(0),
		float(m_gl_size.w()), float(0), float(m_gl_size.h()));
	shader->setLocalParamMatrix(0, glm::value_ptr(matrix));
	shader->setLocalParam(0, m_size.w(), m_size.h(), width, 0.0);

	auto va_rulers =
		glbin_vertex_array_manager.vertex_array(flvr::VAType::VA_Rulers);
	assert(va_rulers);
	std::vector<float> verts;
	unsigned int num = GenerateCellVerts(verts);
	if (num)
	{
		va_rulers->buffer_data(flvr::VABufferType::VABuf_Coord,
			sizeof(float) * verts.size(),
			&verts[0], flvr::BufferUsage::StreamDraw);
		va_rulers->set_param(0, num);
		va_rulers->draw();
	}

	shader->unbind();
}

void CompBoxRenderer::GetCellPoints(fluo::BBox& box,
	fluo::Point& p1, fluo::Point& p2, fluo::Point& p3, fluo::Point& p4,
	fluo::Transform& mv, fluo::Transform& p) const
{
	//get 6 points of the jack of bbox
	fluo::Point pp[6];
	fluo::Point c = box.center();
	pp[0] = fluo::Point(box.Min().x(), c.y(), c.z());
	pp[1] = fluo::Point(box.Max().x(), c.y(), c.z());
	pp[2] = fluo::Point(c.x(), box.Min().y(), c.z());
	pp[3] = fluo::Point(c.x(), box.Max().y(), c.z());
	pp[4] = fluo::Point(c.x(), c.y(), box.Min().z());
	pp[5] = fluo::Point(c.x(), c.y(), box.Max().z());

	double minx = std::numeric_limits<double>::max();
	double maxx = -std::numeric_limits<double>::max();
	double miny = std::numeric_limits<double>::max();
	double maxy = -std::numeric_limits<double>::max();

	for (int i = 0; i < 6; ++i)
	{
		pp[i] = mv.transform(pp[i]);
		pp[i] = p.transform(pp[i]);
		minx = std::min(minx, pp[i].x());
		maxx = std::max(maxx, pp[i].x());
		miny = std::min(miny, pp[i].y());
		maxy = std::max(maxy, pp[i].y());
	}

	int nx = m_gl_size.w();
	int ny = m_gl_size.h();

	p1 = fluo::Point((minx + 1) * nx / 2, (miny + 1) * ny / 2, 0.0);
	p2 = fluo::Point((maxx + 1) * nx / 2, (miny + 1) * ny / 2, 0.0);
	p3 = fluo::Point((maxx + 1) * nx / 2, (maxy + 1) * ny / 2, 0.0);
	p4 = fluo::Point((minx + 1) * nx / 2, (maxy + 1) * ny / 2, 0.0);
}

unsigned int CompBoxRenderer::GenerateCellVerts(std::vector<float>& verts)
{
	float w = glbin_font_glyph_manager.get_size() / 4.0f;
	float px = 0, py = 0;

	fluo::Transform mv;
	fluo::Transform p;
	mv.set(glm::value_ptr(m_mv_mat));
	p.set(glm::value_ptr(m_proj_mat));

	//estimate
	size_t vert_num = m_cell_list->size();
	verts.reserve(vert_num * 48);

	unsigned int num = 0;
	fluo::Point p1, p2, p3, p4;
	fluo::Color c = GetTextColor();
	auto scale = m_cell_list->scale;
	for (auto it = m_cell_list->begin();
		it != m_cell_list->end(); ++it)
	{
		fluo::BBox box = it->second->GetBox(scale);
		GetCellPoints(box, p1, p2, p3, p4, mv, p);

		verts.push_back(static_cast<float>(p1.x())); verts.push_back(static_cast<float>(p1.y())); verts.push_back(0.0f);
		verts.push_back(static_cast<float>(c.r()));  verts.push_back(static_cast<float>(c.g()));  verts.push_back(static_cast<float>(c.b()));
		verts.push_back(static_cast<float>(p2.x())); verts.push_back(static_cast<float>(p2.y())); verts.push_back(0.0f);
		verts.push_back(static_cast<float>(c.r()));  verts.push_back(static_cast<float>(c.g()));  verts.push_back(static_cast<float>(c.b()));
		verts.push_back(static_cast<float>(p2.x())); verts.push_back(static_cast<float>(p2.y())); verts.push_back(0.0f);
		verts.push_back(static_cast<float>(c.r()));  verts.push_back(static_cast<float>(c.g()));  verts.push_back(static_cast<float>(c.b()));
		verts.push_back(static_cast<float>(p3.x())); verts.push_back(static_cast<float>(p3.y())); verts.push_back(0.0f);
		verts.push_back(static_cast<float>(c.r()));  verts.push_back(static_cast<float>(c.g()));  verts.push_back(static_cast<float>(c.b()));
		verts.push_back(static_cast<float>(p3.x())); verts.push_back(static_cast<float>(p3.y())); verts.push_back(0.0f);
		verts.push_back(static_cast<float>(c.r()));  verts.push_back(static_cast<float>(c.g()));  verts.push_back(static_cast<float>(c.b()));
		verts.push_back(static_cast<float>(p4.x())); verts.push_back(static_cast<float>(p4.y())); verts.push_back(0.0f);
		verts.push_back(static_cast<float>(c.r()));  verts.push_back(static_cast<float>(c.g()));  verts.push_back(static_cast<float>(c.b()));
		verts.push_back(static_cast<float>(p4.x())); verts.push_back(static_cast<float>(p4.y())); verts.push_back(0.0f);
		verts.push_back(static_cast<float>(c.r()));  verts.push_back(static_cast<float>(c.g()));  verts.push_back(static_cast<float>(c.b()));
		verts.push_back(static_cast<float>(p1.x())); verts.push_back(static_cast<float>(p1.y())); verts.push_back(0.0f);
		verts.push_back(static_cast<float>(c.r()));  verts.push_back(static_cast<float>(c.g()));  verts.push_back(static_cast<float>(c.b()));
		num += 8;
	}

	return num;
}

