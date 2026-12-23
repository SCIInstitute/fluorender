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
#include <RenderView.h>

using namespace flrd;

void VolumeTaskRenderer::render()
{
	auto view = context_->view.lock();
	if (!view)
		return;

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

#endif