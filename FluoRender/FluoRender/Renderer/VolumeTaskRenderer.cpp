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

#include <VolumeTaskRenderer.h>
#include <Global.h>
#include <Tokens.h>
#include <RenderView.h>
#include <RenderTask.h>
#include <DrawSBoxTask.h>
#include <DrawSBoxShadingTask.h>
#include <DrawSBoxesTask.h>
#include <DrawSBoxesShadingTask.h>
#include <DrawFramebufferTask.h>
#include <ConfigFramebufferTask.h>
#include <BeginScopeTask.h>
#include <EndScopeTask.h>
#include <RendererFactory.h>
#include <SBoxRenderer.h>
#include <SBoxShadingRenderer.h>
#include <SBoxesRenderer.h>
#include <SBoxesShadingRenderer.h>
#include <FramebufferRenderer.h>
#include <FramebufferConfiger.h>
#include <ScopeStarter.h>
#include <ScopeFinalizer.h>

using namespace flrd;

void VolumeTaskRenderer::render()
{
	auto view = context_->view.lock();
	if (!view)
		return;

	if (view->TaskListFinished())
		return;

	auto& task_list = view->GetTaskList();
	size_t current_task = view->GetCurrentTask();

	auto* task = task_list[current_task].get();

	auto task_type = task->getType();

	switch (task_type)
	{
	case flvr::RenderTaskType::BeginScope:
		beginScope(dynamic_cast<flvr::BeginScopeTask*>(task));
		break;
	case flvr::RenderTaskType::EndScope:
		endScope(dynamic_cast<flvr::EndScopeTask*>(task));
		break;
	case flvr::RenderTaskType::DrawSBox:
		drawSBox(dynamic_cast<flvr::DrawSBoxTask*>(task));
		break;
	case flvr::RenderTaskType::DrawSBoxShading:
		drawSBoxShading(dynamic_cast<flvr::DrawSBoxShadingTask*>(task));
		break;
	case flvr::RenderTaskType::DrawSBoxes:
		drawSBoxes(dynamic_cast<flvr::DrawSBoxesTask*>(task));
		break;
	case flvr::RenderTaskType::DrawSBoxesShading:
		drawSBoxesShading(dynamic_cast<flvr::DrawSBoxesShadingTask*>(task));
		break;
	case flvr::RenderTaskType::DrawFramebuffer:
		drawFramebuffer(dynamic_cast<flvr::DrawFramebufferTask*>(task));
		break;
	case flvr::RenderTaskType::ConfigFramebuffer:
		configFramebuffer(dynamic_cast<flvr::ConfigFramebufferTask*>(task));
		break;
	}
}

void VolumeTaskRenderer::drawSBox(flvr::DrawSBoxTask* task)
{
	auto view = context_->view.lock();
	auto base = glbin_renderer_factory.getOrCreate(gstSBoxRenderer);
	auto renderer = std::dynamic_pointer_cast<flrd::SBoxRenderer>(base);
	if (renderer)
	{
		auto context = std::dynamic_pointer_cast<flrd::SBoxContext>(renderer->getContext());
		if (context)
		{
			context->view = view;
			context->task = task;
		}
		renderer->render();
	}
}

void VolumeTaskRenderer::drawSBoxShading(flvr::DrawSBoxShadingTask* task)
{
	auto view = context_->view.lock();
	auto base = glbin_renderer_factory.getOrCreate(gstSBoxShadingRenderer);
	auto renderer = std::dynamic_pointer_cast<flrd::SBoxShadingRenderer>(base);
	if (renderer)
	{
		auto context = std::dynamic_pointer_cast<flrd::SBoxShadingContext>(renderer->getContext());
		if (context)
		{
			context->view = view;
			context->task = task;
		}
		renderer->render();
	}
}

void VolumeTaskRenderer::drawSBoxes(flvr::DrawSBoxesTask* task)
{
	auto view = context_->view.lock();
	auto base = glbin_renderer_factory.getOrCreate(gstSBoxesRenderer);
	auto renderer = std::dynamic_pointer_cast<flrd::SBoxesRenderer>(base);
	if (renderer)
	{
		auto context = std::dynamic_pointer_cast<flrd::SBoxesContext>(renderer->getContext());
		if (context)
		{
			context->view = view;
			context->task = task;
		}
		renderer->render();
	}
}

void VolumeTaskRenderer::drawSBoxesShading(flvr::DrawSBoxesShadingTask* task)
{
	auto view = context_->view.lock();
	auto base = glbin_renderer_factory.getOrCreate(gstSBoxesShadingRenderer);
	auto renderer = std::dynamic_pointer_cast<flrd::SBoxesShadingRenderer>(base);
	if (renderer)
	{
		auto context = std::dynamic_pointer_cast<flrd::SBoxesShadingContext>(renderer->getContext());
		if (context)
		{
			context->view = view;
			context->task = task;
		}
		renderer->render();
	}
}

void VolumeTaskRenderer::drawFramebuffer(flvr::DrawFramebufferTask* task)
{
	auto view = context_->view.lock();
	auto base = glbin_renderer_factory.getOrCreate(gstFramebufferRenderer);
	auto renderer = std::dynamic_pointer_cast<flrd::FramebufferRenderer>(base);
	if (renderer)
	{
		auto context = std::dynamic_pointer_cast<flrd::FramebufferContext>(renderer->getContext());
		if (context)
		{
			context->view = view;
			context->task = task;
		}
		renderer->render();
	}
}

void VolumeTaskRenderer::configFramebuffer(flvr::ConfigFramebufferTask* task)
{
	auto view = context_->view.lock();
	auto base = glbin_renderer_factory.getOrCreate(gstFramebufferConfiger);
	auto renderer = std::dynamic_pointer_cast<flrd::FramebufferConfiger>(base);
	if (renderer)
	{
		auto context = std::dynamic_pointer_cast<flrd::ConfigFramebufferContext>(renderer->getContext());
		if (context)
		{
			context->view = view;
			context->task = task;
		}
		renderer->render();
	}
}

void VolumeTaskRenderer::beginScope(flvr::BeginScopeTask* task)
{
	auto view = context_->view.lock();
	auto base = glbin_renderer_factory.getOrCreate(gstScopeStarter);
	auto renderer = std::dynamic_pointer_cast<flrd::ScopeStarter>(base);
	if (renderer)
	{
		auto context = std::dynamic_pointer_cast<flrd::BeginScopeContext>(renderer->getContext());
		if (context)
		{
			context->view = view;
			context->task = task;
		}
		renderer->render();
	}
}

void VolumeTaskRenderer::endScope(flvr::EndScopeTask* task)
{
	auto view = context_->view.lock();
	auto base = glbin_renderer_factory.getOrCreate(gstScopeFinalizer);
	auto renderer = std::dynamic_pointer_cast<flrd::ScopeFinalizer>(base);
	if (renderer)
	{
		auto context = std::dynamic_pointer_cast<flrd::EndScopeContext>(renderer->getContext());
		if (context)
		{
			context->view = view;
			context->task = task;
		}
		renderer->render();
	}
}


#if 0
	int finished_bricks = 0;
	if (glbin_settings.m_mem_swap)
	{
		finished_bricks = flvr::TextureRenderer::get_finished_bricks();
		flvr::TextureRenderer::reset_finished_bricks();
	}

	int nx, ny;
	GetRenderSize(nx, ny);

	auto p0 = glbin_ruler_handler.GetPoint();

	//draw
	if (m_load_update ||
		glbin_settings.m_hologram_mode == 2 ||
		(!m_retain_finalbuffer &&
			m_int_mode != InteractiveMode::BrushSelect &&
			m_int_mode != InteractiveMode::BrushRuler &&
			m_updating) ||
		(!m_retain_finalbuffer &&
			(m_int_mode == InteractiveMode::Viewport ||
				m_int_mode == InteractiveMode::BrushSelectUpdate ||
				m_int_mode == InteractiveMode::Ruler ||
				((m_int_mode == InteractiveMode::EditRulerPoint ||
					m_int_mode == InteractiveMode::MoveRuler) &&
					!p0) ||
				m_int_mode == InteractiveMode::BrushRulerUpdate ||
				m_force_clear)))
	{
		m_updating = false;
		m_force_clear = false;
		m_load_update = false;

		PopVolumeList();

		std::vector<std::weak_ptr<VolumeData>> quota_vd_list;
		if (glbin_settings.m_mem_swap)
		{
			//set start time for the texture renderer
			flvr::TextureRenderer::set_st_time(static_cast<unsigned long>(GET_TICK_COUNT()));

			flvr::TextureRenderer::set_interactive(m_interactive);
			//if in interactive mode, do interactive bricking also
			if (m_interactive)
			{
				//calculate quota
				unsigned long total_bricks = flvr::TextureRenderer::get_total_brick_num();
				unsigned long quota_bricks = 1;// total_bricks / 2;
				unsigned long last_bricks = flvr::TextureRenderer::get_est_bricks(3);
				int adj_bricks = 0;
				unsigned long up_time = flvr::TextureRenderer::get_cor_up_time();
				unsigned long consumed_time = flvr::TextureRenderer::get_consumed_time();
				if (consumed_time == 0)
					quota_bricks = total_bricks;
				else if (consumed_time / up_time > total_bricks)
					quota_bricks = 1;
				else
				{
					adj_bricks = std::max(1, int(double(last_bricks) *
						double(up_time) / double(consumed_time)));
					quota_bricks = flvr::TextureRenderer::
						get_est_bricks(0, adj_bricks);
				}
				quota_bricks = std::min(total_bricks, quota_bricks);
				flvr::TextureRenderer::set_quota_bricks(quota_bricks);
				flvr::TextureRenderer::push_quota_brick(quota_bricks);

				unsigned long quota_bricks_chan = 0;
				if (m_vd_pop_list.size() > 1)
				{
					//priority: 1-selected channel; 2-group contains selected channel; 3-linear distance to above
					//not considering mask for now
					auto cur_iter = FIND_PTR(m_vd_pop_list, m_cur_vol.lock());
					size_t cur_index = std::distance(m_vd_pop_list.begin(), cur_iter);
					unsigned long vd_index;
					if (cur_iter != m_vd_pop_list.end())
					{
						auto vd = cur_iter->lock();
						quota_vd_list.push_back(vd);
						unsigned long count_bricks = vd->GetBrickNum();
						quota_bricks_chan = std::min(count_bricks, quota_bricks);
						vd->GetVolumeRenderer().set_quota_bricks_chan(quota_bricks_chan);
						unsigned long count = 0;
						while (count_bricks < quota_bricks &&
							quota_vd_list.size() < m_vd_pop_list.size())
						{
							if (count % 2 == 0)
								vd_index = cur_index + count / 2 + 1;
							else
								vd_index = cur_index - count / 2 - 1;
							count++;
							if (vd_index < 0 ||
								(size_t)vd_index >= m_vd_pop_list.size())
								continue;
							vd = m_vd_pop_list[vd_index].lock();
							unsigned long brick_num = vd->GetBrickNum();
							quota_vd_list.push_back(vd);
							if (count_bricks + brick_num > quota_bricks)
								quota_bricks_chan = quota_bricks - count_bricks;
							else
								quota_bricks_chan = brick_num;
							vd->GetVolumeRenderer().set_quota_bricks_chan(quota_bricks_chan);
							count_bricks += quota_bricks_chan;
						}
					}
				}
				else if (m_vd_pop_list.size() == 1)
				{
					quota_bricks_chan = quota_bricks;
					auto vd = m_vd_pop_list[0].lock();
					if (vd)
						vd->GetVolumeRenderer().set_quota_bricks_chan(quota_bricks_chan);
				}

				//get and set center point
				auto vd = m_cur_vol.lock();
				if (!vd && !m_vd_pop_list.empty())
					vd = m_vd_pop_list[0].lock();
				fluo::Point p;
				if (glbin_volume_point.GetPointVolumeBoxOnePoint(nx / 2.0, ny / 2.0, p) > 0.0 ||
					(vd && glbin_volume_point.GetPointPlane(nx / 2.0, ny / 2.0, 0, p, false) > 0.0))
				{
					auto res = vd->GetResolution();
					auto scaling = vd->GetScaling();
					auto spacing = vd->GetSpacing();
					p = fluo::Point(fluo::Vector(p) / (res * scaling * spacing));
					flvr::TextureRenderer::set_qutoa_center(p);
				}
				else
					flvr::TextureRenderer::set_interactive(false);
			}
		}

		//handle intermixing modes
		if (m_channel_mix_mode == ChannelMixMode::Depth)
		{
			auto& vd_list = m_vd_pop_list;
			if (glbin_settings.m_mem_swap &&
				flvr::TextureRenderer::get_interactive() &&
				quota_vd_list.size() > 0)
				vd_list = quota_vd_list;

			if (!vd_list.empty())
			{
				//check if vol in mip mode
				bool mip_mode = vd_list[0].lock()->GetRenderMode() ==
					flvr::RenderMode::Mip;
				if (mip_mode)
					DrawVolumesMipDepth(vd_list, peel);
				else
					DrawVolumesStandardDepth(vd_list, peel);
			}
		}
		else
		{
			std::vector<std::weak_ptr<VolumeData>> list;
			for (auto it = m_layer_list.rbegin(); it != m_layer_list.rend(); ++it)
			{
				if (!(*it))
					continue;
				switch ((*it)->IsA())
				{
				case 2://volume data (this won't happen now)
				{
					auto vd = std::dynamic_pointer_cast<VolumeData>(*it);
					if (vd && vd->GetDisp())
					{
						if (glbin_settings.m_mem_swap &&
							flvr::TextureRenderer::get_interactive() &&
							quota_vd_list.size() > 0)
						{
							if (FIND_PTR(quota_vd_list, vd) !=
								quota_vd_list.end())
								list.push_back(vd);
						}
						else
							list.push_back(vd);
					}
				}
				break;
				case 5://group
				{
					if (!list.empty())
					{
						DrawVolumesComp(list, peel);
						list.clear();
					}
					auto group = std::dynamic_pointer_cast<VolumeGroup>(*it);
					if (!group->GetDisp())
						continue;
					for (int j = group->GetVolumeNum(); j > 0; --j)
					{
						auto vd = group->GetVolumeData(j - 1);
						if (vd && vd->GetDisp())
						{
							if (glbin_settings.m_mem_swap &&
								flvr::TextureRenderer::get_interactive() &&
								quota_vd_list.size() > 0)
							{
								if (FIND_PTR(quota_vd_list, vd) !=
									quota_vd_list.end())
									list.push_back(vd);
							}
							else
								list.push_back(vd);
						}
					}
					if (!list.empty())
					{
						if (group->GetChannelMixMode() == ChannelMixMode::Depth)
						{
							bool mip_mode = list[0].lock()->GetRenderMode() ==
								flvr::RenderMode::Mip;
							if (mip_mode)
								DrawVolumesMipDepth(list, peel);
							else
								DrawVolumesStandardDepth(list, peel);
						}
						else
							DrawVolumesComp(list, peel);
						list.clear();
					}
				}
				break;
				}
			}
		}
	}

	//compute the threshold value for picking volume
	if (m_update_rot_ctr)
	{
		int nx, ny;
		GetRenderSize(nx, ny);
		if (auto data_buffer = glbin_framebuffer_manager.current())
			m_pin_pick_thresh = data_buffer->estimate_pick_threshold(
				nx, ny, flvr::AttachmentPoint::Color(0), GL_RGBA, GL_UNSIGNED_BYTE);
	}

	if (glbin_settings.m_mem_swap)
	{
		flvr::TextureRenderer::set_consumed_time(static_cast<unsigned long>(GET_TICK_COUNT() - flvr::TextureRenderer::get_st_time()));
		if (m_retain_finalbuffer)
			flvr::TextureRenderer::reset_update_loop();
		else if (flvr::TextureRenderer::get_start_update_loop() &&
			flvr::TextureRenderer::get_done_update_loop())
			flvr::TextureRenderer::reset_update_loop();
	}

	//draw multi volumes with depth consideration
	//peel==true -- depth peeling
	void RenderView::DrawVolumesStandardDepth(const std::vector<std::weak_ptr<VolumeData>>& list, int peel)
	{
		if (list.empty())
			return;

		if (!m_mvr)
			m_mvr = std::make_unique<flvr::MultiVolumeRenderer>();
		if (!m_mvr)
			return;

		int nx, ny;
		GetRenderSize(nx, ny);
		fluo::Vector4i vp = { 0, 0, (GLint)nx, (GLint)ny };
		fluo::Vector4f clear_color;
		if (glbin_settings.m_clear_color_bg)
			clear_color = {
				static_cast<float>(m_bg_color.r()),
				static_cast<float>(m_bg_color.g()),
				static_cast<float>(m_bg_color.b()), 0.0f };
		else
			clear_color = { 0.0f, 0.0f, 0.0f, 0.0f };
		float zoom = m_scale_factor;
		float sf121 = Get121ScaleFactor();

		m_mvr->set_blend_slices(glbin_settings.m_micro_blend);

		m_mvr->clear_vr();
		for (auto it = list.begin(); it != list.end(); ++it)
		{
			auto vd = it->lock();
			if (vd && vd->GetDisp())
			{
				auto& vr = vd->GetVolumeRenderer();
				vd->SetMatrices(m_mv_mat, m_proj_mat, m_tex_mat);
				vd->SetFog(m_use_fog, m_fog_intensity, m_fog_start, m_fog_end);
				vr.set_fog_color(glbin_settings.m_clear_color_bg ? m_bg_color : fluo::Color(0.0));
				vr.set_zoom(zoom, sf121);
				m_mvr->add_vr(&vr);
				m_mvr->SetNoiseRed(vr.GetNoiseRed());
			}
		}

		if (m_mvr->get_vr_num() <= 0)
			return;
		m_mvr->set_depth_peel(peel);

		auto data_buffer = glbin_framebuffer_manager.current();
		assert(data_buffer);
		//generate textures & buffer objects
		//frame buffer for each volume
		auto chan_buffer = glbin_framebuffer_manager.framebuffer(
			flvr::FBRole::RenderColorMipmap, nx, ny, gstRBChannel);
		assert(chan_buffer);

		//bind the fbo
		glbin_framebuffer_manager.bind(chan_buffer);

		if (!glbin_settings.m_mem_swap ||
			(glbin_settings.m_mem_swap &&
				flvr::TextureRenderer::get_clear_chan_buffer()))
		{
			chan_buffer->clear_base(true, false);
			flvr::TextureRenderer::reset_clear_chan_buffer();
		}

		//draw multiple volumes at the same time
		m_mvr->set_viewport(vp);
		m_mvr->set_clear_color(clear_color);
		m_mvr->draw(glbin_settings.m_test_wiref, m_interactive, !m_persp, m_intp);

		//draw effects
		DrawOverlayScatteringVolume(list);
		DrawOverlayShadowVolume(list);
		DrawOverlayOutlineVolume(list);

		//bind fbo for final composition
		flvr::FramebufferStateGuard fbg(*data_buffer);
		data_buffer->set_color_mask(1, false, false, false, false);//prevent overriding depth for mesh
		data_buffer->set_blend_func(0,
			flvr::BlendFactor::One, flvr::BlendFactor::OneMinusSrcAlpha,
			flvr::BlendFactor::One, flvr::BlendFactor::OneMinusSrcAlpha);
		glbin_framebuffer_manager.bind(data_buffer);
		//build mipmap
		chan_buffer->generate_mipmap(flvr::AttachmentPoint::Color(0));
		chan_buffer->bind_texture(flvr::AttachmentPoint::Color(0), 0);

		//2d adjustment
		auto img_shader = glbin_shader_manager.shader(gstImgShader,
			flvr::ShaderParams::Img(IMG_SHDR_BRIGHTNESS_CONTRAST_HDR, 0));
		assert(img_shader);
		img_shader->bind();

		fluo::Color gamma, brightness, hdr;
		std::shared_ptr<VolumeData> vd;
		if (!list.empty())
			vd = list[0].lock();
		if (vd)
		{
			gamma = vd->GetGammaColor();
			brightness = vd->GetBrightness();
			hdr = vd->GetHdr();
			img_shader->setLocalParam(0, gamma.r(), gamma.g(), gamma.b(), 1.0);
			img_shader->setLocalParam(1, brightness.r(), brightness.g(), brightness.b(), 1.0);
			img_shader->setLocalParam(2, hdr.r(), hdr.g(), hdr.b(), 0.0);
		}
		//2d adjustment

		DrawViewQuad();

		img_shader->unbind();
		chan_buffer->unbind_texture(flvr::AttachmentPoint::Color(0));
	}

	void RenderView::DrawVolumesMipDepth(const std::vector<std::weak_ptr<VolumeData>>& list, int peel)
	{
		if (list.empty())
			return;

		if (!m_mvr)
			m_mvr = std::make_unique<flvr::MultiVolumeRenderer>();
		if (!m_mvr)
			return;

		int nx, ny;
		GetRenderSize(nx, ny);
		fluo::Vector4i vp = { 0, 0, (GLint)nx, (GLint)ny };
		fluo::Vector4f clear_color;
		if (glbin_settings.m_clear_color_bg)
			clear_color = {
				static_cast<float>(m_bg_color.r()),
				static_cast<float>(m_bg_color.g()),
				static_cast<float>(m_bg_color.b()), 0.0f };
		else
			clear_color = { 0.0f, 0.0f, 0.0f, 0.0f };
		float zoom = m_scale_factor;
		float sf121 = Get121ScaleFactor();
		std::shared_ptr<flvr::ShaderProgram> img_shader;

		m_mvr->set_blend_slices(glbin_settings.m_micro_blend);

		m_mvr->clear_vr();
		//set up guard
		std::list<flvr::RenderModeGuard> guards;
		flvr::ColorMode main_mode = flvr::ColorMode::Disabled, mask_mode = flvr::ColorMode::Disabled;
		int colormap = 0;
		double colormap_low = 0.0, colormap_hi = 1.0, colormap_inv = 0.0;
		fluo::Color vol_color, mask_color;
		double alpha = 0.0, alpha_power = 1.0, luminance = 0.0;
		fluo::Color gamma, brightness, hdr;
		auto cur_vd = m_cur_vol.lock();
		if (cur_vd)
		{
			//colormap and single color modes can't be mixed together in mip depth mode
			main_mode = cur_vd->GetMainColorMode();
			mask_mode = cur_vd->GetMaskColorMode();
			colormap = cur_vd->GetColormap();
			colormap_low = cur_vd->GetColormapLow();
			colormap_hi = cur_vd->GetColormapHigh();
			colormap_inv = cur_vd->GetColormapInv();
			vol_color = cur_vd->GetColor();
			mask_color = cur_vd->GetMaskColor();
			alpha = cur_vd->GetAlpha();
			alpha_power = cur_vd->GetAlphaPower();
			luminance = cur_vd->GetLuminance();
			gamma = cur_vd->GetGammaColor();
			brightness = cur_vd->GetBrightness();
			hdr = cur_vd->GetHdr();
		}
		for (auto it = list.begin(); it != list.end(); ++it)
		{
			auto vd = it->lock();
			if (vd && vd->GetDisp())
			{
				auto& vr = vd->GetVolumeRenderer();
				guards.emplace_back(vr);
				//turn off colormap proj
				if (main_mode == flvr::ColorMode::SingleColor)
				{
					//normal mip
					vr.set_colormap_proj(flvr::ColormapProj::Disabled);
					vr.set_fog(m_use_fog, m_fog_intensity, m_fog_start, m_fog_end);
				}
				else
				{
					//white mip
					vr.set_color(fluo::Color(1.0));
					vr.set_fog(false, m_fog_intensity, m_fog_start, m_fog_end);
				}
				vr.set_fog_color(glbin_settings.m_clear_color_bg ? m_bg_color : fluo::Color(0.0));
				vd->SetMatrices(m_mv_mat, m_proj_mat, m_tex_mat);
				vr.set_zoom(zoom, sf121);
				m_mvr->add_vr(&vr);
				m_mvr->SetNoiseRed(vr.GetNoiseRed());
			}
		}

		if (m_mvr->get_vr_num() <= 0)
			return;
		m_mvr->set_depth_peel(peel);

		auto data_buffer = glbin_framebuffer_manager.current();
		assert(data_buffer);
		//generate textures & buffer objects
		//frame buffer for each volume
		auto chan_buffer = glbin_framebuffer_manager.framebuffer(
			flvr::FBRole::RenderColorMipmap, nx, ny, gstRBChannel);
		assert(chan_buffer);

		//bind the fbo
		auto overlay_buffer = glbin_framebuffer_manager.framebuffer(
			flvr::FBRole::RenderColor, nx, ny, gstRBOverlay);
		assert(overlay_buffer);
		overlay_buffer->set_blend_enabled_all(true);
		glbin_framebuffer_manager.bind(overlay_buffer);
		bool clear = !glbin_settings.m_mem_swap ||
			(glbin_settings.m_mem_swap &&
				flvr::TextureRenderer::get_clear_chan_buffer());
		overlay_buffer->clear_base(true, false);
		//glbin_framebuffer_manager.bind(chan_buffer);

		//if (!glbin_settings.m_mem_swap ||
		//	(glbin_settings.m_mem_swap &&
		//	flvr::TextureRenderer::get_clear_chan_buffer()))
		//{
		//	chan_buffer->clear(true, false);
		//	flvr::TextureRenderer::reset_clear_chan_buffer();
		//}

		//draw multiple volumes at the same time
		m_mvr->set_viewport(vp);
		m_mvr->set_clear_color(clear_color);
		m_mvr->draw(glbin_settings.m_test_wiref, m_interactive, !m_persp, m_intp);

		chan_buffer->set_blend_func_all(
			flvr::BlendFactor::One, flvr::BlendFactor::OneMinusSrcAlpha,
			flvr::BlendFactor::One, flvr::BlendFactor::OneMinusSrcAlpha);
		glbin_framebuffer_manager.bind(chan_buffer);
		if (clear)
		{
			chan_buffer->clear_base(true, false);
			flvr::TextureRenderer::reset_clear_chan_buffer();
		}

		overlay_buffer->bind_texture(flvr::AttachmentPoint::Color(0), 0);
		if (main_mode == flvr::ColorMode::Colormap ||
			mask_mode == flvr::ColorMode::Colormap)
		{
			//2d adjustment
			img_shader = glbin_shader_manager.shader(gstImgShader,
				flvr::ShaderParams::Img(
					IMG_SHDR_GRADIENT_PROJ_MAP, colormap));
			assert(img_shader);
			img_shader->bind();

			img_shader->setLocalParam(
				6, colormap_low, colormap_hi, colormap_hi - colormap_low, colormap_inv);
			img_shader->setLocalParam(
				9, vol_color.r(), vol_color.g(), vol_color.b(), 0.0);
			img_shader->setLocalParam(
				16, mask_color.r(), mask_color.g(), mask_color.b(), 0.0);
			img_shader->setLocalParam(
				18, alpha, alpha_power, luminance, 0.0);
			//2d adjustment
		}
		else
		{
			img_shader = glbin_shader_manager.shader(gstImgShader,
				flvr::ShaderParams::Img(IMG_SHDR_TEXTURE_LOOKUP, 0));
			assert(img_shader);
			img_shader->bind();
		}

		DrawViewQuad();

		img_shader->unbind();

		overlay_buffer->unbind_texture(flvr::AttachmentPoint::Color(0));

		//draw scattering
		DrawOverlayScatteringVolume(list);
		//draw shading
		DrawOverlayShadingVolume(list);
		//draw shadows
		DrawOverlayShadowVolume(list);
		//draw outline
		DrawOverlayOutlineVolume(list);

		//bind fbo for final composition
		flvr::FramebufferStateGuard fbg(*data_buffer);
		data_buffer->set_color_mask(1, false, false, false, false);//prevent overriding depth for mesh
		glbin_framebuffer_manager.bind(data_buffer);
		//build mipmap
		chan_buffer->generate_mipmap(flvr::AttachmentPoint::Color(0));
		chan_buffer->bind_texture(flvr::AttachmentPoint::Color(0), 0);

		data_buffer->set_blend_enabled(0, true);
		data_buffer->set_blend_equation(0, flvr::BlendEquation::Add, flvr::BlendEquation::Add);
		flvr::BlendFactor dst_factor =
			m_channel_mix_mode == ChannelMixMode::CompositeAdd ?
			flvr::BlendFactor::One : flvr::BlendFactor::OneMinusSrcAlpha;
		data_buffer->set_blend_func(0,
			flvr::BlendFactor::One, dst_factor,
			flvr::BlendFactor::One, dst_factor);
		data_buffer->set_depth_test_enabled(false);
		data_buffer->apply_state();

		//2d adjustment
		img_shader = glbin_shader_manager.shader(gstImgShader,
			flvr::ShaderParams::Img(IMG_SHDR_BRIGHTNESS_CONTRAST_HDR, 0));
		assert(img_shader);
		img_shader->bind();

		img_shader->setLocalParam(0, gamma.r(), gamma.g(), gamma.b(), 1.0);
		img_shader->setLocalParam(1, brightness.r(), brightness.g(), brightness.b(), 1.0);
		img_shader->setLocalParam(2, hdr.r(), hdr.g(), hdr.b(), 0.0);
		//2d adjustment

		DrawViewQuad();

		img_shader->unbind();
		chan_buffer->unbind_texture(flvr::AttachmentPoint::Color(0));
	}

	//Draw the volmues with compositing
	//peel==true -- depth peeling
	void RenderView::DrawVolumesComp(const std::vector<std::weak_ptr<VolumeData>>& list, int peel)
	{
		if (list.empty())
			return;

		//draw each volume to fbo
		for (auto it = list.begin(); it != list.end(); ++it)
		{
			auto vd = it->lock();
			if (!vd || !vd->GetDisp())
				continue;

			if (vd->GetChannelMixMode() != ChannelMixMode::Depth)
			{
				if (vd->GetRenderMode() == flvr::RenderMode::Mip)
					DrawVolumeCompMip(vd, peel);
				else
					DrawVolumeCompStandard(vd, peel);
			}
		}
	}

	void RenderView::DrawVolumeCompMip(const std::weak_ptr<VolumeData>& vd_ptr, int peel)
	{
		auto vd = vd_ptr.lock();
		if (!vd)
			return;
		auto& vr = vd->GetVolumeRenderer();

		int nx, ny;
		GetRenderSize(nx, ny);
		fluo::Vector4i vp = { 0, 0, (GLint)nx, (GLint)ny };
		fluo::Vector4f clear_color = { 0.0f, 0.0f, 0.0f, 0.0f };

		bool do_mip = true;
		if (glbin_settings.m_mem_swap &&
			flvr::TextureRenderer::get_start_update_loop() &&
			!flvr::TextureRenderer::get_done_update_loop())
		{
			unsigned int rn_time = static_cast<unsigned int>(GET_TICK_COUNT());
			if (rn_time - flvr::TextureRenderer::get_st_time() >
				flvr::TextureRenderer::get_up_time())
				return;
			if (vr.get_done_loop(1))
				do_mip = false;
		}

		bool shading = vr.get_shading();
		bool shadow = vd->GetShadowEnable();
		bool outline = vd->GetOutline();
		auto main_mode = vd->GetMainColorMode();
		auto mask_mode = vd->GetMaskColorMode();
		bool enable_alpha = vd->GetAlphaEnable();
		std::shared_ptr<flvr::ShaderProgram> img_shader;

		auto data_buffer = glbin_framebuffer_manager.current();
		assert(data_buffer);
		auto chan_buffer = glbin_framebuffer_manager.framebuffer(
			flvr::FBRole::RenderColorMipmap, nx, ny, gstRBChannel);
		assert(chan_buffer);

		std::shared_ptr<flvr::Framebuffer> overlay_buffer;
		if (do_mip)
		{
			//before rendering this channel, save final buffer to temp buffer
			if (glbin_settings.m_mem_swap &&
				flvr::TextureRenderer::get_start_update_loop() &&
				flvr::TextureRenderer::get_save_final_buffer())
			{
				flvr::TextureRenderer::reset_save_final_buffer();

				//bind temporary framebuffer for comp in stream mode
				auto temp_buffer = glbin_framebuffer_manager.framebuffer(
					flvr::FBRole::RenderColor, nx, ny, gstRBTemporary);
				assert(temp_buffer);
				glbin_framebuffer_manager.bind(temp_buffer);
				temp_buffer->clear_base(true, false);
				data_buffer->bind_texture(flvr::AttachmentPoint::Color(0), 0);

				img_shader = glbin_shader_manager.shader(gstImgShader,
					flvr::ShaderParams::Img(IMG_SHDR_TEXTURE_LOOKUP, 0));
				assert(img_shader);
				img_shader->bind();

				DrawViewQuad();

				img_shader->unbind();

				data_buffer->unbind_texture(flvr::AttachmentPoint::Color(0));
			}

			//bind the fbo
			overlay_buffer = glbin_framebuffer_manager.framebuffer(
				flvr::FBRole::RenderColor, nx, ny, gstRBOverlay);
			assert(overlay_buffer);
			overlay_buffer->set_blend_enabled_all(true);
			if (glbin_settings.m_clear_color_bg &&
				main_mode == flvr::ColorMode::SingleColor)
			{
				overlay_buffer->set_clear_color({
					static_cast<float>(m_bg_color.r()),
					static_cast<float>(m_bg_color.g()),
					static_cast<float>(m_bg_color.b()), 0.0f });
			}
			else
			{
				overlay_buffer->set_clear_color({ 0.0f, 0.0f, 0.0f, 0.0f });
			}
			glbin_framebuffer_manager.bind(overlay_buffer);

			bool clear = !glbin_settings.m_mem_swap ||
				(glbin_settings.m_mem_swap &&
					flvr::TextureRenderer::get_clear_chan_buffer());
			overlay_buffer->clear_base(true, false);
			//flvr::TextureRenderer::reset_clear_chan_buffer();

			flvr::RenderModeGuard rmg(vr);
			vr.set_depth_peel(peel);
			vr.set_shading(false);
			//turn off colormap proj
			if (main_mode == flvr::ColorMode::Colormap ||
				mask_mode == flvr::ColorMode::Colormap)
			{
				//white mip
				vr.set_color(fluo::Color(1.0));
				vr.set_fog(false, m_fog_intensity, m_fog_start, m_fog_end);
			}
			else
			{
				//normal mip
				vr.set_colormap_proj(flvr::ColormapProj::Disabled);
				vr.set_fog(m_use_fog, m_fog_intensity, m_fog_start, m_fog_end);
			}

			vr.set_fog_color(glbin_settings.m_clear_color_bg ? m_bg_color : fluo::Color(0.0));
			//draw
			vd->SetStreamMode(1);
			vd->SetMatrices(m_mv_mat, m_proj_mat, m_tex_mat);
			vd->SetViewport(vp);
			vd->SetClearColor(clear_color);
			vd->Draw(!m_persp, m_interactive, m_scale_factor, Get121ScaleFactor());
			//restore the guard should restore settings after exit

			//clear = !glbin_settings.m_mem_swap ||
			//	(glbin_settings.m_mem_swap && flvr::TextureRenderer::get_clear_chan_buffer());

			//flvr::FramebufferStateGuard fbg(*chan_buffer);
			//bool not_done_loop = glbin_settings.m_mem_swap && !vr.get_done_loop(0);
			//chan_buffer->set_blend_enabled(true);
			//chan_buffer->set_blend_equation(not_done_loop ? flvr::BlendEquation::Max : flvr::BlendEquation::Add,
			//	not_done_loop ? flvr::BlendEquation::Max : flvr::BlendEquation::Add);
			////chan_buffer->set_blend_func(flvr::BlendFactor::One, flvr::BlendFactor::One);
			//chan_buffer->set_blend_func(flvr::BlendFactor::One,
			//	not_done_loop ? flvr::BlendFactor::One : flvr::BlendFactor::OneMinusSrcAlpha);
			//bind channel fbo for final composition
			chan_buffer->set_blend_func_all(
				flvr::BlendFactor::One, flvr::BlendFactor::OneMinusSrcAlpha,
				flvr::BlendFactor::One, flvr::BlendFactor::OneMinusSrcAlpha);
			glbin_framebuffer_manager.bind(chan_buffer);
			if (clear)
			{
				chan_buffer->clear_base(true, false);
				flvr::TextureRenderer::reset_clear_chan_buffer();
			}

			overlay_buffer->bind_texture(flvr::AttachmentPoint::Color(0), 0);
			if (main_mode == flvr::ColorMode::Colormap ||
				mask_mode == flvr::ColorMode::Colormap)
			{
				//2d adjustment
				img_shader = glbin_shader_manager.shader(gstImgShader,
					flvr::ShaderParams::Img(
						IMG_SHDR_GRADIENT_PROJ_MAP, vd->GetColormap()));
				assert(img_shader);
				img_shader->bind();

				double lo, hi;
				vd->GetColormapValues(lo, hi);
				img_shader->setLocalParam(
					6, lo, hi, hi - lo, vd->GetColormapInv());
				fluo::Color c = vd->GetColor();
				img_shader->setLocalParam(
					9, c.r(), c.g(), c.b(), 0.0);
				c = vd->GetMaskColor();
				img_shader->setLocalParam(
					16, c.r(), c.g(), c.b(), 0.0);
				img_shader->setLocalParam(
					18, vd->GetAlpha(), vd->GetAlphaPower(), vd->GetLuminance(), 0.0);
				//2d adjustment
			}
			else
			{
				img_shader = glbin_shader_manager.shader(gstImgShader,
					flvr::ShaderParams::Img(IMG_SHDR_TEXTURE_LOOKUP, 0));
				assert(img_shader);
				img_shader->bind();
			}

			DrawViewQuad();

			img_shader->unbind();

			overlay_buffer->unbind_texture(flvr::AttachmentPoint::Color(0));
		}

		std::vector<std::weak_ptr<VolumeData>> list;
		list.push_back(vd);
		if (shading)
		{
			DrawOverlayScatteringVolume(list);
			DrawOverlayShadingVolume(list);
		}
		if (shadow)
		{
			DrawOverlayShadowVolume(list);
		}
		if (outline)
		{
			DrawOverlayOutlineVolume(list);
		}

		//bind fbo for final composition
		//need alpha blending if colormap is on
		flvr::FramebufferStateGuard fbg(*data_buffer);
		data_buffer->set_color_mask(1, false, false, false, false);//prevent overriding depth for mesh
		glbin_framebuffer_manager.bind(data_buffer);

		if (glbin_settings.m_mem_swap)
		{
			//restore temp buffer to final buffer
			data_buffer->clear_base(true, false);
			auto temp_buffer = glbin_framebuffer_manager.framebuffer(gstRBTemporary);
			assert(temp_buffer);
			//bind tex from temp buffer
			//it becomes unprotected afterwards
			temp_buffer->bind_texture(flvr::AttachmentPoint::Color(0), 0);

			img_shader = glbin_shader_manager.shader(gstImgShader,
				flvr::ShaderParams::Img(IMG_SHDR_TEXTURE_LOOKUP, 0));
			assert(img_shader);
			img_shader->bind();

			DrawViewQuad();

			img_shader->unbind();
			temp_buffer->unbind_texture(flvr::AttachmentPoint::Color(0));
		}

		//build mipmap
		chan_buffer->generate_mipmap(flvr::AttachmentPoint::Color(0));
		chan_buffer->bind_texture(flvr::AttachmentPoint::Color(0), 0);

		data_buffer->set_blend_enabled(0, true);
		data_buffer->set_blend_equation(0, flvr::BlendEquation::Add, flvr::BlendEquation::Add);
		switch (m_channel_mix_mode)
		{
		case ChannelMixMode::Layered:
			data_buffer->set_blend_func(0,
				flvr::BlendFactor::One, flvr::BlendFactor::OneMinusSrcAlpha,
				flvr::BlendFactor::One, flvr::BlendFactor::OneMinusSrcAlpha);
			break;
		case ChannelMixMode::CompositeAdd:
			data_buffer->set_blend_func(0,
				flvr::BlendFactor::One, flvr::BlendFactor::One,
				flvr::BlendFactor::One, flvr::BlendFactor::One);
			break;
		}
		data_buffer->set_depth_test_enabled(false);
		data_buffer->apply_state();

		//2d adjustment
		img_shader = glbin_shader_manager.shader(gstImgShader,
			flvr::ShaderParams::Img(IMG_SHDR_BRIGHTNESS_CONTRAST_HDR, 0));
		assert(img_shader);
		img_shader->bind();

		fluo::Color gamma = vd->GetGammaColor();
		fluo::Color brightness = vd->GetBrightness();
		img_shader->setLocalParam(0, gamma.r(), gamma.g(), gamma.b(), 1.0);
		img_shader->setLocalParam(1, brightness.r(), brightness.g(), brightness.b(), 1.0);
		fluo::Color hdr = vd->GetHdr();
		img_shader->setLocalParam(2, hdr.r(), hdr.g(), hdr.b(), 0.0);
		//2d adjustment

		DrawViewQuad();

		img_shader->unbind();
		chan_buffer->unbind_texture(flvr::AttachmentPoint::Color(0));
	}

	void RenderView::DrawVolumeCompStandard(const std::weak_ptr<VolumeData>& vd_ptr, int peel)
	{
		auto vd = vd_ptr.lock();
		if (!vd)
			return;
		auto& vr = vd->GetVolumeRenderer();

		int nx, ny;
		GetRenderSize(nx, ny);
		fluo::Vector4i vp = { 0, 0, (GLint)nx, (GLint)ny };
		fluo::Vector4f clear_color;
		if (glbin_settings.m_clear_color_bg)
			clear_color = {
				static_cast<float>(m_bg_color.r()),
				static_cast<float>(m_bg_color.g()),
				static_cast<float>(m_bg_color.b()), 0.0f };
		else
			clear_color = { 0.0f, 0.0f, 0.0f, 0.0f };

		std::shared_ptr<flvr::ShaderProgram> img_shader;

		bool do_over = true;
		if (glbin_settings.m_mem_swap &&
			flvr::TextureRenderer::get_start_update_loop() &&
			!flvr::TextureRenderer::get_done_update_loop())
		{
			unsigned int rn_time = static_cast<unsigned int>(GET_TICK_COUNT());
			if (rn_time - flvr::TextureRenderer::get_st_time() >
				flvr::TextureRenderer::get_up_time())
				return;

			if (vr.get_done_loop(0))
				do_over = false;
		}

		auto data_buffer = glbin_framebuffer_manager.current();
		assert(data_buffer);
		auto chan_buffer = glbin_framebuffer_manager.framebuffer(
			flvr::FBRole::RenderColorMipmap, nx, ny, gstRBChannel);
		assert(chan_buffer);

		if (do_over)
		{
			//before rendering this channel, save final buffer to temp buffer
			if (glbin_settings.m_mem_swap &&
				flvr::TextureRenderer::get_start_update_loop() &&
				flvr::TextureRenderer::get_save_final_buffer())
			{
				flvr::TextureRenderer::reset_save_final_buffer();

				//bind temporary framebuffer for comp in stream mode
				auto temp_buffer = glbin_framebuffer_manager.framebuffer(
					flvr::FBRole::RenderColor, nx, ny, gstRBTemporary);
				assert(temp_buffer);
				flvr::FramebufferStateGuard fbg2(*temp_buffer);
				temp_buffer->set_blend_enabled_all(false);
				glbin_framebuffer_manager.bind(temp_buffer);
				temp_buffer->clear_base(true, false);
				//auto data_buffer = GetDataFramebuffer();
				data_buffer->bind_texture(flvr::AttachmentPoint::Color(0), 0);

				img_shader = glbin_shader_manager.shader(gstImgShader,
					flvr::ShaderParams::Img(IMG_SHDR_TEXTURE_LOOKUP, 0));
				assert(img_shader);
				img_shader->bind();

				DrawViewQuad();

				img_shader->unbind();
				data_buffer->unbind_texture(flvr::AttachmentPoint::Color(0));
			}

			//bind the fbo
			//chan_buffer->set_blend_enabled(true);
			//chan_buffer->set_blend_equation(flvr::BlendEquation::Add, flvr::BlendEquation::Add);
			chan_buffer->set_blend_func_all(
				flvr::BlendFactor::One, flvr::BlendFactor::OneMinusSrcAlpha,
				flvr::BlendFactor::One, flvr::BlendFactor::OneMinusSrcAlpha);
			glbin_framebuffer_manager.bind(chan_buffer);

			if (!glbin_settings.m_mem_swap ||
				(glbin_settings.m_mem_swap &&
					flvr::TextureRenderer::get_clear_chan_buffer()))
			{
				chan_buffer->clear_base(true, false);
				flvr::TextureRenderer::reset_clear_chan_buffer();
			}

			vr.set_depth_peel(peel);
			vr.set_fog_color(glbin_settings.m_clear_color_bg ? m_bg_color : fluo::Color(0.0));
			vd->SetStreamMode(0);
			vd->SetMatrices(m_mv_mat, m_proj_mat, m_tex_mat);
			vd->SetFog(m_use_fog, m_fog_intensity, m_fog_start, m_fog_end);
			vd->SetViewport(vp);
			vd->SetClearColor(clear_color);
			vd->Draw(!m_persp, m_interactive, m_scale_factor, Get121ScaleFactor());
		}

		std::vector<std::weak_ptr<VolumeData>> list;
		list.push_back(vd);
		DrawOverlayScatteringVolume(list);
		if (vd->GetShadowEnable())
		{
			DrawOverlayShadowVolume(list);
		}
		if (vd->GetOutline())
		{
			DrawOverlayOutlineVolume(list);
		}

		//bind fbo for final composition
		glbin_framebuffer_manager.bind(data_buffer);
		flvr::FramebufferStateGuard fbg(*data_buffer);

		if (glbin_settings.m_mem_swap)
		{
			//restore temp buffer to final buffer
			data_buffer->clear_base(true, false);
			auto temp_buffer = glbin_framebuffer_manager.framebuffer(gstRBTemporary);
			assert(temp_buffer);
			//temp buffer becomes unused after texture is bound
			//ok to unprotect
			temp_buffer->bind_texture(flvr::AttachmentPoint::Color(0), 0);
			flvr::FramebufferStateGuard fbg2(*data_buffer);
			data_buffer->set_blend_enabled(0, false);
			data_buffer->apply_state();

			img_shader = glbin_shader_manager.shader(gstImgShader,
				flvr::ShaderParams::Img(IMG_SHDR_TEXTURE_LOOKUP, 0));
			assert(img_shader);
			img_shader->bind();

			DrawViewQuad();

			img_shader->unbind();
			temp_buffer->unbind_texture(flvr::AttachmentPoint::Color(0));
		}

		chan_buffer->generate_mipmap(flvr::AttachmentPoint::Color(0));
		chan_buffer->bind_texture(flvr::AttachmentPoint::Color(0), 0);

		data_buffer->set_color_mask(1, false, false, false, false);//prevent overriding depth for mesh
		data_buffer->set_blend_enabled(0, true);
		data_buffer->set_blend_equation(0, flvr::BlendEquation::Add, flvr::BlendEquation::Add);
		flvr::BlendFactor dst_factor =
			m_channel_mix_mode == ChannelMixMode::CompositeAdd ?
			flvr::BlendFactor::One : flvr::BlendFactor::OneMinusSrcAlpha;
		data_buffer->set_blend_func(0,
			flvr::BlendFactor::One, dst_factor,
			flvr::BlendFactor::One, dst_factor);
		data_buffer->set_depth_test_enabled(false);
		data_buffer->apply_state();

		//2d adjustment
		img_shader = glbin_shader_manager.shader(gstImgShader,
			flvr::ShaderParams::Img(IMG_SHDR_BRIGHTNESS_CONTRAST_HDR, 0));
		assert(img_shader);
		img_shader->bind();

		fluo::Color gamma = vd->GetGammaColor();
		fluo::Color brightness = vd->GetBrightness();
		img_shader->setLocalParam(0, gamma.r(), gamma.g(), gamma.b(), 1.0);
		img_shader->setLocalParam(1, brightness.r(), brightness.g(), brightness.b(), 1.0);
		fluo::Color hdr = vd->GetHdr();
		img_shader->setLocalParam(2, hdr.r(), hdr.g(), hdr.b(), 0.0);
		//2d adjustment

		DrawViewQuad();

		img_shader->unbind();
		chan_buffer->unbind_texture(flvr::AttachmentPoint::Color(0));
	}

	void RenderView::DrawOverlayShadingVolume(const std::vector<std::weak_ptr<VolumeData>>& list)
	{
		if (list.empty())
			return;
		if (glbin_settings.m_mem_swap &&
			!flvr::TextureRenderer::get_done_current_chan())
			return;

		int nx, ny;
		GetRenderSize(nx, ny);
		fluo::Vector4i vp = { 0, 0, (GLint)nx, (GLint)ny };
		fluo::Vector4f clear_color = { 1.0f, 1.0f, 1.0f, 1.0f };

		bool has_shading = false;
		std::vector<std::weak_ptr<VolumeData>> local_list;
		//generate list
		for (auto it = list.begin(); it != list.end(); ++it)
		{
			auto vd = it->lock();
			if (vd && vd->GetShadingEnable())
			{
				local_list.push_back(vd);
				has_shading = true;
			}
		}

		if (!has_shading)
			return;

		//if (glbin_settings.m_mem_swap &&
		//	flvr::TextureRenderer::get_start_update_loop() &&
		//	!flvr::TextureRenderer::get_done_update_loop())
		//{
		//	unsigned int rn_time = GET_TICK_COUNT();
		//	if (rn_time - flvr::TextureRenderer::get_st_time() >
		//		flvr::TextureRenderer::get_up_time())
		//		return;
		//	if (vd->GetVolumeRenderer().get_done_loop(2))
		//		return;
		//}

		//shading pass
		auto overlay_buffer = glbin_framebuffer_manager.framebuffer(
			flvr::FBRole::RenderColor, nx, ny, gstRBOverlay);
		assert(overlay_buffer);
		flvr::FramebufferStateGuard fbg(*overlay_buffer);
		overlay_buffer->set_clear_color(clear_color);
		glbin_framebuffer_manager.bind(overlay_buffer);

		if (!glbin_settings.m_mem_swap ||
			(glbin_settings.m_mem_swap &&
				flvr::TextureRenderer::get_clear_chan_buffer()))
		{
			overlay_buffer->clear_base(true, false);
			flvr::TextureRenderer::reset_clear_chan_buffer();
		}

		if (local_list.size() == 1)
		{
			auto vd = local_list[0].lock();
			assert(vd);
			auto& vr = vd->GetVolumeRenderer();

			//save
			flvr::RenderModeGuard rmg(vr);
			//set to draw white shading
			vr.set_shading(true);
			vr.set_solid(false);
			vr.set_mode(flvr::RenderMode::Overlay);
			vr.set_main_mode(flvr::ColorMode::SingleColor);
			vr.set_color(fluo::Color(1.0));
			//draw
			vd->SetStreamMode(2);
			vd->SetMatrices(m_mv_mat, m_proj_mat, m_tex_mat);
			vd->SetFog(m_use_fog, m_fog_intensity, m_fog_start, m_fog_end);
			vd->SetViewport(vp);
			vd->SetClearColor(clear_color);
			vd->Draw(!m_persp, m_interactive, m_scale_factor, Get121ScaleFactor());
		}
		else if (!local_list.empty())
		{
			assert(m_mvr);

			m_mvr->clear_vr();
			std::list<flvr::RenderModeGuard> guards;
			for (auto it = local_list.begin(); it != local_list.end(); ++it)
			{
				auto vd = it->lock();
				if (!vd)
					continue;
				auto& vr = vd->GetVolumeRenderer();

				//save
				guards.emplace_back(vr);
				vr.set_shading(true);
				vr.set_solid(false);
				vr.set_mode(flvr::RenderMode::Overlay);
				vr.set_main_mode(flvr::ColorMode::SingleColor);
				vr.set_color(fluo::Color(1.0));
				vd->SetStreamMode(2);
				vd->SetMatrices(m_mv_mat, m_proj_mat, m_tex_mat);
				vd->SetFog(m_use_fog, m_fog_intensity, m_fog_start, m_fog_end);
				m_mvr->add_vr(&vr);
				m_mvr->SetNoiseRed(vr.GetNoiseRed());
			}
			//draw
			m_mvr->set_viewport(vp);
			m_mvr->set_clear_color(clear_color);
			m_mvr->draw(glbin_settings.m_test_wiref, m_interactive, !m_persp, m_intp);
		}

		if (!glbin_settings.m_mem_swap ||
			(glbin_settings.m_mem_swap &&
				flvr::TextureRenderer::get_clear_chan_buffer()))
		{
			//bind fbo for final composition
			auto chan_buffer = glbin_framebuffer_manager.framebuffer(gstRBChannel);
			assert(chan_buffer);
			flvr::FramebufferStateGuard fbg2(*chan_buffer);
			chan_buffer->set_blend_enabled_all(true);
			chan_buffer->set_blend_func_all(
				flvr::BlendFactor::Zero, flvr::BlendFactor::SrcColor,
				flvr::BlendFactor::Zero, flvr::BlendFactor::SrcColor);
			glbin_framebuffer_manager.bind(chan_buffer);

			overlay_buffer->bind_texture(flvr::AttachmentPoint::Color(0), 0);

			auto img_shader = glbin_shader_manager.shader(gstImgShader,
				flvr::ShaderParams::Img(IMG_SHDR_TEXTURE_LOOKUP, 0));
			assert(img_shader);
			img_shader->bind();

			DrawViewQuad();

			img_shader->unbind();
			overlay_buffer->unbind_texture(flvr::AttachmentPoint::Color(0));
		}
	}

	void RenderView::DrawOverlayScatteringVolume(const std::vector<std::weak_ptr<VolumeData>>& list)
	{
		if (list.empty())
			return;
		if (glbin_settings.m_mem_swap &&
			!flvr::TextureRenderer::get_done_current_chan())
			return;

		int nx, ny;
		GetRenderSize(nx, ny);
		fluo::Vector4i vp = { 0, 0, (GLint)nx, (GLint)ny };
		fluo::Vector4f clear_color = { 1.0f, 1.0f, 1.0f, 1.0f };

		bool has_shading = false;
		std::vector<std::weak_ptr<VolumeData>> local_list;
		//generate list
		for (auto it = list.begin(); it != list.end(); ++it)
		{
			auto vd = it->lock();
			if (vd && vd->GetShadingEnable())
			{
				local_list.push_back(vd);
				has_shading = true;
			}
		}

		if (!has_shading)
			return;

		std::string buf_name;
		if (!local_list.empty())
		{
			auto vd = local_list[0].lock();
			assert(vd);
			auto& vr = vd->GetVolumeRenderer();
			buf_name = vr.get_buffer_name();
		}
		if (buf_name.empty())
			return;

		auto blend_buffer = glbin_framebuffer_manager.framebuffer(buf_name);
		assert(blend_buffer);

		if (!glbin_settings.m_mem_swap ||
			(glbin_settings.m_mem_swap &&
				flvr::TextureRenderer::get_clear_chan_buffer()))
		{
			//shadow pass
			//bind the fbo
			auto fx_mip_buffer = glbin_framebuffer_manager.framebuffer(
				flvr::FBRole::RenderColorMipmap, nx, ny, gstRBFxMip);
			assert(fx_mip_buffer);
			fx_mip_buffer->set_blend_enabled_all(false);
			glbin_framebuffer_manager.bind(fx_mip_buffer);
			fx_mip_buffer->clear_base(true, false);

			blend_buffer->bind_texture(flvr::AttachmentPoint::Color(1), 0);

			auto img_shader = glbin_shader_manager.shader(gstImgShader,
				flvr::ShaderParams::Img(IMG_SHDR_DEPTH_ACC_TO_DEPTH, 0));
			assert(img_shader);
			img_shader->bind();

			DrawViewQuad();

			img_shader->unbind();
			blend_buffer->unbind_texture(flvr::AttachmentPoint::Color(1));

			//bind fbo for final composition
			auto chan_buffer = glbin_framebuffer_manager.framebuffer(gstRBChannel);
			assert(chan_buffer);
			flvr::FramebufferStateGuard fbg2(*chan_buffer);
			chan_buffer->set_blend_enabled(0, true);
			chan_buffer->set_blend_equation(0,
				flvr::BlendEquation::Add, flvr::BlendEquation::Add);
			chan_buffer->set_blend_func(0,
				flvr::BlendFactor::DstColor, flvr::BlendFactor::Zero,
				flvr::BlendFactor::Zero, flvr::BlendFactor::One);
			glbin_framebuffer_manager.bind(chan_buffer);

			fx_mip_buffer->generate_mipmap(flvr::AttachmentPoint::Color(0));
			fx_mip_buffer->bind_texture(flvr::AttachmentPoint::Color(0), 0);

			//2d adjustment
			img_shader = glbin_shader_manager.shader(gstImgShader,
				flvr::ShaderParams::Img(IMG_SHDR_DEPTH_TO_SCATTERING, 0));
			assert(img_shader);
			img_shader->bind();

			img_shader->setLocalParam(0, 1.0 / nx, 1.0 / ny, 3.5, 9.0);
			img_shader->setLocalParam(1, 2.0, 2.0, 1.5, 1.0);

			DrawViewQuad();

			img_shader->unbind();
			fx_mip_buffer->unbind_texture(flvr::AttachmentPoint::Color(0));
		}
	}

	void RenderView::DrawOverlayShadowVolume(const std::vector<std::weak_ptr<VolumeData>>& list)
	{
		if (list.empty())
			return;
		if (glbin_settings.m_mem_swap &&
			!flvr::TextureRenderer::get_done_current_chan())
			return;

		int nx, ny;
		GetRenderSize(nx, ny);
		fluo::Vector4i vp = { 0, 0, (GLint)nx, (GLint)ny };
		fluo::Vector4f clear_color = { 1.0f, 1.0f, 1.0f, 1.0f };

		bool has_shadow = false;
		std::vector<std::weak_ptr<VolumeData>> local_list;
		//generate list
		for (auto it = list.begin(); it != list.end(); ++it)
		{
			auto vd = it->lock();
			if (vd && vd->GetShadowEnable())
			{
				local_list.push_back(vd);
				has_shadow = true;
			}
		}

		if (!has_shadow)
			return;

		std::string buf_name;
		double shadow_darkness = 0.0;
		if (!local_list.empty())
		{
			auto vd = local_list[0].lock();
			assert(vd);
			shadow_darkness = vd->GetShadowIntensity();
			auto& vr = vd->GetVolumeRenderer();
			buf_name = vr.get_buffer_name();
		}
		if (buf_name.empty())
			return;

		auto blend_buffer = glbin_framebuffer_manager.framebuffer(buf_name);
		assert(blend_buffer);

		if (!glbin_settings.m_mem_swap ||
			(glbin_settings.m_mem_swap &&
				flvr::TextureRenderer::get_clear_chan_buffer()))
		{
			//shadow pass
			//bind the fbo
			auto fx_mip_buffer = glbin_framebuffer_manager.framebuffer(
				flvr::FBRole::RenderColorMipmap, nx, ny, gstRBFxMip);
			assert(fx_mip_buffer);
			fx_mip_buffer->set_blend_enabled_all(false);
			glbin_framebuffer_manager.bind(fx_mip_buffer);
			fx_mip_buffer->clear_base(true, false);

			blend_buffer->bind_texture(flvr::AttachmentPoint::Color(1), 0);

			//2d adjustment
			auto img_shader = glbin_shader_manager.shader(gstImgShader,
				flvr::ShaderParams::Img(IMG_SHDR_DEPTH_ACC_TO_GRADIENT, 0));
			assert(img_shader);
			img_shader->bind();

			img_shader->setLocalParam(0, 1.0 / nx, 1.0 / ny, 1.0, 0.0);
			img_shader->setLocalParam(1,
				glbin_settings.m_shadow_dir_x,
				glbin_settings.m_shadow_dir_y, 0.0, 0.0);
			//2d adjustment

			DrawViewQuad();

			img_shader->unbind();
			blend_buffer->unbind_texture(flvr::AttachmentPoint::Color(1));

			//bind fbo for final composition
			auto chan_buffer = glbin_framebuffer_manager.framebuffer(gstRBChannel);
			assert(chan_buffer);
			flvr::FramebufferStateGuard fbg2(*chan_buffer);
			chan_buffer->set_blend_enabled(0, true);
			chan_buffer->set_blend_equation(0,
				flvr::BlendEquation::Add, flvr::BlendEquation::Add);
			chan_buffer->set_blend_func(0,
				flvr::BlendFactor::DstColor, flvr::BlendFactor::Zero,
				flvr::BlendFactor::Zero, flvr::BlendFactor::One);
			glbin_framebuffer_manager.bind(chan_buffer);

			fx_mip_buffer->generate_mipmap(flvr::AttachmentPoint::Color(0));
			fx_mip_buffer->bind_texture(flvr::AttachmentPoint::Color(0), 0);

			//2d adjustment
			img_shader = glbin_shader_manager.shader(gstImgShader,
				flvr::ShaderParams::Img(IMG_SHDR_GRADIENT_TO_SHADOW, 0));
			assert(img_shader);
			img_shader->bind();

			img_shader->setLocalParam(0, 1.0 / nx, 1.0 / ny, std::max(m_scale_factor, 1.0), 0.0);
			img_shader->setLocalParam(1, std::sqrt(shadow_darkness), 4.0, 0.0, 0.0);
			//2d adjustment

			DrawViewQuad();

			img_shader->unbind();
			fx_mip_buffer->unbind_texture(flvr::AttachmentPoint::Color(0));
		}
	}

	void RenderView::DrawOverlayOutlineVolume(const std::vector<std::weak_ptr<VolumeData>>& list)
	{
		if (list.empty())
			return;
		if (glbin_settings.m_mem_swap &&
			!flvr::TextureRenderer::get_done_current_chan())
			return;

		int nx, ny;
		GetRenderSize(nx, ny);
		fluo::Vector4i vp = { 0, 0, (GLint)nx, (GLint)ny };
		fluo::Vector4f clear_color = { 1.0f, 1.0f, 1.0f, 1.0f };

		bool has_outline = false;
		std::vector<std::weak_ptr<VolumeData>> local_list;
		//generate list
		for (auto it = list.begin(); it != list.end(); ++it)
		{
			auto vd = it->lock();
			if (vd && vd->GetOutline())
			{
				local_list.push_back(vd);
				has_outline = true;
			}
		}

		if (!has_outline)
			return;

		std::string buf_name;
		if (!local_list.empty())
		{
			auto vd = local_list[0].lock();
			assert(vd);
			auto& vr = vd->GetVolumeRenderer();
			buf_name = vr.get_buffer_name();
		}
		if (buf_name.empty())
			return;

		auto blend_buffer = glbin_framebuffer_manager.framebuffer(buf_name);
		assert(blend_buffer);

		if (!glbin_settings.m_mem_swap ||
			(glbin_settings.m_mem_swap &&
				flvr::TextureRenderer::get_clear_chan_buffer()))
		{
			//shadow pass
			//bind the fbo
			auto fx_mip_buffer = glbin_framebuffer_manager.framebuffer(
				flvr::FBRole::RenderColorMipmap, nx, ny, gstRBFxMip);
			assert(fx_mip_buffer);
			fx_mip_buffer->set_blend_enabled_all(false);
			glbin_framebuffer_manager.bind(fx_mip_buffer);
			fx_mip_buffer->clear_base(true, false);

			blend_buffer->bind_texture(flvr::AttachmentPoint::Color(1), 0);

			auto img_shader = glbin_shader_manager.shader(gstImgShader,
				flvr::ShaderParams::Img(IMG_SHDR_DEPTH_ACC_TO_DEPTH, 0));
			assert(img_shader);
			img_shader->bind();

			DrawViewQuad();

			img_shader->unbind();
			blend_buffer->unbind_texture(flvr::AttachmentPoint::Color(1));

			//bind fbo for final composition
			auto chan_buffer = glbin_framebuffer_manager.framebuffer(gstRBChannel);
			assert(chan_buffer);
			flvr::FramebufferStateGuard fbg2(*chan_buffer);
			chan_buffer->set_blend_enabled(0, true);
			chan_buffer->set_blend_equation(0,
				flvr::BlendEquation::Add, flvr::BlendEquation::Add);
			chan_buffer->set_blend_func(0,
				flvr::BlendFactor::SrcAlpha, flvr::BlendFactor::OneMinusSrcAlpha,
				flvr::BlendFactor::Zero, flvr::BlendFactor::One);
			glbin_framebuffer_manager.bind(chan_buffer);

			fx_mip_buffer->bind_texture(flvr::AttachmentPoint::Color(0), 0);

			//2d adjustment
			img_shader = glbin_shader_manager.shader(gstImgShader,
				flvr::ShaderParams::Img(IMG_SHDR_DEPTH_TO_OUTLINES, 0));
			assert(img_shader);
			img_shader->bind();

			img_shader->setLocalParam(0, 1.0 / nx, 1.0 / ny, 0.2, 0.35);
			fluo::Color c = GetTextColor();
			img_shader->setLocalParam(1, c.r(), c.g(), c.b(), 1.0);

			DrawViewQuad();

			img_shader->unbind();
			fx_mip_buffer->unbind_texture(flvr::AttachmentPoint::Color(0));
		}
	}

#endif