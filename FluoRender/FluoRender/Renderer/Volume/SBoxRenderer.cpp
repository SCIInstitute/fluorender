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

#include <SingleBrickRenderer.h>
#include <Global.h>
#include <Tokens.h>
#include <VolumeData.h>
#include <DrawSingleBrickTask.h>
#include <VolShaderConfig.h>
#include <ShaderProgram.h>
#include <RendererFactory.h>
#include <SliceGenerator.h>
#include <SliceRenderer.h>

using namespace flrd;

void SingleBrickRenderer::render()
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

	//draw slices
	auto base_ren = glbin_renderer_factory.getOrCreate(gstSliceRenderer);
	auto renderer = std::dynamic_pointer_cast<flrd::SliceRenderer>(base_ren);
	if (!renderer)
		return;
	auto context_ren = std::dynamic_pointer_cast<flrd::SliceRenContext>(generator->getContext());
	if (context_ren)
	{
		//context_ren->view = view;
		//context->task = task;
	}
	renderer->render();
}

void SingleBrickRenderer::setupShader()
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

void SingleBrickRenderer::setupSharedUniforms(const flvr::VolShaderConfig& config)
{
	auto& shader = config.shader;

	//set up shading
	//set the light
	fluo::Vector light = view_ray.direction();
	light.safe_normalize();
	shader->setLocalParam(0,
		light.x(), light.y(), light.z(), 0.0);
	shader->setLocalParam(1,
		shading_strength_, shading_shine_,
		glbin_settings.m_shadow_dir_x, glbin_settings.m_shadow_dir_y);
	//transfer function
	shader->setLocalParam(2,
		inv_ ? -scalar_scale_ : scalar_scale_,
		gm_scale_, lo_thresh_, hi_thresh_);
	shader->setLocalParam(3,
		1.0 / gamma3d_, lo_offset_, hi_offset_, sw_);

	//spacings
	auto spcing = tex->get_spacing();
	shader->setLocalParam(5, spcing.x(), spcing.y(), spcing.z(), shuffle_);

	shader->setLocalParam(6, colormap_low_value_, colormap_hi_value_,
		colormap_hi_value_ - colormap_low_value_, colormap_inv_);
	//color
	shader->setLocalParam(9, color_.r(), color_.g(), color_.b(), 0.0);
	shader->setLocalParam(16, mask_color_.r(), mask_color_.g(), mask_color_.b(), mask_thresh_);
	//gm
	shader->setLocalParam(17, gm_low_, gm_high_, gm_max_, 0.0);
	//alpha & luminance
	shader->setLocalParam(18, alpha_, alpha_power_, luminance_, 0.0);
	//fog color
	shader->setLocalParam(19, fog_color_.r(), fog_color_.g(), fog_color_.b(), 0.0);

	double abcd[4];
	if (colormap_proj_ == ColormapProj::TCoord)
	{
		shader->setLocalParamUInt(0, static_cast<unsigned int>(glbin_moviemaker.GetSeqCurNum()));
		shader->setLocalParamUInt(1, static_cast<unsigned int>(glbin_moviemaker.GetSeqAllNum()));
	}
	else if (colormap_proj_ == ColormapProj::Radial)
	{
		shader->setLocalParam(22, radial_center_.x(), radial_center_.y(), radial_center_.z(), radial_radius_);
	}
	else if (colormap_proj_ == ColormapProj::Linear)
	{
		linear_p0_.get(abcd);
		shader->setLocalParam(22, abcd[0], abcd[1], abcd[2], abcd[3]);
		linear_p1_.get(abcd);
		shader->setLocalParam(23, abcd[0], abcd[1], abcd[2], abcd[3]);
	}

	//setup depth peeling
	shader->setLocalParam(7, 1.0 / double(w2), 1.0 / double(h2), 0.0, 0.0);

	//fog
	shader->setLocalParam(8, m_fog_intensity, m_fog_start, m_fog_end, 0.0);

	//set clipping planes
	auto planes = clipping_box_.GetPlanesUnit();
	planes[0].get(abcd);
	shader->setLocalParam(10, abcd[0], abcd[1], abcd[2], abcd[3]);
	planes[1].get(abcd);
	shader->setLocalParam(11, abcd[0], abcd[1], abcd[2], abcd[3]);
	planes[2].get(abcd);
	shader->setLocalParam(12, abcd[0], abcd[1], abcd[2], abcd[3]);
	planes[3].get(abcd);
	shader->setLocalParam(13, abcd[0], abcd[1], abcd[2], abcd[3]);
	planes[4].get(abcd);
	shader->setLocalParam(14, abcd[0], abcd[1], abcd[2], abcd[3]);
	planes[5].get(abcd);
	shader->setLocalParam(15, abcd[0], abcd[1], abcd[2], abcd[3]);

	// render bricks
	// Set up transform
	shader->setLocalParamMatrix(0, glm::value_ptr(m_proj_mat));
	shader->setLocalParamMatrix(1, glm::value_ptr(m_mv_tex_scl_mat));
}

void SingleBrickRenderer::setupBrickUniforms(const flvr::DrawSingleBrickTask& task)
{
	auto config = task.getVolShaderConfig();
	auto& shader = config->shader;

	shader->setLocalParam(4, texel_b.x(), texel_b.y(), texel_b.z(), rate_factor);

	//for brick transformation
	float matrix[16];
	fluo::BBox bbox = bbs->dbox();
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