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
#include <DrawSingleBrickTask.h>
#include <DrawMultipleBricksTask.h>
#include <DrawFramebufferTask.h>
#include <DrawSingleBrickShadingTask.h>
#include <DrawMultipleBricksShadingTask.h>

void RenderTaskBuilder::build()
{
	auto view = view_.lock();
	if (!view)
		return;

	if (!view->GetTaskListDirty())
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
	view->SetCurrentTask(0);

	view->SetTaskListDirty(false);
}

void RenderTaskBuilder::buildLayered()
{
	auto view = view_.lock();
	if (!view)
		return;

	auto& layer_list = view->GetLayerList();
	for (auto it = layer_list.rbegin(); it != layer_list.rend(); ++it)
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

	if (view->GetAnyVolumeInMip())
		buildDepthMip();
	else
		buildDepthStandard();
}

void RenderTaskBuilder::buildDepthMip()
{
	auto view = view_.lock();

	auto& task_list = view->GetTaskList();
	auto& vd_list = view->GetVolumeList();
	if (vd_list.empty())
		return;

	auto& grid = view->GetSpatialGrid();
	auto& box_list = grid.getBoxes();
	if (box_list.empty())
		return;

	for (auto& box : box_list)
	{
		if (vd_list.size() > 1)
		{
			//multiple renderer
			auto task = std::make_unique<flvr::DrawMultipleBricksTask>();
			task_list.push_back(std::move(task));
		}
		else
		{
			//single renderer
			auto task = std::make_unique<flvr::DrawSingleBrickTask>();
			task_list.push_back(std::move(task));
		}

		//effects
		auto shading_list = view->GetVolumesWithShading();
		if (!shading_list.empty())
		{
			//scattering
			auto task_fb = std::make_unique<flvr::DrawFramebufferTask>();
			task_list.push_back(std::move(task_fb));
			//shading
			if (shading_list.size() > 1)
			{
				//multiple renderer
				auto task = std::make_unique<flvr::DrawMultipleBricksShadingTask>();
				task_list.push_back(std::move(task));
			}
			else
			{
				//single renderer
				auto task = std::make_unique<flvr::DrawSingleBrickShadingTask>();
				task_list.push_back(std::move(task));
			}
		}
		auto shadow_list = view->GetVolumesWithShadow();
		if (!shadow_list.empty())
		{
			//shadow
			auto task_fb = std::make_unique<flvr::DrawFramebufferTask>();
			task_list.push_back(std::move(task_fb));
		}
		auto outline_list = view->GetVolumesWithOutline();
		if (!outline_list.empty())
		{
			//shadow
			auto task_fb = std::make_unique<flvr::DrawFramebufferTask>();
			task_list.push_back(std::move(task_fb));
		}
	}
}

void RenderTaskBuilder::buildDepthStandard()
{
	auto view = view_.lock();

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

