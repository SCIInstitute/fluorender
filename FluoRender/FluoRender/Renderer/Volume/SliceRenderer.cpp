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

#include <SliceRenderer.h>
#include <Global.h>
#include <Tokens.h>
#include <RendererFactory.h>
#include <BrickLoader.h>
#include <VertexArray.h>
#include <Framebuffer.h>

using namespace flrd;

void SliceRenderer::render()
{
	//GLint filter;
	//if (interpolate_)
	//	filter = GL_LINEAR;
	//else
	//	filter = GL_NEAREST;

	//if (!load_brick(bbs, filter, compression_, 0, mode, 0))
	//	continue;
	//if (ShaderParams::IsTimeProj(colormap_proj_))
	//	load_brick(bbs, filter, compression_, 10, mode, -1);
	//if (has_mask)
	//	load_brick_mask(bbs, filter);
	//if (has_label)
	//	load_brick_label(bbs);

	//load texture for brick
	auto base = glbin_renderer_factory.getOrCreate(gstBrickLoader);
	auto loader = std::dynamic_pointer_cast<flrd::BrickLoader>(base);
	if (!loader)
		return;
	auto context = std::dynamic_pointer_cast<flrd::BrickLoadContext>(loader->getContext());
	if (context)
	{
		//context->grid = context_->task->getVolumeData()->GetSpatialGrid();
		//context->box_index = context_->task->getBrickBoxIndex();
	}
	loader->render();

	auto& slice_geometry = context_->slice_geometry;
	if (context_->mode == SliceRenderMode::Filled)
		draw_polygons(slice_geometry->vertices,
			slice_geometry->indices);
	else if (context_->mode == SliceRenderMode::Wireframe)
		draw_polygons_wireframe(slice_geometry->vertices,
			slice_geometry->indices,
			slice_geometry->polygon_sizes);
}

void SliceRenderer::draw_polygons(
	const std::vector<float>& vertex,
	const std::vector<uint32_t>& index)
{
	if (vertex.empty() || index.empty())
		return;

	bool set_pointers = false;
	if (!va_slices_ || !va_slices_->valid())
	{
		va_slices_ = glbin_vertex_array_manager.vertex_array(true, true);
		set_pointers = true;
	}
	if (va_slices_)
	{
		va_slices_->buffer_data(
			flvr::VABufferType::VABuf_Coord, sizeof(float) * vertex.size(),
			&vertex[0], flvr::BufferUsage::StreamDraw);
		va_slices_->buffer_data(
			flvr::VABufferType::VABuf_Index, sizeof(uint32_t) * index.size(),
			&index[0], flvr::BufferUsage::StreamDraw);
		if (set_pointers)
		{
			va_slices_->attrib_pointer(
				0, 3, flvr::VertexAttribType::Float, false,
				6 * sizeof(float),
				(const void*)0);
			va_slices_->attrib_pointer(
				1, 3, flvr::VertexAttribType::Float, false,
				6 * sizeof(float),
				(const void*)12);
		}
		va_slices_->draw_begin();
		va_slices_->draw_elements(
			flvr::PrimitiveType::Triangles, index.size(),
			flvr::IndexType::UnsignedInt, 0);
		va_slices_->draw_end();
	}
}

void SliceRenderer::draw_polygons_wireframe(
	const std::vector<float>& vertex,
	const std::vector<uint32_t>& index,
	const std::vector<uint32_t>& size)
{
	if (vertex.empty() || index.empty())
		return;

	auto cur_buffer = glbin_framebuffer_manager.current();
	assert(cur_buffer);
	flvr::FramebufferStateGuard fbg(*cur_buffer);
	cur_buffer->set_polygon_mode(flvr::PolygonMode::Line);
	cur_buffer->apply_state();

	bool set_pointers = false;
	if (!va_wirefm_ || !va_wirefm_->valid())
	{
		va_wirefm_ = glbin_vertex_array_manager.vertex_array(true, true);
		set_pointers = true;
	}
	if (va_wirefm_)
	{
		va_wirefm_->buffer_data(
			flvr::VABufferType::VABuf_Coord, sizeof(float) * vertex.size(),
			&vertex[0], flvr::BufferUsage::StreamDraw);
		va_wirefm_->buffer_data(
			flvr::VABufferType::VABuf_Index, sizeof(uint32_t) * index.size(),
			&index[0], flvr::BufferUsage::StreamDraw);
		if (set_pointers)
		{
			va_wirefm_->attrib_pointer(
				0, 3, flvr::VertexAttribType::Float, false,
				6 * sizeof(float),
				(const void*)0);
			va_wirefm_->attrib_pointer(
				1, 3, flvr::VertexAttribType::Float, false,
				6 * sizeof(float),
				(const void*)12);
		}
		va_wirefm_->draw_begin();
		size_t idx_num;
		for (size_t i = 0, k = 0; i < size.size(); ++i)
		{
			idx_num = (size[i] - 2) * 3;
			va_wirefm_->draw_elements(
				flvr::PrimitiveType::Triangles,
				idx_num,
				flvr::IndexType::UnsignedInt,
				(const void*)k);
			k += idx_num * 4;
		}
		va_wirefm_->draw_end();
	}
}
