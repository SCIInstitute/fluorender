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

#include <SBoxRenderer.h>
#include <Global.h>
#include <Tokens.h>
#include <VolumeData.h>
#include <RenderView.h>
#include <DrawSBoxTask.h>
#include <VolShaderConfig.h>
#include <ShaderProgram.h>
#include <RendererFactory.h>
#include <SliceGenerator.h>
#include <SliceRenderer.h>
#include <glm/glm.hpp>
#include <glm/gtc/type_ptr.hpp>

using namespace flrd;

void SBoxRenderer::render()
{
	//getting code from VolumeRenderer to draw a single brick
	//generate slices for brick
	auto base_gen = glbin_renderer_factory.getOrCreate(gstSliceGenerator);
	auto generator = std::dynamic_pointer_cast<flrd::SliceGenerator>(base_gen);
	if (!generator)
		return;
	auto context_gen = std::dynamic_pointer_cast<flrd::SliceGenContext>(generator->getContext());
	if (context_gen)
	{
		context_gen->grid = context_->task->getVolumeData()->GetSpatialGrid();
		context_gen->box_index = context_->task->getBrickBoxIndex();
	}
	generator->render();

	//set up shader
	setupShader();
	auto& shader = context_->task->getVolShaderConfig()->shader;
	shader->bind();

	//draw slices
	auto base_ren = glbin_renderer_factory.getOrCreate(gstSliceRenderer);
	auto renderer = std::dynamic_pointer_cast<flrd::SliceRenderer>(base_ren);
	if (!renderer)
		return;
	auto context_ren = std::dynamic_pointer_cast<flrd::SliceRenContext>(generator->getContext());
	if (context_ren)
	{
		context_ren->slice_geometry =
			context_gen->grid->getSliceGeometry(
			context_gen->box_index);
		//context->task = task;
	}
	renderer->render();

	//release shader
	shader->unbind();
}

void SBoxRenderer::setupShader()
{
	// Get shader configuration from task.
	auto task = context_->task;
	if (!task)
		return;

	auto config = task->getVolShaderConfig();
	if (!config)
		return;

	// Retrieve or create shader if necessary.
	if (!config->shader)
	{
		auto shader = glbin_shader_manager.shader(
			gstVolShader,
			flvr::ShaderParams::Volume(
				false,
				config->shading_enabled,
				config->fog_enabled,
				config->depth_peel_level,
				true,
				config->gradient_enabled,
				config->has_mask,
				config->has_label,
				config->main_color_mode,
				config->mask_color_mode,
				config->render_mode,
				config->colormap_type,
				config->colormap_proj,
				config->solid,
				1,
				config->depth));
		config->shader = shader;
	}

	const auto& shader = config->shader;
	if (!shader)
		return;

	// Bind shader if changed.
	if (shader_ != shader)
	{
		shader->bind();
		shader_ = shader;

		// Shader changed, so shared uniforms must be reapplied.
		shader_config_.reset();
	}

	// Apply shared uniforms if configuration changed.
	if (shader_config_ != config)
	{
		setupSharedUniforms(*config);
		shader_config_ = config;
	}

	// Apply brick-specific uniforms.
	setupBrickUniforms(*task);
}

void SBoxRenderer::setupSharedUniforms(const flvr::VolShaderConfig& config)
{
	auto view = context_->view.lock();
	auto& shader = config.shader;

	//lighting and shading
	shader->setLocalParam(0,
		config.lighting1[0],
		config.lighting1[1],
		config.lighting1[2],
		config.lighting1[3]);
	shader->setLocalParam(1,
		config.lighting2[0],
		config.lighting2[1],
		config.lighting2[2],
		config.lighting2[3]);
	//transfer function
	shader->setLocalParam(2,
		config.transfer1[0],
		config.transfer1[1],
		config.transfer1[2],
		config.transfer1[3]);
	shader->setLocalParam(3,
		config.transfer2[0],
		config.transfer2[1],
		config.transfer2[2],
		config.transfer2[3]);

	//spacings
	shader->setLocalParam(5,
		config.spacing[0],
		config.spacing[1],
		config.spacing[2],
		config.spacing[3]);

	//colormap
	shader->setLocalParam(6,
		config.colormap[0],
		config.colormap[1],
		config.colormap[2],
		config.colormap[3]);

	//size
	shader->setLocalParam(7,
		config.view_size[0],
		config.view_size[1],
		config.view_size[2],
		config.view_size[3]);

	//fog
	shader->setLocalParam(8,
		config.fog[0],
		config.fog[1],
		config.fog[2],
		config.fog[3]);

	//color
	shader->setLocalParam(9,
		config.color[0],
		config.color[1],
		config.color[2],
		config.color[3]);
	shader->setLocalParam(16,
		config.mask_color[0],
		config.mask_color[1],
		config.mask_color[2],
		config.mask_color[3]);
	//gm
	shader->setLocalParam(17,
		config.gradient[0],
		config.gradient[1],
		config.gradient[2],
		config.gradient[3]);
	//alpha & luminance
	shader->setLocalParam(18,
		config.alpha[0],
		config.alpha[1],
		config.alpha[2],
		config.alpha[3]);
	//fog color
	shader->setLocalParam(19,
		config.fog_color[0],
		config.fog_color[1],
		config.fog_color[2],
		config.fog_color[3]);

	switch (config.colormap_proj)
	{
	case flvr::ColormapProj::TCoord:
		shader->setLocalParamUInt(0,
			config.time_index);
		shader->setLocalParamUInt(1,
			config.time_count);
		break;
	case flvr::ColormapProj::Radial:
		shader->setLocalParam(22,
			config.radial_center[0],
			config.radial_center[1],
			config.radial_center[2],
			config.radial_center[3]);
		break;
	case flvr::ColormapProj::Linear:
		shader->setLocalParam(22,
			config.linear_plane1[0],
			config.linear_plane1[1],
			config.linear_plane1[2],
			config.linear_plane1[3]);
		shader->setLocalParam(23,
			config.linear_plane2[0],
			config.linear_plane2[1],
			config.linear_plane2[2],
			config.linear_plane2[3]);
		break;
	}

	//set clipping planes
	shader->setLocalParam(10,
		config.clipping_planes[0][0],
		config.clipping_planes[0][1],
		config.clipping_planes[0][2],
		config.clipping_planes[0][3]);
	shader->setLocalParam(11,
		config.clipping_planes[1][0],
		config.clipping_planes[1][1],
		config.clipping_planes[1][2],
		config.clipping_planes[1][3]);
	shader->setLocalParam(12,
		config.clipping_planes[2][0],
		config.clipping_planes[2][1],
		config.clipping_planes[2][2],
		config.clipping_planes[2][3]);
	shader->setLocalParam(13,
		config.clipping_planes[3][0],
		config.clipping_planes[3][1],
		config.clipping_planes[3][2],
		config.clipping_planes[3][3]);
	shader->setLocalParam(14,
		config.clipping_planes[4][0],
		config.clipping_planes[4][1],
		config.clipping_planes[4][2],
		config.clipping_planes[4][3]);
	shader->setLocalParam(15,
		config.clipping_planes[5][0],
		config.clipping_planes[5][1],
		config.clipping_planes[5][2],
		config.clipping_planes[5][3]);

	// render bricks
	// Set up transform
	shader->setLocalParamMatrix(0,
		glm::value_ptr(config.projection_matrix));
	shader->setLocalParamMatrix(1,
		glm::value_ptr(config.texture_matrix));
}

void SBoxRenderer::setupBrickUniforms(const flvr::DrawSBoxTask& task)
{
	auto config = task.getVolShaderConfig();
	auto& shader = config->shader;

	//shader->setLocalParam(4, texel_b.x(), texel_b.y(), texel_b.z(), rate_factor);

	auto grid = context_->task->getVolumeData()->GetSpatialGrid();
	auto sbox = grid->getBoxes()[context_->task->getBrickBoxIndex()];
	//for brick transformation
	float matrix[16];
	fluo::BBox bbox = sbox.asBBox();
	matrix[0] = float(bbox.Max().x() - bbox.Min().x());
	matrix[1] = 0.0f;
	matrix[2] = 0.0f;
	matrix[3] = 0.0f;
	matrix[4] = 0.0f;
	matrix[5] = float(bbox.Max().y() - bbox.Min().y());
	matrix[6] = 0.0f;
	matrix[7] = 0.0f;
	matrix[8] = 0.0f;
	matrix[9] = 0.0f;
	matrix[10] = float(bbox.Max().z() - bbox.Min().z());
	matrix[11] = 0.0f;
	matrix[12] = float(bbox.Min().x());
	matrix[13] = float(bbox.Min().y());
	matrix[14] = float(bbox.Min().z());
	matrix[15] = 1.0f;
	shader->setLocalParamMatrix(2, matrix);
}