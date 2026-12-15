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

#include <RenderTaskBuilder.h>
#include <RenderView.h>
#include <VolumeData.h>
#include <VolumeGroup.h>
#include <VolumePyramid.h>
#include <DrawBrickTask.h>

void RenderTaskBuilder::build()
{
	auto view = view_.lock();
	if (!view)
		return;

	auto channel_mix_mode = view->GetChannelMixMode();
	switch (channel_mix_mode)
	{
	case ChannelMixMode::Layered:
		buildLayered();
		break;
	case ChannelMixMode::Depth:
		buildDepth();
		break;
	}
	view->SetCurrentBrick(0);
}

void RenderTaskBuilder::buildLayered()
{
	auto view = view_.lock();
	if (!view)
		return;

	auto& layer_list = view->GetLayerList();
	for (auto it = m_layer_list.rbegin(); it != m_layer_list.rend(); ++it)
	{
		if (!(*it))
			continue;
		switch ((*it)->IsA())
		{
		case 2://volume data (this won't happen now)
		{
			auto vd = std::dynamic_pointer_cast<VolumeData>(*it);
			std::vector<VolumeLoaderData> tmp_shade;
			std::vector<VolumeLoaderData> tmp_shadow;
			if (vd && vd->GetDisp() && vd->isBrxml())
			{
				flvr::Texture* tex = vd->GetTexture();
				if (!tex)
					continue;
				fluo::Ray view_ray = vd->GetVR()->compute_view();
				std::vector<flvr::TextureBrick*>* bricks = tex->get_sorted_bricks(view_ray, !m_persp);
				if (!bricks || bricks->size() == 0)
					continue;
				int mode = vd->GetRenderMode() == flvr::RenderMode::Mip ? 1 : 0;
				bool shade = (mode == 1 && vd->GetShadingEnable());
				bool shadow = vd->GetShadowEnable();
				for (size_t j = 0; j < bricks->size(); j++)
				{
					VolumeLoaderData d = {};
					flvr::TextureBrick* b = (*bricks)[j];
					if (b->get_disp())
					{
						d.brick = b;
						d.finfo = tex->GetFileName(b->getID());
						d.vd = vd.get();
						if (!b->drawn(mode))
						{
							d.mode = mode;
							queues.push_back(d);
						}
						if (shade && !b->drawn(2))
						{
							d.mode = 2;
							tmp_shade.push_back(d);
						}
						if (shadow && !b->drawn(3))
						{
							d.mode = 3;
							tmp_shadow.push_back(d);
						}
					}
				}
				if (!tmp_shade.empty()) queues.insert(queues.end(), tmp_shade.begin(), tmp_shade.end());
				if (!tmp_shadow.empty())
				{
					if (glbin_settings.m_update_order == 1)
					{
						int order = glbin_settings.m_update_order;
						glbin_settings.m_update_order = 0;
						fluo::Ray view_ray = vd->GetVR()->compute_view();
						tex->set_sort_bricks();
						tex->get_sorted_bricks(view_ray, !m_persp); //recalculate brick.d_
						tex->set_sort_bricks();
						glbin_settings.m_update_order = order;
						std::sort(tmp_shadow.begin(), tmp_shadow.end(), VolumeLoader::sort_data_asc);
					}
					queues.insert(queues.end(), tmp_shadow.begin(), tmp_shadow.end());
				}
			}
		}
		break;
		case 5://group
		{
			std::vector<std::shared_ptr<VolumeData>> list;
			auto group = std::dynamic_pointer_cast<VolumeGroup>(*it);
			if (!group->GetDisp())
				continue;
			for (int j = group->GetVolumeNum(); j > 0; --j)
			{
				auto vd = group->GetVolumeData(j - 1);
				if (!vd || !vd->GetDisp() || !vd->isBrxml())
					continue;
				flvr::Texture* tex = vd->GetTexture();
				if (!tex)
					continue;
				fluo::Ray view_ray = vd->GetVR()->compute_view();
				std::vector<flvr::TextureBrick*>* bricks = tex->get_sorted_bricks(view_ray, !m_persp);
				if (!bricks || bricks->size() == 0)
					continue;
				list.push_back(vd);
			}
			if (list.empty())
				continue;

			std::vector<VolumeLoaderData> tmp_q;
			std::vector<VolumeLoaderData> tmp_shade;
			std::vector<VolumeLoaderData> tmp_shadow;
			if (group->GetChannelMixMode() == ChannelMixMode::Depth)
			{
				for (size_t k = 0; k < list.size(); k++)
				{
					auto vd = list[k];
					flvr::Texture* tex = vd->GetTexture();
					fluo::Ray view_ray = vd->GetVR()->compute_view();
					std::vector<flvr::TextureBrick*>* bricks = tex->get_sorted_bricks(view_ray, !m_persp);
					int mode = vd->GetRenderMode() == flvr::RenderMode::Mip ? 1 : 0;
					bool shade = (mode == 1 && vd->GetShadingEnable());
					bool shadow = vd->GetShadowEnable();
					for (size_t j = 0; j < bricks->size(); j++)
					{
						VolumeLoaderData d = {};
						flvr::TextureBrick* b = (*bricks)[j];
						if (b->get_disp())
						{
							d.brick = b;
							d.finfo = tex->GetFileName(b->getID());
							d.vd = vd.get();
							if (!b->drawn(mode))
							{
								d.mode = mode;
								tmp_q.push_back(d);
							}
							if (shade && !b->drawn(2))
							{
								d.mode = 2;
								tmp_shade.push_back(d);
							}
							if (shadow && !b->drawn(3))
							{
								d.mode = 3;
								tmp_shadow.push_back(d);
							}
						}
					}
				}
				if (!tmp_q.empty())
				{
					if (glbin_settings.m_update_order == 1)
						std::sort(tmp_q.begin(), tmp_q.end(), VolumeLoader::sort_data_dsc);
					else if (glbin_settings.m_update_order == 0)
						std::sort(tmp_q.begin(), tmp_q.end(), VolumeLoader::sort_data_asc);
					queues.insert(queues.end(), tmp_q.begin(), tmp_q.end());
				}
				if (!tmp_shade.empty())
				{
					if (glbin_settings.m_update_order == 1)
						std::sort(tmp_shade.begin(), tmp_shade.end(), VolumeLoader::sort_data_dsc);
					else if (glbin_settings.m_update_order == 0)
						std::sort(tmp_shade.begin(), tmp_shade.end(), VolumeLoader::sort_data_asc);
					queues.insert(queues.end(), tmp_shade.begin(), tmp_shade.end());
				}
				if (!tmp_shadow.empty())
				{
					if (glbin_settings.m_update_order == 1)
					{
						int order = glbin_settings.m_update_order;
						glbin_settings.m_update_order = 0;
						for (size_t k = 0; k < list.size(); k++)
						{
							fluo::Ray view_ray = list[k]->GetVR()->compute_view();
							list[k]->GetTexture()->set_sort_bricks();
							list[k]->GetTexture()->get_sorted_bricks(view_ray, !m_persp); //recalculate brick.d_
							list[k]->GetTexture()->set_sort_bricks();
						}
						glbin_settings.m_update_order = order;
						std::sort(tmp_shadow.begin(), tmp_shadow.end(), VolumeLoader::sort_data_asc);
					}
					else if (glbin_settings.m_update_order == 0)
						std::sort(tmp_shadow.begin(), tmp_shadow.end(), VolumeLoader::sort_data_asc);
					queues.insert(queues.end(), tmp_shadow.begin(), tmp_shadow.end());
				}
			}
			else
			{
				for (size_t j = 0; j < list.size(); j++)
				{
					auto vd = list[j];
					flvr::Texture* tex = vd->GetTexture();
					fluo::Ray view_ray = vd->GetVR()->compute_view();
					std::vector<flvr::TextureBrick*>* bricks = tex->get_sorted_bricks(view_ray, !m_persp);
					int mode = vd->GetRenderMode() == flvr::RenderMode::Mip ? 1 : 0;
					bool shade = (mode == 1 && vd->GetShadingEnable());
					bool shadow = vd->GetShadowEnable();
					for (size_t k = 0; k < bricks->size(); k++)
					{
						VolumeLoaderData d = {};
						flvr::TextureBrick* b = (*bricks)[k];
						if (b->get_disp())
						{
							d.brick = b;
							d.finfo = tex->GetFileName(b->getID());
							d.vd = vd.get();
							if (!b->drawn(mode))
							{
								d.mode = mode;
								queues.push_back(d);
							}
							if (shade && !b->drawn(2))
							{
								d.mode = 2;
								tmp_shade.push_back(d);
							}
							if (shadow && !b->drawn(3))
							{
								d.mode = 3;
								tmp_shadow.push_back(d);
							}
						}
					}
					if (!tmp_shade.empty()) queues.insert(queues.end(), tmp_shade.begin(), tmp_shade.end());
					if (!tmp_shadow.empty())
					{
						if (glbin_settings.m_update_order == 1)
						{
							int order = glbin_settings.m_update_order;
							glbin_settings.m_update_order = 0;
							fluo::Ray view_ray = vd->GetVR()->compute_view();
							tex->set_sort_bricks();
							tex->get_sorted_bricks(view_ray, !m_persp); //recalculate brick.d_
							tex->set_sort_bricks();
							glbin_settings.m_update_order = order;
							std::sort(tmp_shadow.begin(), tmp_shadow.end(), VolumeLoader::sort_data_asc);
						}
						queues.insert(queues.end(), tmp_shadow.begin(), tmp_shadow.end());
					}
				}
			}

		}
		break;
		}
	}
}

void RenderTaskBuilder::buildDepth()
{
	auto view = view_.lock();
	if (!view)
		return;

	//build task list based on the current volume data
	auto& task_list = view->GetTaskList();
	task_list.clear();
	auto vd = view->GetDepthVolume();
	if (!vd)
		return;
		auto pyramid = vd->GetPyramid();
		bool persp = view->GetPersp();
		fluo::Ray view_ray = view->GetViewRay();
		auto bricks = pyramid->get_sorted_bricks(view_ray, !persp);

		//build task for each brick
		for (auto& b : bricks)
		{
			auto task = std::make_unique<flvr::DrawBrickTask>();
			task->setBrick(b);
			task_list.push_back(std::move(task));
		}

		for (auto it = vol_list.begin(); it != vol_list.end(); ++it)
		{
			auto vd = it->lock();
			if (!vd || !vd->GetDisp())
				continue;
			flvr::Texture* tex = vd->GetTexture();
			if (!tex)
				continue;
			std::vector<flvr::TextureBrick*>* bricks = tex->get_bricks();
			if (!bricks || bricks->size() == 0)
				continue;
			list.push_back(vd);
		}

		std::vector<VolumeLoaderData> tmp_shade;
		std::vector<VolumeLoaderData> tmp_shadow;
		for (auto& vd : list)
		{
			flvr::Texture* tex = vd->GetTexture();
			fluo::Ray view_ray = vd->GetVR()->compute_view();
			std::vector<flvr::TextureBrick*>* bricks = tex->get_sorted_bricks(view_ray, !m_persp);
			int mode = vd->GetRenderMode() == flvr::RenderMode::Mip ? 1 : 0;
			bool shade = (mode == 1 && vd->GetShadingEnable());
			bool shadow = vd->GetShadowEnable();
			for (size_t j = 0; j < bricks->size(); ++j)
			{
				VolumeLoaderData d = {};
				flvr::TextureBrick* b = (*bricks)[j];
				if (b->get_disp())
				{
					d.brick = b;
					d.finfo = tex->GetFileName(b->getID());
					d.vd = vd.get();
					if (!b->drawn(mode))
					{
						d.mode = mode;
						queues.push_back(d);
					}
					if (shade && !b->drawn(2))
					{
						d.mode = 2;
						tmp_shade.push_back(d);
					}
					if (shadow && !b->drawn(3))
					{
						d.mode = 3;
						tmp_shadow.push_back(d);
					}
				}
			}
		}
		if (glbin_settings.m_update_order == 1)
			std::sort(queues.begin(), queues.end(), VolumeLoader::sort_data_dsc);
		else if (glbin_settings.m_update_order == 0)
			std::sort(queues.begin(), queues.end(), VolumeLoader::sort_data_asc);

		if (!tmp_shade.empty())
		{
			if (glbin_settings.m_update_order == 1)
				std::sort(tmp_shade.begin(), tmp_shade.end(), VolumeLoader::sort_data_dsc);
			else if (glbin_settings.m_update_order == 0)
				std::sort(tmp_shade.begin(), tmp_shade.end(), VolumeLoader::sort_data_asc);
			queues.insert(queues.end(), tmp_shade.begin(), tmp_shade.end());
		}
		if (!tmp_shadow.empty())
		{
			if (glbin_settings.m_update_order == 1)
			{
				int order = glbin_settings.m_update_order;
				glbin_settings.m_update_order = 0;
				for (size_t i = 0; i < list.size(); i++)
				{
					fluo::Ray view_ray = list[i]->GetVR()->compute_view();
					list[i]->GetTexture()->set_sort_bricks();
					list[i]->GetTexture()->get_sorted_bricks(view_ray, !m_persp); //recalculate brick.d_
					list[i]->GetTexture()->set_sort_bricks();
				}
				glbin_settings.m_update_order = order;
				std::sort(tmp_shadow.begin(), tmp_shadow.end(), VolumeLoader::sort_data_asc);
			}
			else if (glbin_settings.m_update_order == 0)
				std::sort(tmp_shadow.begin(), tmp_shadow.end(), VolumeLoader::sort_data_asc);
			queues.insert(queues.end(), tmp_shadow.begin(), tmp_shadow.end());
		}
}

{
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

}