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

#include <TrackRenderer.h>
#include <Global.h>
#include <Tokens.h>
#include <RenderView.h>
#include <ShaderProgram.h>
#include <ImgShader.h>
#include <VertexArray.h>
#include <VolumeData.h>
#include <TrackGroup.h>
#include <MainSettings.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>

using namespace flrd;

void TrackRenderer::render()
{
	auto view = context_->view.lock();
	if (!view)
		return;

	auto cur_vd = view->GetCurrentVolume();
	if (!cur_vd)
		return;
	TrackGroup* track_group = view->GetTrackGroup();
	if (!track_group)
		return;

	double width = glbin_settings.m_line_width;

	auto spc = cur_vd->GetSpacing();
	glm::mat4 mv_mat = view->GetModelView();
	glm::mat4 matrix = glm::scale(mv_mat,
		glm::vec3(spc.x(), spc.y(), spc.z()));
	glm::mat4 proj_mat = view->GetProjection();
	matrix = proj_mat * matrix;

	auto shader =
		glbin_shader_manager.shader(gstImgShader,
			flvr::ShaderParams::Img(IMG_SHDR_DRAW_THICK_LINES, 0));
	assert(shader);
	shader->bind();

	auto size = view->GetSize();
	shader->setLocalParamMatrix(0, glm::value_ptr(matrix));
	shader->setLocalParam(0, size.w(), size.h(), width, 0.0);

	auto va_traces = glbin_vertex_array_manager.vertex_array(flvr::VAType::VA_Traces);
	assert(va_traces);
	if (va_traces->get_dirty())
	{
		std::vector<float> verts;
		unsigned int num = track_group->Draw(verts, cur_vd->GetShuffle());
		if (num)
		{
			va_traces->buffer_data(flvr::VABufferType::VABuf_Coord,
				sizeof(float) * verts.size(),
				&verts[0], flvr::BufferUsage::StreamDraw);
			va_traces->set_param(0, num);
			va_traces->draw();
		}
	}
	else
		va_traces->draw();

	shader->unbind();
}