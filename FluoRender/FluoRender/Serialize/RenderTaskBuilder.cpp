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
#include <Global.h>
#include <RenderView.h>
#include <VolumeData.h>
#include <VolumeGroup.h>
#include <VolumePyramid.h>
#include <DrawSingleBrickTask.h>
#include <DrawMultipleBricksTask.h>
#include <DrawFramebufferTask.h>
#include <DrawSingleBrickShadingTask.h>
#include <DrawMultipleBricksShadingTask.h>
#include <ConfigFramebufferTask.h>
#include <ShaderProgram.h>
#include <MainSettings.h>
#include <ranges>

void RenderTaskBuilder::build()
{
	auto view = view_.lock();
	if (!view)
		return;

	if (!view->GetTaskListDirty())
		return;

	auto& task_list = view->GetTaskList();
	task_list.clear();

	auto channel_mix_mode = view->GetChannelMixMode();
	if (channel_mix_mode == ChannelMixMode::Depth)
	{
		buildDepth();
	}
	else
	{
		buildNonDepth();
	}

	view->SetCurrentTask(0);

	view->SetTaskListDirty(false);
}

void RenderTaskBuilder::buildNonDepth()
{
	auto view = view_.lock();
	if (!view)
		return;

	auto& layer_list = view->GetLayerList();
	//layer composition is from back to front
	for (const auto& layer : layer_list | std::views::reverse)
	{
		if (!layer)
			continue;
		switch (layer->IsA())
		{
		case 2://volume data
		{
			auto vd = std::dynamic_pointer_cast<VolumeData>(layer);
			buildVolumeData(vd);
		}
		break;
		case 5://group
		{
			auto group = std::dynamic_pointer_cast<VolumeGroup>(layer);
			buildVolumeGroup(group);
		}
		break;
		}
	}
}

void RenderTaskBuilder::buildVolumeData(const std::shared_ptr<VolumeData>& vd)
{
	if (!vd)
		return;

	if (vd->GetRenderMode() == flvr::RenderMode::Mip)
		buildVolumeDataMip(vd);
	else
		buildVolumeDataStandard(vd);
}

void RenderTaskBuilder::buildVolumeDataMip(const std::shared_ptr<VolumeData>& vd)
{
	auto view = view_.lock();

	auto& task_list = view->GetTaskList();

	//save final buffer
	auto task_final_buffer = std::make_unique<flvr::DrawFramebufferTask>();
	task_list.push_back(std::move(task_final_buffer));

	auto& grid = vd->GetSpatialGrid();
	auto& box_list = grid->getBoxes();
	if (box_list.empty())
		return;

	//set up volume buffer
	auto task_config_buffer = std::make_unique<flvr::ConfigFramebufferTask>();
	task_list.push_back(std::move(task_config_buffer));

	size_t i = 0;
	for (auto& box : box_list)
	{
		auto task = std::make_unique<flvr::DrawSingleBrickTask>();
		task->setVolumeData(vd);
		task->setBrickBoxIndex(i);
		task_list.push_back(std::move(task));
		++i;
	}

	//filter
	bool apply_filter = vd->GetNR() &&
		vd->GetRenderMode() != flvr::RenderMode::Overlay &&
		glbin_settings.m_hologram_mode == 0;
	if (apply_filter)
	{
		auto task_filter = std::make_unique<flvr::DrawFramebufferTask>();
		task_list.push_back(std::move(task_filter));
	}

	//draw blend buffer
	auto task_blend = std::make_unique<flvr::DrawFramebufferTask>();
	task_list.push_back(std::move(task_blend));

	//effects
	bool shading = vd->GetShadingEnable();
	if (shading)
	{
		//scattering
		auto task_fb = std::make_unique<flvr::DrawFramebufferTask>();
		task_list.push_back(std::move(task_fb));

		//shading
		for (auto& box : box_list)
		{
			//single renderer
			auto task = std::make_unique<flvr::DrawSingleBrickShadingTask>();
			task_list.push_back(std::move(task));
		}
	}
	bool shadow = vd->GetShadowEnable();
	if (shadow)
	{
		//shadow
		auto task_fb = std::make_unique<flvr::DrawFramebufferTask>();
		task_list.push_back(std::move(task_fb));
	}
	bool outline = vd->GetOutline();
	if (outline)
	{
		//outline
		auto task_fb = std::make_unique<flvr::DrawFramebufferTask>();
		task_list.push_back(std::move(task_fb));
	}

	//daw data buffer
	auto task_data_buffer = std::make_unique<flvr::DrawFramebufferTask>();
	task_list.push_back(std::move(task_data_buffer));
}

void RenderTaskBuilder::buildVolumeDataStandard(const std::shared_ptr<VolumeData>& vd)
{
	auto view = view_.lock();

	auto& task_list = view->GetTaskList();
	
	//save final buffer
	auto task_final_buffer = std::make_unique<flvr::DrawFramebufferTask>();
	task_list.push_back(std::move(task_final_buffer));

	auto& grid = vd->GetSpatialGrid();
	auto& box_list = grid->getBoxes();
	if (box_list.empty())
		return;

	//set up volume buffer
	auto task_config_buffer = std::make_unique<flvr::ConfigFramebufferTask>();
	task_list.push_back(std::move(task_config_buffer));

	size_t i = 0;
	for (auto& box : box_list)
	{
		auto task = std::make_unique<flvr::DrawSingleBrickTask>();
		task->setVolumeData(vd);
		task->setBrickBoxIndex(i);
		task_list.push_back(std::move(task));
		++i;
	}

	//filter
	bool apply_filter = vd->GetNR() &&
		vd->GetRenderMode() != flvr::RenderMode::Overlay &&
		glbin_settings.m_hologram_mode == 0;
	if (apply_filter)
	{
		auto task_filter = std::make_unique<flvr::DrawFramebufferTask>();
		task_list.push_back(std::move(task_filter));
	}

	//draw blend buffer
	auto task_blend = std::make_unique<flvr::DrawFramebufferTask>();
	task_list.push_back(std::move(task_blend));

	//effects
	bool shadow = vd->GetShadowEnable();
	if (shadow)
	{
		//shadow
		auto task_fb = std::make_unique<flvr::DrawFramebufferTask>();
		task_list.push_back(std::move(task_fb));
	}
	bool outline = vd->GetOutline();
	if (outline)
	{
		//outline
		auto task_fb = std::make_unique<flvr::DrawFramebufferTask>();
		task_list.push_back(std::move(task_fb));
	}

	//daw data buffer
	auto task_data_buffer = std::make_unique<flvr::DrawFramebufferTask>();
	task_list.push_back(std::move(task_data_buffer));
}

void RenderTaskBuilder::buildVolumeGroup(const std::shared_ptr<VolumeGroup>& group)
{
	if (!group)
		return;

	auto channel_mix_mode = group->GetChannelMixMode();
	if (channel_mix_mode == ChannelMixMode::Depth)
	{
		auto render_mode = group->GetRenderMode();
		if (render_mode == flvr::RenderMode::Mip)
			buildGroupDepthMip(group);
		else
			buildGroupDepthStandard(group);
	}
	else
	{
		buildGroupNonDepth(group);
	}
}

void RenderTaskBuilder::buildGroupDepthMip(const std::shared_ptr<VolumeGroup>& group)
{
	std::vector<std::weak_ptr<VolumeData>> vd_list;

	for (int i = 0; i < group->GetVolumeNum(); ++i)
	{
		auto vd = group->GetVolumeData(i);
		if (vd && vd->GetDisp())
			vd_list.push_back(vd);
	}
	buildDepthMip(vd_list);
}

void RenderTaskBuilder::buildGroupDepthStandard(const std::shared_ptr<VolumeGroup>& group)
{
	std::vector<std::weak_ptr<VolumeData>> vd_list;

	for (int i = 0; i < group->GetVolumeNum(); ++i)
	{
		auto vd = group->GetVolumeData(i);
		if (vd && vd->GetDisp())
			vd_list.push_back(vd);
	}
	buildDepthStandard(vd_list);
}

void RenderTaskBuilder::buildGroupNonDepth(const std::shared_ptr<VolumeGroup>& group)
{
	for (int i = 0; i < group->GetVolumeNum(); ++i)
	{
		auto vd = group->GetVolumeData(i);
		if (vd && vd->GetDisp())
			buildVolumeData(vd);
	}
}

void RenderTaskBuilder::buildDepth()
{
	auto view = view_.lock();
	if (!view)
		return;

	if (view->GetAnyVolumeInMip())
		buildDepthMip(view->GetVolumeList());
	else
		buildDepthStandard(view->GetVolumeList());
}

void RenderTaskBuilder::buildDepthMip(const std::vector<std::weak_ptr<VolumeData>>& vd_list)
{
	if (vd_list.empty())
		return;

	auto view = view_.lock();

	auto& task_list = view->GetTaskList();
	auto& grid = view->GetSpatialGrid();
	auto& box_list = grid->getBoxes();
	if (box_list.empty())
		return;

	size_t i = 0;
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
			task->setVolumeData(vd_list[i].lock());
			task->setBrickBoxIndex(i);
			task_list.push_back(std::move(task));
			++i;
		}
	}

	//effects
	auto shading_list = view->GetVolumesWithShading();
	if (!shading_list.empty())
	{
		//scattering
		auto task_fb = std::make_unique<flvr::DrawFramebufferTask>();
		task_list.push_back(std::move(task_fb));

		//shading
		for (auto& box : box_list)
		{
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
		//outline
		auto task_fb = std::make_unique<flvr::DrawFramebufferTask>();
		task_list.push_back(std::move(task_fb));
	}

	//daw data buffer
	auto task_data_buffer = std::make_unique<flvr::DrawFramebufferTask>();
	task_list.push_back(std::move(task_data_buffer));
}

void RenderTaskBuilder::buildDepthStandard(const std::vector<std::weak_ptr<VolumeData>>& vd_list)
{
	if (vd_list.empty())
		return;

	auto view = view_.lock();

	auto& task_list = view->GetTaskList();
	auto& grid = view->GetSpatialGrid();
	auto& box_list = grid->getBoxes();
	if (box_list.empty())
		return;

	size_t i = 0;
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
			task->setVolumeData(vd_list[i].lock());
			task->setBrickBoxIndex(i);
			task_list.push_back(std::move(task));
			++i;
		}
	}

	//effects
	auto shading_list = view->GetVolumesWithShading();
	if (!shading_list.empty())
	{
		//scattering
		auto task_fb = std::make_unique<flvr::DrawFramebufferTask>();
		task_list.push_back(std::move(task_fb));
		//shading is not drawn separately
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
		//outline
		auto task_fb = std::make_unique<flvr::DrawFramebufferTask>();
		task_list.push_back(std::move(task_fb));
	}

	//daw data buffer
	auto task_data_buffer = std::make_unique<flvr::DrawFramebufferTask>();
	task_list.push_back(std::move(task_data_buffer));
}

