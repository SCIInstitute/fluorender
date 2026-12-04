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

#include <ViewRenderer.h>
#include <RenderView.h>
#include <Global.h>
#include <RendererFactory.h>
#include <MeshRenderer.h>
#include <LookingGlassRenderer.h>
#include <MainSettings.h>
#include <RenderSystem.h>
#include <Coordinator.h>
#include <SettingDlgAgent.h>
#include <MeshListBuilder.h>
#include <VolumeListBuilder.h>
#include <RenderTaskBuilder.h>
#include <GlobalStates.h>
#include <Framebuffer.h>
#include <BaseXrRenderer.h>
#include <ShaderProgram.h>
#include <CurrentObjects.h>
#include <ImgShader.h>
#include <VertexArray.h>
#include <image_capture_factory.h>
#include <VolumeData.h>
#include <VolumePoint.h>

using namespace flrd;

void ViewRenderer::render()
{
	auto view = context_->view.lock();
	if (!view)
		return;
	view_ = view;

	m_force_clear = context_->clearFramebuffer;
	m_interactive = context_->interactive;
	m_resizing = context_->resizing;
	if (context_->restartLoop)
		StartLoopUpdate();
	glbin_lg_renderer.SetUpdating(context_->lgChanged);
	Draw();
	DrawDefault();
}

bool ViewRenderer::Draw()
{
	m_updating = true;

	bool swap = false;

	auto view = view_.lock();
	flvr::RenderSystem::InitViewRenderer();
	view->Init();

	switch (glbin_settings.m_hologram_mode)
	{
	case 0:
		break;
	case 1:
		flvr::RenderSystem::InitOpenXR();
		if (flvr::RenderSystem::openxr_initialized_)
		{
			view->SetPersp(true);// always use perspective for xr
		}
		else
		{
			glbin_settings.m_xr_api = 0;
			auto setting_agent = glbin_coordinator.FindAgent<SettingDlgAgent>();
			if (setting_agent)
				setting_agent->UpdateDataToUI({ gstHologramMode });
		}
		break;
	case 2:
		flvr::RenderSystem::InitLookingGlass();
		break;
	}

	if (m_resizing)
		view->SetRetainFinalBuffer(false);

	int nx, ny;
	view->GetRenderSize(nx, ny);

	view->SetSortBricks();

	VolumeListBuilder volume_builder(view);
	volume_builder.build();

	MeshListBuilder mesh_builder(view);
	mesh_builder.build();
	
	if (glbin_states.QuerySelection())
		m_draw_type = 1;
	else if (view->GetMeshList().size() > 0)
		m_draw_type = 2;
	else
		m_draw_type = 1;

	//for now, tasks are for volumes only
	RenderTaskBuilder task_builder(view);
	task_builder.build();

	m_drawing = true;
	PreDraw();

	if (glbin_settings.m_hologram_mode == 1)
		PrepareStereoFramebuffer();
	BindViewBaseFramebuffer();
	ClearViewBaseFramebuffer();

	//projection
	HandleProjection(nx, ny, true);
	//Transformation
	HandleCamera(true);

	//gradient background
	if (glbin_settings.m_grad_bg)
		DrawGradBg();

	if (!view->GetDrawAll())
		return true;

	ModelViewGuard mvg(*view);
	view->SetModelView(view->ComputeDrawMat());

	if (glbin_settings.m_test_wiref)
		DrawGrid();

	if (glbin_states.m_clip_display)
		DrawClippingPlanes(flvr::FaceWinding::Back);

	switch (m_draw_type)
	{
	case 1:  //draw volumes only
		DrawData();
		break;
	case 2:  //draw volumes and mesh with depth peeling
		DrawDataPeel();
		break;
	}

	if (glbin_states.m_clip_display)
		DrawClippingPlanes(flvr::FaceWinding::Front);

	if (view->GetDrawCameraCenter())
		DrawCamCtr();

	if (view->GetDrawLegend())
		DrawLegend();

	DrawScaleBar();

	DrawColormap();

	PostDraw();

	//draw frame after capture
	if (view->GetDrawCropFrame())
		DrawCropFrame();

	//draw info
	if (view->GetDrawInfo() & INFO_DISP)
		DrawInfo(nx, ny, m_interactive);

	InteractiveMode int_mode = view->GetInteractiveMode();
	if (int_mode == InteractiveMode::BrushSelect ||
		int_mode == InteractiveMode::BrushRuler)  //painting mode
	{
		if (view->GetDrawBrush())
		{
			DrawBrushOutlines();
		}
		if (view->GetPaintEnabled())
		{
			//paiting mode
			//for volume segmentation
			GenerateBrushStrokes();
		}
		if (view->GetPaintEnabled() &&
			view->GetDrawBrushStrokes())
		{
			//show the paint strokes
			DrawBrushStrokes();
		}
	}

	if (int_mode == InteractiveMode::BrushSelectUpdate)
		int_mode = InteractiveMode::BrushSelect;
	if (int_mode == InteractiveMode::BrushRulerUpdate)
		int_mode = InteractiveMode::BrushRuler;

	//swap
	if (glbin_settings.m_hologram_mode == 1)
	{
		if (view->GetVrEyeIndex())
		{
			DrawHologramFramebuffer();
			swap = true;
		}
		else
		{
			auto canvas_agent = glbin_coordinator.FindRenderCanvasAgent(view);
			if (canvas_agent)
				canvas_agent->Update(UpdateRequest(
					{gstRenderView},
					canvas_agent,
					UpdateMode::SenderOnly,
					"VR right refresh"));
		}
		view->SwapVrEyeIndex();
	}
	else if (glbin_settings.m_hologram_mode == 2)
	{
		glbin_lg_renderer.Draw();
		swap = true;
	}
	else
		swap = true;

	view->StopWatchSample();
	m_drawing = false;

	view->ResetResizing();

	if (view->GetEnlarge() &&
		!view->GetKeepEnlarge())
	{
		ResetEnlarge();
		view->ResetEnlarge();
	}

	if (view->GetInteractive())
	{
		//the draw request is non interactive, which resets the flag
		auto canvas_agent = glbin_coordinator.FindRenderCanvasAgent(view);
		if (canvas_agent)
			canvas_agent->Update(UpdateRequest(
				{ gstRenderView },
				canvas_agent,
				UpdateMode::SenderOnly,
				"Interctive update refresh"));
	}

	return swap;
}

void ViewRenderer::DrawDefault()
{
	auto view = view_.lock();

	auto canvas_size = view->GetCanvasSize();
	double dpi_factor = view->GetDpiFactor();

	auto default_buffer = glbin_framebuffer_manager.framebuffer(
		flvr::FBRole::Canvas,
		static_cast<int>(std::round(canvas_size.w() * dpi_factor)),
		static_cast<int>(std::round(canvas_size.h() * dpi_factor)),
		gstRBCanvasDefault);
	assert(default_buffer);
	glbin_framebuffer_manager.bind(default_buffer);

	auto img_shader = glbin_shader_manager.shader(gstImgShader,
		flvr::ShaderParams::Img(IMG_SHDR_TEXTURE_LOOKUP, 0));
	assert(img_shader);
	img_shader->bind();
	auto base_buffer = glbin_framebuffer_manager.framebuffer(gstRBViewBase);
	assert(base_buffer);
	base_buffer->bind_texture(flvr::AttachmentPoint::Color(0), 0);
	DrawViewQuad();
	img_shader->unbind();
	base_buffer->unbind_texture(flvr::AttachmentPoint::Color(0));
}

//start loop update
void ViewRenderer::StartLoopUpdate()
{
	//if (flvr::TextureRenderer::active_view_ > 0 &&
	//	flvr::TextureRenderer::active_view_ != Id())
	//	return;
	//else
	//	flvr::TextureRenderer::active_view_ = Id();

	//int total_num = 0;
	//int num_chan;
	////reset drawn status for all bricks
	//for (auto it = m_vd_pop_list.begin(); it != m_vd_pop_list.end(); ++it)
	//{
	//	auto vd = it->lock();
	//	if (!vd)
	//		continue;

	//	switchLevel(vd.get());
	//	vd->SetMatrices(m_mv_mat, m_proj_mat, m_tex_mat);

	//	num_chan = 0;
	//	flvr::Texture* tex = vd->GetTexture();
	//	if (tex)
	//	{
	//		fluo::Ray view_ray = vd->GetVR()->compute_view();
	//		std::vector<flvr::TextureBrick*>* bricks = 0;
	//		bricks = tex->get_sorted_bricks(view_ray, !m_persp);
	//		if (!bricks || bricks->size() == 0)
	//			continue;
	//		for (size_t j = 0; j < bricks->size(); j++)
	//		{
	//			(*bricks)[j]->set_drawn(false);
	//			if ((*bricks)[j]->get_priority() > 0 ||
	//				!vd->GetVR()->test_against_view((*bricks)[j]->bbox(), m_persp))
	//			{
	//				(*bricks)[j]->set_disp(false);
	//				continue;
	//			}
	//			else
	//				(*bricks)[j]->set_disp(true);
	//			total_num++;
	//			num_chan++;
	//			if (vd->GetRenderMode() == flvr::RenderMode::Mip &&
	//				vd->GetShadingEnable())
	//				total_num++;
	//		}
	//	}
	//	vd->SetBrickNum(num_chan);
	//	if (vd->GetVR())
	//		vd->GetVR()->set_done_loop(false);
	//}

	if (glbin_settings.m_mem_swap)
	{
		auto view = view_.lock();
		//if (queues.size() > 0 /*&& !m_interactive*/)
		//{
		//	glbin_vol_loader.Set(queues);
		//	glbin_vol_loader.SetMemoryLimitByte((long long)flvr::TextureRenderer::mainmem_buf_size_ * 1024LL * 1024LL);
		//	flvr::TextureRenderer::set_load_on_main_thread(false);
		//	glbin_vol_loader.Run();
		//}

		//if (total_num > 0)
		//{
		//	flvr::TextureRenderer::set_update_loop();
		//	if (m_draw_type == 1)
		//		flvr::TextureRenderer::set_total_brick_num(total_num);
		//	else if (m_draw_type == 2)
		//		flvr::TextureRenderer::set_total_brick_num(total_num * (glbin_settings.m_peeling_layers + 1));
		//	flvr::TextureRenderer::reset_done_current_chan();
		//}
		if (view)
		{
			view->SetUpdateLoopStarted(true);
			view->SetUpdateLoopRunning(true);
		}
	}
}

//halt loop update
void ViewRenderer::HaltLoopUpdate()
{
	if (glbin_settings.m_mem_swap)
	{
		auto view = view_.lock();
		if (view)
			view->SetUpdateLoopRunning(false);
	}
}

//pre-draw processings
void ViewRenderer::PreDraw()
{
	//skip if not done with loop
	if (glbin_settings.m_mem_swap)
	{
		auto view = view_.lock();
		if (view && view->GetPreDraw())
			view->SetPreDraw(false);
	}
}

void ViewRenderer::PostDraw()
{
	auto view = view_.lock();
	if (!view)
		return;

	//skip if not done with loop
	if (glbin_settings.m_mem_swap &&
		view->GetUpdateLoopStarted() &&
		view->GetUpdateLoopRunning())
		return;

	//output animations
	if (view->GetCapture())
	{
		//capture
		int chann = glbin_settings.m_save_alpha ? 4 : 3;
		bool fp32 = glbin_settings.m_save_float;
		float dpi = static_cast<float>(glbin_settings.m_dpi);
		int x, y, w, h;
		void* image = 0;
		std::wstring cap_file = view->GetCaptureFile();
		if (glbin_settings.m_hologram_mode == 2)
		{
			ReadPixelsQuilt(chann, fp32, x, y, w, h, &image);
			//change the file name
			Size2D layout = glbin_lg_renderer.GetQuiltLayout();
			double aspect = glbin_lg_renderer.GetAspect();
			cap_file = APPEND_QUILT_INFO(
				cap_file,
				layout.w(),
				layout.h(),
				aspect);
		}
		else
			ReadPixels(chann, fp32, x, y, w, h, &image);

		auto img_capture = CreateImageCapture(cap_file);
		if (img_capture)
		{
			img_capture->SetFilename(cap_file);
			img_capture->SetData(image, w, h, chann);
			if (glbin_settings.m_hologram_mode == 2)
				img_capture->SetFlipVertically(false);
			else
				img_capture->SetFlipVertically(true);
			img_capture->SetIsFloat(fp32);
			img_capture->SetDpi(dpi);
			bool compress = glbin_settings.m_save_compress;
			if (compress)
			{
				img_capture->SetUseCompression(true);
				img_capture->SetQuality(80);
			}
			else
			{
				img_capture->SetUseCompression(false);
				img_capture->SetQuality(100);
			}
			img_capture->Write();
		}

		if (image)
			delete[]image;

		view->SetCapture(false);
		glbin_states.m_capture = false;
	}
}

void ViewRenderer::DrawData()
{
	auto view = view_.lock();
	if (!view)
		return;

	int nx, ny;
	view->GetRenderSize(nx, ny);

	auto data_buffer = PrepareDataFramebuffer(nx, ny);
	assert(data_buffer);
	data_buffer->set_blend_enabled(0, true);
	data_buffer->set_blend_func(0,
		flvr::BlendFactor::SrcAlpha, flvr::BlendFactor::OneMinusSrcAlpha,
		flvr::BlendFactor::SrcAlpha, flvr::BlendFactor::OneMinusSrcAlpha);
	data_buffer->set_viewport({ 0, 0, nx, ny });
	glbin_framebuffer_manager.bind(data_buffer);
	if (!view->GetRetainFinalBuffer())
		data_buffer->clear_base(true, false);

	CalcFogRange();

	//draw the volumes
	DrawVolumes();
	DrawMesh(0);

	if (glbin_settings.m_test_wiref)
		DrawBounds();

	DrawAnnots();

	DrawCells();

	DrawTracks();

	DrawRulers();

	//final composition
	DrawDataFramebuffer();
}

void ViewRenderer::DrawDataPeel()
{
	auto view = view_.lock();
	if (!view)
		return;

	int nx, ny;
	view->GetRenderSize(nx, ny);

	auto data_buffer = PrepareDataFramebuffer(nx, ny);
	assert(data_buffer);
	//if (glbin_settings.m_clear_color_bg)
	//	data_buffer->set_clear_color({
	//	static_cast<GLfloat>(m_bg_color.r()),
	//	static_cast<GLfloat>(m_bg_color.g()),
	//	static_cast<GLfloat>(m_bg_color.b()),
	//	1.0f });
	//else
	//	data_buffer->set_clear_color({ 0.0f, 0.0f, 0.0f, 0.0f });
	data_buffer->set_clear_depth(1.0);
	data_buffer->set_blend_enabled(0, true);
	data_buffer->set_blend_func(0,
		flvr::BlendFactor::SrcAlpha, flvr::BlendFactor::OneMinusSrcAlpha,
		flvr::BlendFactor::SrcAlpha, flvr::BlendFactor::OneMinusSrcAlpha);
	data_buffer->set_viewport({ 0, 0, nx, ny });
	glbin_framebuffer_manager.bind(data_buffer);
	if (!view->GetRetainFinalBuffer())
	{
		data_buffer->clear_base(true, true);
		data_buffer->clear_attachment(flvr::AttachmentPoint::Color(1), std::array<float, 1>{ 1.0f }.data());
	}

	//generate peel buffers
	DrawPeelBuffers();

	//change data buffer state
	data_buffer->set_depth_test_enabled(true);
	data_buffer->set_depth_func(flvr::DepthFunc::LessEqual);
	data_buffer->set_blend_enabled(0, true);
	data_buffer->set_blend_equation(0, flvr::BlendEquation::Add, flvr::BlendEquation::Add);
	data_buffer->set_blend_func(0,
		flvr::BlendFactor::SrcAlpha, flvr::BlendFactor::OneMinusSrcAlpha,
		flvr::BlendFactor::SrcAlpha, flvr::BlendFactor::OneMinusSrcAlpha);
	glbin_framebuffer_manager.bind(data_buffer);

	//save framebuffers to unbind
	std::set<std::shared_ptr<flvr::Framebuffer>> fbs;

	//draw depth peeling
	for (int i = glbin_settings.m_peeling_layers; i >= 0; i--)
	{
		if (i == 0)
		{
			//draw volumes before the depth
			auto peel_buffer =
				glbin_framebuffer_manager.framebuffer(GetBufferName(gstRBPeel, 0));
			assert(peel_buffer);
			peel_buffer->bind_texture(flvr::AttachmentPoint::Depth(), 15);
			DrawVolumes(1);
			peel_buffer->unbind_texture(flvr::AttachmentPoint::Depth());
		}
		else
		{
			if (glbin_settings.m_peeling_layers == 1)
			{
				auto peel_buffer =
					glbin_framebuffer_manager.framebuffer(GetBufferName(gstRBPeel, 0));
				assert(peel_buffer);
				peel_buffer->bind_texture(flvr::AttachmentPoint::Depth(), 15);
				fbs.insert(peel_buffer);
			}
			else if (glbin_settings.m_peeling_layers == 2)
			{
				auto peel_buffer =
					glbin_framebuffer_manager.framebuffer(GetBufferName(gstRBPeel, 0));
				assert(peel_buffer);
				peel_buffer->bind_texture(flvr::AttachmentPoint::Depth(), 14);
				fbs.insert(peel_buffer);
				peel_buffer =
					glbin_framebuffer_manager.framebuffer(GetBufferName(gstRBPeel, 1));
				assert(peel_buffer);
				peel_buffer->bind_texture(flvr::AttachmentPoint::Depth(), 15);
				fbs.insert(peel_buffer);
			}
			else if (glbin_settings.m_peeling_layers > 2)
			{
				if (i == glbin_settings.m_peeling_layers)
				{
					auto peel_buffer =
						glbin_framebuffer_manager.framebuffer(GetBufferName(gstRBPeel, i - 2));
					assert(peel_buffer);
					peel_buffer->bind_texture(flvr::AttachmentPoint::Depth(), 14);
					fbs.insert(peel_buffer);
					peel_buffer =
						glbin_framebuffer_manager.framebuffer(GetBufferName(gstRBPeel, i - 1));
					assert(peel_buffer);
					peel_buffer->bind_texture(flvr::AttachmentPoint::Depth(), 15);
					fbs.insert(peel_buffer);
				}
				else if (i == 1)
				{
					auto peel_buffer =
						glbin_framebuffer_manager.framebuffer(GetBufferName(gstRBPeel, 0));
					assert(peel_buffer);
					peel_buffer->bind_texture(flvr::AttachmentPoint::Depth(), 14);
					fbs.insert(peel_buffer);
					peel_buffer =
						glbin_framebuffer_manager.framebuffer(GetBufferName(gstRBPeel, 1));
					assert(peel_buffer);
					peel_buffer->bind_texture(flvr::AttachmentPoint::Depth(), 15);
					fbs.insert(peel_buffer);
				}
				else
				{
					auto peel_buffer =
						glbin_framebuffer_manager.framebuffer(GetBufferName(gstRBPeel, i - 2));
					assert(peel_buffer);
					peel_buffer->bind_texture(flvr::AttachmentPoint::Depth(), 13);
					fbs.insert(peel_buffer);
					peel_buffer =
						glbin_framebuffer_manager.framebuffer(GetBufferName(gstRBPeel, i - 1));
					assert(peel_buffer);
					peel_buffer->bind_texture(flvr::AttachmentPoint::Depth(), 14);
					fbs.insert(peel_buffer);
					peel_buffer =
						glbin_framebuffer_manager.framebuffer(GetBufferName(gstRBPeel, i));
					assert(peel_buffer);
					peel_buffer->bind_texture(flvr::AttachmentPoint::Depth(), 15);
					fbs.insert(peel_buffer);
				}
			}

			//draw volumes
			if (glbin_settings.m_peeling_layers == 1)
				DrawVolumes(5);//draw volume after 15
			else if (glbin_settings.m_peeling_layers == 2)
			{
				if (i == 2)
					DrawVolumes(2);//draw volume after 15
				else if (i == 1)
					DrawVolumes(4);//draw volume after 14 and before 15
			}
			else if (glbin_settings.m_peeling_layers > 2)
			{
				if (i == glbin_settings.m_peeling_layers)
					DrawVolumes(2);//draw volume after 15
				else if (i == 1)
					DrawVolumes(4);//draw volume after 14 and before 15
				else
					DrawVolumes(3);//draw volume after 14 and before 15
			}

			//draw mesh
			if (glbin_settings.m_peeling_layers == 1)
				DrawMesh(5);//draw mesh at 15
			else if (glbin_settings.m_peeling_layers == 2)
			{
				if (i == 2)
					DrawMesh(2);//draw mesh after 14
				else if (i == 1)
					DrawMesh(4);//draw mesh before 15
			}
			else if (glbin_settings.m_peeling_layers > 2)
			{
				if (i == glbin_settings.m_peeling_layers)
					DrawMesh(2);//draw mesh after 14
				else if (i == 1)
					DrawMesh(4);//draw mesh before 15
				else
					DrawMesh(3);//draw mesh after 13 and before 15
			}

			for (auto& it : fbs)
			{
				if (it)
					it->unbind_texture(flvr::AttachmentPoint::Depth());
			}
		}
	}

	double dval = 0;
	DrawOverlayScatteringMesh();
	if (CheckMeshShadowExist(dval))
		DrawOverlayShadowMesh(dval);
	if (CheckMeshOutlineExist())
		DrawOverlayOutlineMesh();

	if (glbin_settings.m_test_wiref)
		DrawBounds();

	DrawAnnots();

	DrawCells();

	DrawTracks();

	DrawRulers();

	//final composition
	DrawDataFramebuffer();
}

void ViewRenderer::DrawPeelBuffers()
{
	auto view = view_.lock();
	if (!view)
		return;

	FogGuard(*view);
	CalcFogRange();
	view->SetFog(false);

	int nx, ny;
	view->GetRenderSize(nx, ny);

	std::shared_ptr<flvr::Framebuffer> peel_buffer;
	//draw depth values of each layer into the buffers
	for (int i = 0; i < glbin_settings.m_peeling_layers; i++)
	{
		peel_buffer = glbin_framebuffer_manager.framebuffer(
			flvr::FBRole::Depth, nx, ny, GetBufferName(gstRBPeel, i));
		assert(peel_buffer);
		glbin_framebuffer_manager.bind(peel_buffer);

		peel_buffer->clear_base(false, true);

		if (i == 0)
		{
			DrawMesh(0);
		}
		else
		{
			auto peel_buffer2 =
				glbin_framebuffer_manager.framebuffer(GetBufferName(gstRBPeel, i - 1));
			assert(peel_buffer2);
			peel_buffer2->bind_texture(flvr::AttachmentPoint::Depth(), 15);
			DrawMesh(1);
			peel_buffer2->unbind_texture(flvr::AttachmentPoint::Depth());
		}
	}
}

std::string ViewRenderer::GetBufferName(const std::string& base, int sn) const
{
	if (sn >= 0)
		return base + "_" + std::to_string(sn);
	else
		return base;
}

void ViewRenderer::PrepareStereoFramebuffer()
{
	auto view = view_.lock();
	if (!view)
		return;

	int eye_idx = view->GetVrEyeIndex();

	if (view->GetUseOpenXr())
	{
		if (eye_idx == 0)
			glbin_xr_renderer->BeginFrame();
	}

	int nx, ny;
	view->GetRenderSize(nx, ny);

	//generate textures & buffer objects
	//frame buffer for one eye
	std::string vr_buf_name;
	if (eye_idx)
		vr_buf_name = gstRBVrRight;
	else
		vr_buf_name = gstRBVrLeft;

	auto vr_buffer = glbin_framebuffer_manager.framebuffer(
		flvr::FBRole::RenderUChar, nx, ny, vr_buf_name);
	assert(vr_buffer);
}

void ViewRenderer::BindViewBaseFramebuffer()
{
	auto view = view_.lock();
	if (!view)
		return;

	//find render view buffer, resize if necessary
	auto size = view->GetCanvasSize();
	auto base_buffer = glbin_framebuffer_manager.framebuffer(
		flvr::FBRole::RenderColor, size.w(), size.h(), gstRBViewBase);
	assert(base_buffer);
	base_buffer->set_blend_enabled_all(true);
	base_buffer->set_blend_func_all(
		flvr::BlendFactor::SrcAlpha, flvr::BlendFactor::OneMinusSrcAlpha,
		flvr::BlendFactor::SrcAlpha, flvr::BlendFactor::OneMinusSrcAlpha);
	auto bg_color = view->GetBackgroundColor();
	base_buffer->set_clear_color({
		static_cast<GLfloat>(bg_color.r()),
		static_cast<GLfloat>(bg_color.g()),
		static_cast<GLfloat>(bg_color.b()),
		1.0f });

	if (glbin_settings.m_hologram_mode == 0)
	{
		glbin_framebuffer_manager.bind(base_buffer);
	}
	else if (glbin_settings.m_hologram_mode == 1)
	{
		std::string vr_buf_name;
		if (view->GetVrEyeIndex())
			vr_buf_name = gstRBVrRight;
		else
			vr_buf_name = gstRBVrLeft;
		auto vr_buffer =
			glbin_framebuffer_manager.framebuffer(vr_buf_name);
		assert(vr_buffer);
		glbin_framebuffer_manager.bind(vr_buffer);
	}
	else if (glbin_settings.m_hologram_mode == 2)
	{
		glbin_framebuffer_manager.bind(base_buffer);
	}
}

void ViewRenderer::ClearViewBaseFramebuffer()
{
	auto view = view_.lock();
	if (!view)
		return;

	//find render view buffer, resize if necessary
	auto base_buffer = glbin_framebuffer_manager.framebuffer(gstRBViewBase);
	assert(base_buffer);
	base_buffer->clear_base(true, true);

	if (glbin_settings.m_hologram_mode == 1)
	{
		std::string vr_buf_name;
		if (view->GetVrEyeIndex())
			vr_buf_name = gstRBVrRight;
		else
			vr_buf_name = gstRBVrLeft;
		auto vr_buffer =
			glbin_framebuffer_manager.framebuffer(vr_buf_name);
		assert(vr_buffer);
		vr_buffer->clear_base(true, true);
	}
	else if (glbin_settings.m_hologram_mode == 2)
	{
	}
}

void ViewRenderer::HandleProjection(int nx, int ny, bool vr)
{
	auto view = view_.lock();
	if (!view)
		return;

	double aov = view->GetAov();
	double scale_factor = view->GetScaleFactor();
	if (ny == 0 || aov == 0 || scale_factor == 0)
		return;

	int cam_mode = view->GetCamMode();
	if (cam_mode == 0)
		view->SetCenterEyeDist(
			view->ComputeCenterEyeDist());

	double aspect = (double)nx / (double)ny;
	view->ComputeOrtho(aspect);

	bool normal_proj = true;
	if (vr)
	{
		if (view->GetUseOpenXr())
		{
			//get projection matrix
			view->SetProjection(
				glbin_xr_renderer->GetProjectionMatrix(
					view->GetVrEyeIndex()));
			normal_proj = false;
		}
		else if (glbin_settings.m_hologram_mode == 2)
		{
			fluo::Vector side = view->ComputeSideVec();
			glm::vec3 eye, center, up;
			GetCameraSettings(eye, center, up);
			glbin_lg_renderer.SetCameraSide(glm::vec3(side.x(), side.y(), side.z()));
			float dist = static_cast<float>(view->GetCenterEyeDist());
			if (view->GetVrEyeIndex() == 1)
			{
				if (view->GetPersp())
					dist = GetDistancePerspFlight();
				else
					GetCameraSettingsOrthoFligt(eye, center, dist);

				if (dist < 0.0f)
					dist = 0.0f;
			}
			glbin_lg_renderer.SetCamera(eye, center, up, dist);
			glbin_lg_renderer.SetProjection(
				glm::radians(view->GetAov()),
				aspect,
				view->GetNearClip(),
				view->GetFarClip(),
				view->GetOrthoLeft(),
				view->GetOrthoRight(),
				view->GetOrthoTop(),
				view->GetOrthoBottom());
			glbin_lg_renderer.HandleProjection(view->GetPersp());
			view->SetProjection(glbin_lg_renderer.GetProjectionMatrix());
			normal_proj = false;
		}
	}

	if (normal_proj)
	{
		if (view->GetPersp())
		{
			view->SetProjection(
				view->ComputePerspectiveProjection(aspect));
		}
		else
		{
			view->SetProjection(
				view->ComputeOrthographicProjection());
		}
	}
}

void ViewRenderer::HandleCamera(bool vr)
{
	auto view = view_.lock();
	if (!view)
		return;

	glm::vec3 eye, center, up;
	GetCameraSettings(eye, center, up);

	bool normal_camera = true;
	if (vr)
	{
		if (view->GetUseOpenXr())
		{
			if (glbin_settings.m_mv_hmd)
			{
				//get tracking pose matrix
				glm::mat4 mv_hmd = glbin_xr_renderer->GetModelViewMatrix(view->GetVrEyeIndex());
				mv_hmd = mv_hmd * glm::lookAt(eye, center, up);
				view->SetModelView(mv_hmd);
			}
			else
			{
				view->SetModelView(glm::lookAt(eye, center, up));
			}
			normal_camera = false;
		}
		else if (glbin_settings.m_hologram_mode)
		{
			fluo::Vector side = view->ComputeSideVec();
			if (glbin_settings.m_hologram_mode == 1)
			{
				side *= (view->GetVrEyeIndex() ? 1.0 : -1.0) * glbin_settings.m_eye_dist / 2.0;
				glm::vec3 offset(side.x(), side.y(), side.z());
				view->SetModelView(
					glm::lookAt(
					eye + offset,
					center + offset,
					up));
				normal_camera = false;
			}
			else if (glbin_settings.m_hologram_mode == 2)
			{
				glbin_lg_renderer.HandleCamera(view->GetPersp());
				glm::vec3 new_eye, new_center, new_up;
				glbin_lg_renderer.GetCamera(new_eye, new_center, new_up);
				view->SetModelView(glm::lookAt(new_eye, new_center, new_up));
				normal_camera = false;
			}
		}
	}

	if (normal_camera)
	{
		view->SetModelView(glm::lookAt(eye, center, up));
	}

	if (view->GetLockCamObject())
	{
		//rotate first
		glm::vec3 v1(0, 0, -1);//initial cam direction
		glm::mat4 mv_mat = view->ComputeDrawMat();
		fluo::Point loc_ctr = view->GetLockCenter();
		glm::vec4 lock_ctr(loc_ctr.x(), loc_ctr.y(), loc_ctr.z(), 1);
		lock_ctr = mv_mat * lock_ctr;
		glm::vec3 v2(lock_ctr);
		v2 = glm::normalize(v2);
		float c = glm::dot(v1, v2);
		if (std::abs(std::abs(c) - 1) < fluo::Epsilon())
			return;
		glm::vec3 v = glm::cross(v1, v2);
		glm::mat3 vx(
			0, -v.z, v.y,
			v.z, 0, -v.x,
			-v.y, v.x, 0);
		glm::mat3 vx2 = vx * vx;
		glm::mat3 rot3(1);
		rot3 += vx + vx2 / (1 + c);
		glm::mat4 rot4(rot3);
		view->SetModelView(rot4 * glm::lookAt(eye, center, up));
	}
}

void ViewRenderer::GetCameraSettings(glm::vec3& eye, glm::vec3& center, glm::vec3& up)
{
	auto view = view_.lock();
	if (!view)
		return;

	fluo::Vector pos = view->GetCameraTranslation();
	pos.normalize();
	if (view->GetCamMode() == 1)
		pos *= 0.1;
	else
		pos *= view->GetCenterEyeDist();
	view->SetCameraTranslation(pos);

	eye = glm::vec3(pos.x(), pos.y(), pos.z());
	center = glm::vec3(0.0);
	fluo::Vector cam_up = view->GetCameraUp();
	up = glm::vec3(cam_up.x(), cam_up.y(), cam_up.z());

	if (view->GetCamMode() == 1)
	{
		fluo::Point cam_ctr = view->GetCameraCenter();
		center = glm::vec3(cam_ctr.x(), cam_ctr.y(), cam_ctr.z());
		eye += center;
	}
}

void ViewRenderer::GetCameraSettingsOrthoFligt(glm::vec3& eye, glm::vec3& center, float& dist) const
{
	auto view = view_.lock();
	dist = view->ComputeCenterEyeDist();
	fluo::Vector cam_trans = view->GetCameraTranslation();
	glm::vec3 dir(cam_trans.x(), cam_trans.y(), cam_trans.z());
	dir = glm::normalize(dir);
	dir *= dist;
	eye = dir;
	center = glm::vec3(0.0);
}

float ViewRenderer::GetDistancePerspFlight() const
{
	auto view = view_.lock();
	auto cur_vd = view->GetCurrentVolume();
	if (!cur_vd)
		return 0.0f;
	fluo::Point p, ip;
	auto size = view->GetCanvasSize();
	int nx = size.w();
	int ny = size.h();
	int mode = 2;
	if (cur_vd->GetRenderMode() == flvr::RenderMode::Mip)
		mode = 1;
	glbin_volume_point.SetVolumeData(cur_vd);
	double dist = glbin_volume_point.GetPointVolume(nx / 2.0, ny / 2.0,
		mode, false, 0.01, p, ip);
	return dist;
}

void ViewRenderer::DrawViewQuad()
{
	auto quad_va =
		glbin_vertex_array_manager.vertex_array(flvr::VAType::VA_Norm_Square);
	assert(quad_va);
	quad_va->draw();
}

void ViewRenderer::DrawGradBg()
{
	auto base_buffer = glbin_framebuffer_manager.current();
	assert(base_buffer);
	flvr::FramebufferStateGuard fbg(*base_buffer);
	base_buffer->set_depth_test_enabled(false);
	base_buffer->set_blend_enabled_all(false);
	base_buffer->apply_state();

	//define colors
	fluo::Color color1, color2;
	fluo::HSVColor hsv_color1(m_bg_color);
	if (hsv_color1.val() > 0.5)
	{
		if (hsv_color1.sat() > 0.3)
		{
			color1 = fluo::Color(fluo::HSVColor(hsv_color1.hue(),
				hsv_color1.sat() * 0.1,
				std::min(hsv_color1.val() + 0.3, 1.0)));
			color2 = fluo::Color(fluo::HSVColor(hsv_color1.hue(),
				hsv_color1.sat() * 0.3,
				std::min(hsv_color1.val() + 0.1, 1.0)));
		}
		else
		{
			color1 = fluo::Color(fluo::HSVColor(hsv_color1.hue(),
				hsv_color1.sat() * 0.1,
				std::max(hsv_color1.val() - 0.6, 0.0)));
			color2 = fluo::Color(fluo::HSVColor(hsv_color1.hue(),
				hsv_color1.sat() * 0.3,
				std::max(hsv_color1.val() - 0.5, 0.0)));
		}
	}
	else
	{
		color1 = fluo::Color(fluo::HSVColor(hsv_color1.hue(),
			hsv_color1.sat() * 0.1,
			std::min(hsv_color1.val() + 0.7, 1.0)));
		color2 = fluo::Color(fluo::HSVColor(hsv_color1.hue(),
			hsv_color1.sat() * 0.3,
			std::min(hsv_color1.val() + 0.2, 1.0)));
	}

	//compute horizon
	glm::mat4 view_mat = glm::inverse(m_mv_mat);

	// Extract camera axes from the view matrix
	glm::vec3 cam_right = glm::normalize(glm::vec3(view_mat[0])); // X axis
	glm::vec3 cam_up = glm::normalize(glm::vec3(view_mat[1])); // Y axis
	glm::vec3 cam_forward = glm::normalize(glm::vec3(view_mat[2])); // Z axis

	//ndc transformation
	float horizon = 0.3f;
	float band_width = 0.1f;
	float r = 3.0f; // radius to fully enclose cube
	int nx, ny;
	view_->GetRenderSize(nx, ny);
	float aspect = static_cast<float>(nx) / static_cast<float>(ny);
	double v0, v1, v2, v3, vc;//min angle, band 1, band 2, max value
	auto compute_angle =
		[&cam_right, &cam_up, &cam_forward,
		&r, &aspect, &horizon, &band_width]
		(const glm::vec2& tc)
		{
			glm::vec2 ndc = 2.0f * tc - glm::vec2(1.0f);
			ndc.x *= aspect; // Adjust for aspect ratio
			ndc.y += r * horizon * 0.2f; // Adjust for horizon
			glm::vec3 origin = ndc.x * cam_right + ndc.y * cam_up;
			glm::vec3 dir = -glm::normalize(cam_forward);
			glm::vec3 hit = origin + r * dir;
			return glm::degrees(glm::atan(hit.y, glm::length(glm::vec2(hit.x, hit.z))));
		};
	v0 = compute_angle(glm::vec2(0.0, 0.0));
	v1 = compute_angle(glm::vec2(1.0, 0.0));
	v2 = compute_angle(glm::vec2(1.0, 1.0));
	v3 = compute_angle(glm::vec2(0.0, 1.0));
	vc = compute_angle(glm::vec2(0.5, 0.5));
	double mind = std::min({ v0, v1, v2, v3, vc });
	double maxd = std::max({ v0, v1, v2, v3, vc });
	v0 = mind;
	v1 = mind + (horizon - band_width) * (maxd - mind);
	v2 = mind + (horizon + band_width) * (maxd - mind);
	v3 = maxd;

	//set up shader
	auto shader = glbin_shader_manager.shader(gstImgShader,
		flvr::ShaderParams::Img(IMG_SHDR_GRADIENT_BACKGROUND, 0));
	assert(shader);
	shader->bind();

	shader->setLocalParam(0, m_bg_color.r(), m_bg_color.g(), m_bg_color.b(), 1.0);
	shader->setLocalParam(1, color1.r(), color1.g(), color1.b(), 1.0);
	shader->setLocalParam(2, color2.r(), color2.g(), color2.b(), 1.0);
	shader->setLocalParam(3, v0, v1, v2, v3);
	shader->setLocalParam(4, cam_right.x, cam_right.y, cam_right.z, r);
	shader->setLocalParam(5, cam_up.x, cam_up.y, cam_up.z, aspect);
	shader->setLocalParam(6, cam_forward.x, cam_forward.y, cam_forward.z, horizon);

	//draw
	DrawViewQuad();

	//restore
	shader->unbind();
	//fbg exits
}

void ViewRenderer::DrawGrid()
{
	auto base_buffer = glbin_framebuffer_manager.current();
	assert(base_buffer);
	flvr::FramebufferStateGuard fbg(*base_buffer);
	base_buffer->set_blend_enabled_all(false);
	base_buffer->set_depth_test_enabled(false);
	base_buffer->apply_state();

	auto shader = glbin_shader_manager.shader(gstImgShader,
		flvr::ShaderParams::Img(IMG_SHDR_DRAW_GEOMETRY, 0));
	assert(shader);
	shader->bind();

	fluo::Color text_color = GetTextColor();
	shader->setLocalParam(0, text_color.r(), text_color.g(), text_color.b(), 1.0);
	glm::mat4 matrix = m_proj_mat * m_mv_mat;
	shader->setLocalParamMatrix(0, glm::value_ptr(matrix));

	auto va_grid =
		glbin_vertex_array_manager.vertex_array(flvr::VAType::VA_Grid);
	assert(va_grid);
	//set parameters
	std::vector<std::pair<unsigned int, double>> params;
	params.push_back(std::pair<unsigned int, double>(0, 5.0));
	params.push_back(std::pair<unsigned int, double>(1, m_distance));
	va_grid->set_param(params);
	va_grid->draw();

	shader->unbind();
	//fbg exits
}

void ViewRenderer::DrawClippingPlanes(flvr::FaceWinding face_winding)
{
	//get clipping box to render
	auto view = glbin_current.render_view.lock();
	if (!view || view.get() != this)
		return;
	fluo::ClippingBox cb;
	fluo::Color color;
	int type = glbin_current.GetType();
	switch (type)
	{
	case 1://view
		cb = view->GetClippingBox();
		color = view->GetColor();
		break;
	case 2://volume
	{
		auto vd = glbin_current.vol_data.lock();
		if (vd)
		{
			cb = vd->GetClippingBox();
			color = vd->GetColor();
		}
	}
	break;
	case 3://mesh
	{
		auto md = glbin_current.mesh_data.lock();
		if (md)
		{
			cb = md->GetClippingBox();
			color = md->GetColor();
		}
	}
	break;
	default:
		return;
	}

	auto base = glbin_renderer_factory.getOrCreate(gstClippingBoxRenderer);
	auto renderer = std::dynamic_pointer_cast<flrd::ClippingBoxRenderer>(base);
	if (!renderer)
		return;

	renderer->setData(cb);

	auto context = std::dynamic_pointer_cast<flrd::ClippingBoxContext>(renderer->getContext());
	if (context)
	{
		context->winding = static_cast<flrd::FaceWinding>(face_winding);
		context->view = view;
		context->color = color;
		renderer->setContext(context);
	}

	renderer->render();
}

void ViewRenderer::DrawCamCtr()
{
	auto base = glbin_renderer_factory.getOrCreate(gstCamCenterRenderer);
	auto renderer = std::dynamic_pointer_cast<flrd::CamCenterRenderer>(base);
	if (!renderer)
		return;
	auto context = std::dynamic_pointer_cast<flrd::CamCenterContext>(renderer->getContext());
	if (context)
	{
		context->view = glbin_current.render_view;
		if (m_pin_rot_ctr)
		{
			context->style = flrd::CamCenterStyle::Crosshair;
			context->size = m_scale_factor * 5;
		}
		else
		{
			context->style = flrd::CamCenterStyle::CenterJack;
			if (m_camctr_size > 0.0)
				context->size = m_distance * tan(d2r(m_aov / 2.0)) * m_camctr_size / 10.0;
			else
				context->size = std::fabs(m_camctr_size);
		}
	}
	renderer->render();
}

void ViewRenderer::DrawLegend()
{
	float font_height =
		glbin_text_tex_manager.get_size() + 3.0f;

	int nx, ny;
	GetRenderSize(nx, ny);

	float xoffset = static_cast<float>(glbin_moviemaker.GetScalebarX());
	float yoffset = static_cast<float>(glbin_moviemaker.GetScalebarY());
	if (m_draw_frame)
	{
		xoffset += glbin_moviemaker.GetCropX();
		yoffset += glbin_moviemaker.GetCropY();
		if (m_scalebar_disp)
			if (glbin_moviemaker.GetScalebarPos() == 2 ||
				glbin_moviemaker.GetScalebarPos() == 3)
				yoffset += font_height * 1.5f;
	}

	float length = 0;
	float name_len = 0;
	float gap_width = font_height * 1.5f;
	float w = static_cast<float>(glbin_moviemaker.GetCropW());
	int lines = 0;
	//first pass
	for (auto it = m_vd_pop_list.begin(); it != m_vd_pop_list.end(); ++it)
	{
		auto vd = it->lock();
		if (vd && vd->GetLegend())
		{
			std::wstring vd_name = vd->GetName();
			name_len = m_text_renderer->render_text_length(vd_name) + font_height;
			length += name_len;
			if (length < float(m_draw_frame ? w : nx) - gap_width)
			{
				length += gap_width;
			}
			else
			{
				length = name_len + gap_width;
				lines++;
			}
		}
	}
	for (auto it = m_md_pop_list.begin(); it != m_md_pop_list.end(); ++it)
	{
		auto md = it->lock();
		if (md && md->GetLegend())
		{
			std::wstring md_name = md->GetName();
			name_len = m_text_renderer->render_text_length(md_name) + font_height;
			length += name_len;
			if (length < float(m_draw_frame ? w : nx) - gap_width)
			{
				length += gap_width;
			}
			else
			{
				length = name_len + gap_width;
				lines++;
			}
		}
	}

	//second pass
	int cur_line = 0;
	float xpos, ypos;
	length = 0.0;
	for (auto it = m_vd_pop_list.begin(); it != m_vd_pop_list.end(); ++it)
	{
		auto vd = it->lock();
		if (vd && vd->GetLegend())
		{
			std::wstring vd_name = vd->GetName();
			xpos = length;
			name_len = m_text_renderer->render_text_length(vd_name) + font_height;
			length += name_len;
			if (length < double(m_draw_frame ? w : nx) - gap_width)
			{
				length += gap_width;
			}
			else
			{
				length = name_len + gap_width;
				xpos = 0.0;
				cur_line++;
			}
			bool highlighted = false;
			auto cur_vd = glbin_current.vol_data.lock();
			if (glbin_current.GetType() == 2 &&
				cur_vd &&
				cur_vd->GetName() == vd_name)
				highlighted = true;
			xpos += xoffset;
			ypos = ny - (lines - cur_line + 0.1f) * font_height - yoffset;
			DrawText(xpos, ypos, nx, ny, vd_name,
				vd->GetColor(),
				font_height, highlighted);
		}
	}
	for (auto it = m_md_pop_list.begin(); it != m_md_pop_list.end(); ++it)
	{
		auto md = it->lock();
		if (md && md->GetLegend())
		{
			std::wstring md_name = md->GetName();
			xpos = length;
			name_len = m_text_renderer->render_text_length(md_name) + font_height;
			length += name_len;
			if (length < double(m_draw_frame ? w : nx) - gap_width)
			{
				length += gap_width;
			}
			else
			{
				length = name_len + gap_width;
				xpos = 0.0;
				cur_line++;
			}
			bool highlighted = false;
			auto cur_md = glbin_current.mesh_data.lock();
			if (glbin_current.GetType() == 3 &&
				md &&
				md->GetName() == md_name)
				highlighted = true;
			xpos += xoffset;
			ypos = ny - (lines - cur_line + 0.1f) * font_height - yoffset;
			DrawText(xpos, ypos, nx, ny, md_name,
				md->GetColor(),
				font_height, highlighted);
		}
	}

	m_sb_height = (lines + 1) * font_height;
}

void ViewRenderer::DrawScaleBar()
{
	if (!m_scalebar_disp)
		return;
	auto va_scale_bar =
		glbin_vertex_array_manager.vertex_array(flvr::VAType::VA_Scale_Bar);
	assert(va_scale_bar);

	auto base_buffer = glbin_framebuffer_manager.current();
	assert(base_buffer);
	flvr::FramebufferStateGuard fbg(*base_buffer);
	base_buffer->set_blend_enabled_all(false);
	base_buffer->set_depth_test_enabled(false);
	base_buffer->apply_state();

	bool draw_text = m_scalebar_disp > 1;

	int nx, ny;
	GetRenderSize(nx, ny);
	float sb_x, sb_y, sb_w, sb_h;
	float sx, sy;
	sx = static_cast<float>(2.0 / nx);
	sy = static_cast<float>(2.0 / ny);
	float px, py, ph;
	glm::mat4 proj_mat = glm::ortho(0.0f, 1.0f, 0.0f, 1.0f);
	float len = static_cast<float>(m_sb_length / (m_ortho_right - m_ortho_left));
	sb_w = len * nx;
	sb_h = static_cast<float>(glbin_settings.m_line_width * 3);
	float textlen = m_text_renderer->render_text_length(m_sb_text);
	fluo::Color text_color = GetTextColor();
	float font_height = 0;
	if (draw_text)
		font_height = static_cast<float>(glbin_text_tex_manager.get_size() + 3.0);

	std::vector<std::pair<unsigned int, double>> params;
	if (m_draw_frame)
	{
		float framex = static_cast<float>(glbin_moviemaker.GetCropX());
		float framey = static_cast<float>(glbin_moviemaker.GetCropY());
		float framew = static_cast<float>(glbin_moviemaker.GetCropW());
		float frameh = static_cast<float>(glbin_moviemaker.GetCropH());
		if (m_enlarge)
		{
			framew *= static_cast<float>(m_enlarge_scale);
			frameh *= static_cast<float>(m_enlarge_scale);
			framex *= static_cast<float>(m_enlarge_scale);
			framey *= static_cast<float>(m_enlarge_scale);
		}
		switch (glbin_moviemaker.GetScalebarPos())
		{
		case 0:
			sb_x = framex + glbin_moviemaker.GetScalebarX() + sb_w;
			sb_y = framey + frameh - glbin_moviemaker.GetScalebarY() - 1.1f * font_height;
			break;
		case 1:
			sb_x = framex + framew - glbin_moviemaker.GetScalebarX();
			sb_y = framey + frameh - glbin_moviemaker.GetScalebarY() - 1.1f * font_height;
			break;
		case 2:
			sb_x = framex + glbin_moviemaker.GetScalebarX() + sb_w;
			sb_y = framey + glbin_moviemaker.GetScalebarY() + sb_h;
			break;
		case 3:
		default:
			sb_x = framex + framew - glbin_moviemaker.GetScalebarX();
			sb_y = framey + glbin_moviemaker.GetScalebarY() + sb_h;
			break;
		}
	}
	else
	{
		sb_x = static_cast<float>(nx - 20);
		sb_y = 20;
	}
	px = sb_x / nx;
	py = sb_y / ny;
	ph = sb_h / ny;
	if (m_enlarge)
		ph *= static_cast<float>(m_enlarge_scale);
	params.push_back(std::pair<unsigned int, double>(0, px));
	params.push_back(std::pair<unsigned int, double>(1, py));
	params.push_back(std::pair<unsigned int, double>(2, len));
	params.push_back(std::pair<unsigned int, double>(3, ph));

	if (draw_text)
	{
		px = sb_x - 0.5f * (sb_w + textlen + nx);
		py = sb_y + 0.5f * font_height - ny / 2.0f;
		m_text_renderer->render_text(
			m_sb_text, text_color,
			px * sx, py * sy, sx, sy);
	}

	auto shader =
		glbin_shader_manager.shader(gstImgShader,
			flvr::ShaderParams::Img(IMG_SHDR_DRAW_GEOMETRY, 0));
	assert(shader);
	shader->bind();

	shader->setLocalParamMatrix(0, glm::value_ptr(proj_mat));
	shader->setLocalParam(0, text_color.r(), text_color.g(), text_color.b(), 1.0);
	va_scale_bar->set_param(params);
	va_scale_bar->draw();

	shader->unbind();
	//fbg exits
}

void ViewRenderer::DrawColormap()
{
	if (!m_colormap_disp)
		return;

	auto cur_vd = m_cur_vol.lock();
	if (!cur_vd)
		return;
	if (cur_vd->GetMainColorMode() != flvr::ColorMode::Colormap)
		return;

	auto base_buffer = glbin_framebuffer_manager.current();
	assert(base_buffer);
	flvr::FramebufferStateGuard fbg(*base_buffer);
	base_buffer->set_depth_test_enabled(false);
	base_buffer->set_blend_enabled_all(true);
	base_buffer->set_blend_func_all(
		flvr::BlendFactor::SrcAlpha, flvr::BlendFactor::OneMinusSrcAlpha,
		flvr::BlendFactor::SrcAlpha, flvr::BlendFactor::OneMinusSrcAlpha);
	base_buffer->apply_state();

	double max_val = 255.0;
	bool enable_alpha = false;

	double low, high;
	cur_vd->GetColormapValues(low, high);
	m_value_2 = low;
	m_value_6 = high;
	m_value_4 = (low + high) / 2.0;
	m_value_3 = (low + m_value_4) / 2.0;
	m_value_5 = (m_value_4 + high) / 2.0;
	max_val = cur_vd->GetMaxValue();
	enable_alpha = cur_vd->GetAlphaEnable();
	SetColormapColors(
		cur_vd->GetColormap(),
		cur_vd->GetColor(),
		cur_vd->GetMaskColor(),
		cur_vd->GetColormapInv());

	float offset = 0;
	if (m_draw_legend)
		offset = static_cast<float>(glbin_text_tex_manager.get_size() + 3.0);

	int nx, ny;
	GetRenderSize(nx, ny);
	float sx, sy;//normalized size
	sx = static_cast<float>(2.0 / nx);
	sy = static_cast<float>(2.0 / ny);
	float px, py, ph, pw;//normalized pos
	float cmx, cmy, cmw, cmh;//pixel pos and size
	cmw = 40;
	float txx, txy;//pixel pos of text

	std::wstring wstr;
	std::vector<float> vertex;
	vertex.reserve(98);
	//draw colormap
	if (m_draw_frame)
	{
		float framex = static_cast<float>(glbin_moviemaker.GetCropX());
		float framey = static_cast<float>(glbin_moviemaker.GetCropY());
		float framew = static_cast<float>(glbin_moviemaker.GetCropW());
		float frameh = static_cast<float>(glbin_moviemaker.GetCropH());
		if (m_enlarge)
		{
			framew *= static_cast<float>(m_enlarge_scale);
			frameh *= static_cast<float>(m_enlarge_scale);
			framex *= static_cast<float>(m_enlarge_scale);
			framey *= static_cast<float>(m_enlarge_scale);
		}
		wstr = std::to_wstring(88);
		float textlen =
			m_text_renderer->render_text_length(wstr);

		switch (glbin_moviemaker.GetScalebarPos())
		{
		case 0:
		case 2:
			cmx = framex + framew - glbin_moviemaker.GetScalebarX() - cmw;
			cmy = framey + 20 + glbin_moviemaker.GetScalebarY() + offset;
			txx = cmx - cmw;
			break;
		case 1:
		case 3:
		default:
			cmx = framex + glbin_moviemaker.GetScalebarX();
			cmy = framey + 20 + glbin_moviemaker.GetScalebarY() + offset;
			txx = cmx + cmw;
			break;
		}
		cmh = frameh > 300 ? 300 : frameh - 40 - glbin_moviemaker.GetScalebarY() - offset;
		cmh = std::max(cmh, 40.0f);
		txy = cmy;
	}
	else
	{
		cmx = 20;
		cmy = 20 + offset;
		cmh = static_cast<float>(std::min(ny, 300));
		txx = cmx + cmw;
		txy = cmy;
	}

	if (m_colormap_disp > 1)
	{
		fluo::Color text_color = GetTextColor();
		double minv, maxv;
		cur_vd->GetColormapRange(minv, maxv);
		int pres = (maxv - minv) < 10 ? 3 : 0;

		auto to_wstring = [](double value, int precision = 0) {
			std::wostringstream oss;
			oss.precision(precision);
			oss << std::fixed << (precision ? value : std::round(value));
			return oss.str();
			};

		px = static_cast<float>(txx - nx / 2.0);
		//value 1
		py = static_cast<float>(txy - ny / 2.0);
		wstr = to_wstring(minv, pres);
		m_text_renderer->render_text(
			wstr, text_color,
			px * sx, py * sy, sx, sy);
		//value 2
		py = static_cast<float>(txy + cmh * m_value_2 - ny / 2.0);
		wstr = to_wstring(m_value_2 * (maxv - minv) + minv, pres);
		m_text_renderer->render_text(
			wstr, text_color,
			px * sx, py * sy, sx, sy);
		//value 4
		py = static_cast<float>(txy + cmh * m_value_4 - ny / 2.0);
		wstr = to_wstring(m_value_4 * (maxv - minv) + minv, pres);
		m_text_renderer->render_text(
			wstr, text_color,
			px * sx, py * sy, sx, sy);
		//value 6
		py = static_cast<float>(txy + cmh * m_value_6 - ny / 2.0);
		wstr = to_wstring(m_value_6 * (maxv - minv) + minv, pres);
		m_text_renderer->render_text(
			wstr, text_color,
			px * sx, py * sy, sx, sy);
		//value 7
		py = static_cast<float>(txy + cmh - ny / 2.0);
		wstr = to_wstring(maxv, pres);
		m_text_renderer->render_text(
			wstr, text_color,
			px * sx, py * sy, sx, sy);
	}

	px = cmx / nx;
	py = cmy / ny;
	pw = cmw / nx;
	ph = cmh / ny;
	if (m_enlarge)
	{
		pw *= static_cast<float>(m_enlarge_scale);
		ph *= static_cast<float>(m_enlarge_scale);
	}
	vertex.push_back(static_cast<float>(px));				vertex.push_back(static_cast<float>(py));					vertex.push_back(0.0f);
	vertex.push_back(static_cast<float>(m_color_1.r()));	vertex.push_back(static_cast<float>(m_color_1.g()));		vertex.push_back(static_cast<float>(m_color_1.b())); vertex.push_back(enable_alpha ? 0.0f : 1.0f);
	vertex.push_back(static_cast<float>(px + pw));			vertex.push_back(static_cast<float>(py));					vertex.push_back(0.0f);
	vertex.push_back(static_cast<float>(m_color_1.r()));	vertex.push_back(static_cast<float>(m_color_1.g()));		vertex.push_back(static_cast<float>(m_color_1.b())); vertex.push_back(enable_alpha ? 0.0f : 1.0f);
	vertex.push_back(static_cast<float>(px));				vertex.push_back(static_cast<float>(py + ph * m_value_2));	vertex.push_back(0.0f);
	vertex.push_back(static_cast<float>(m_color_2.r()));	vertex.push_back(static_cast<float>(m_color_2.g()));		vertex.push_back(static_cast<float>(m_color_2.b())); vertex.push_back(enable_alpha ? static_cast<float>(m_value_2) : 1.0f);
	vertex.push_back(static_cast<float>(px + pw));			vertex.push_back(static_cast<float>(py + ph * m_value_2));	vertex.push_back(0.0f);
	vertex.push_back(static_cast<float>(m_color_2.r()));	vertex.push_back(static_cast<float>(m_color_2.g()));		vertex.push_back(static_cast<float>(m_color_2.b())); vertex.push_back(enable_alpha ? static_cast<float>(m_value_2) : 1.0f);
	vertex.push_back(static_cast<float>(px));				vertex.push_back(static_cast<float>(py + ph * m_value_3));	vertex.push_back(0.0f);
	vertex.push_back(static_cast<float>(m_color_3.r()));	vertex.push_back(static_cast<float>(m_color_3.g()));		vertex.push_back(static_cast<float>(m_color_3.b())); vertex.push_back(enable_alpha ? static_cast<float>(m_value_3) : 1.0f);
	vertex.push_back(static_cast<float>(px + pw));			vertex.push_back(static_cast<float>(py + ph * m_value_3));	vertex.push_back(0.0f);
	vertex.push_back(static_cast<float>(m_color_3.r()));	vertex.push_back(static_cast<float>(m_color_3.g()));		vertex.push_back(static_cast<float>(m_color_3.b())); vertex.push_back(enable_alpha ? static_cast<float>(m_value_3) : 1.0f);
	vertex.push_back(static_cast<float>(px));				vertex.push_back(static_cast<float>(py + ph * m_value_4));	vertex.push_back(0.0f);
	vertex.push_back(static_cast<float>(m_color_4.r()));	vertex.push_back(static_cast<float>(m_color_4.g()));		vertex.push_back(static_cast<float>(m_color_4.b())); vertex.push_back(enable_alpha ? static_cast<float>(m_value_4) : 1.0f);
	vertex.push_back(static_cast<float>(px + pw));			vertex.push_back(static_cast<float>(py + ph * m_value_4));	vertex.push_back(0.0f);
	vertex.push_back(static_cast<float>(m_color_4.r()));	vertex.push_back(static_cast<float>(m_color_4.g()));		vertex.push_back(static_cast<float>(m_color_4.b())); vertex.push_back(enable_alpha ? static_cast<float>(m_value_4) : 1.0f);
	vertex.push_back(static_cast<float>(px));				vertex.push_back(static_cast<float>(py + ph * m_value_5));	vertex.push_back(0.0f);
	vertex.push_back(static_cast<float>(m_color_5.r()));	vertex.push_back(static_cast<float>(m_color_5.g()));		vertex.push_back(static_cast<float>(m_color_5.b())); vertex.push_back(enable_alpha ? static_cast<float>(m_value_5) : 1.0f);
	vertex.push_back(static_cast<float>(px + pw));			vertex.push_back(static_cast<float>(py + ph * m_value_5));	vertex.push_back(0.0f);
	vertex.push_back(static_cast<float>(m_color_5.r()));	vertex.push_back(static_cast<float>(m_color_5.g()));		vertex.push_back(static_cast<float>(m_color_5.b())); vertex.push_back(enable_alpha ? static_cast<float>(m_value_5) : 1.0f);
	vertex.push_back(static_cast<float>(px));				vertex.push_back(static_cast<float>(py + ph * m_value_6));	vertex.push_back(0.0f);
	vertex.push_back(static_cast<float>(m_color_6.r()));	vertex.push_back(static_cast<float>(m_color_6.g()));		vertex.push_back(static_cast<float>(m_color_6.b())); vertex.push_back(enable_alpha ? static_cast<float>(m_value_6) : 1.0f);
	vertex.push_back(static_cast<float>(px + pw));			vertex.push_back(static_cast<float>(py + ph * m_value_6));	vertex.push_back(0.0f);
	vertex.push_back(static_cast<float>(m_color_6.r()));	vertex.push_back(static_cast<float>(m_color_6.g()));		vertex.push_back(static_cast<float>(m_color_6.b())); vertex.push_back(enable_alpha ? static_cast<float>(m_value_6) : 1.0f);
	vertex.push_back(static_cast<float>(px));				vertex.push_back(static_cast<float>(py + ph));				vertex.push_back(0.0f);
	vertex.push_back(static_cast<float>(m_color_7.r()));	vertex.push_back(static_cast<float>(m_color_7.g()));		vertex.push_back(static_cast<float>(m_color_7.b())); vertex.push_back(1.0f);
	vertex.push_back(static_cast<float>(px + pw));			vertex.push_back(static_cast<float>(py + ph));				vertex.push_back(0.0f);
	vertex.push_back(static_cast<float>(m_color_7.r()));	vertex.push_back(static_cast<float>(m_color_7.g()));		vertex.push_back(static_cast<float>(m_color_7.b())); vertex.push_back(1.0f);

	auto shader = glbin_shader_manager.shader(gstImgShader,
		flvr::ShaderParams::Img(IMG_SHDR_DRAW_GEOMETRY_COLOR4, 0));
	assert(shader);
	shader->bind();

	glm::mat4 proj_mat = glm::ortho(0.0f, 1.0f, 0.0f, 1.0f);
	shader->setLocalParamMatrix(0, glm::value_ptr(proj_mat));

	auto va_colormap =
		glbin_vertex_array_manager.vertex_array(flvr::VAType::VA_Color_Map);
	assert(va_colormap);
	va_colormap->set_param(vertex);
	va_colormap->draw();

	shader->unbind();
	//fbg exits
}

void ViewRenderer::DrawCropFrame()
{
	auto va_frame =
		glbin_vertex_array_manager.vertex_array(flvr::VAType::VA_Crop_Frame);
	assert(va_frame);

	auto base_buffer = glbin_framebuffer_manager.current();
	assert(base_buffer);
	flvr::FramebufferStateGuard fbg(*base_buffer);
	base_buffer->set_depth_test_enabled(false);
	base_buffer->apply_state();

	int nx, ny;
	GetRenderSize(nx, ny);
	glm::mat4 proj_mat = glm::ortho(float(0), float(nx), float(0), float(ny));

	auto shader = glbin_shader_manager.shader(gstImgShader,
		flvr::ShaderParams::Img(IMG_SHDR_DRAW_GEOMETRY, 0));
	assert(shader);
	shader->bind();

	shader->setLocalParam(0, 1.0, 1.0, 0.0, 1.0);
	shader->setLocalParamMatrix(0, glm::value_ptr(proj_mat));

	//draw frame
	std::vector<std::pair<unsigned int, double>> params;
	params.push_back(std::pair<unsigned int, double>(0, glbin_moviemaker.GetCropX()));
	params.push_back(std::pair<unsigned int, double>(1, glbin_moviemaker.GetCropY()));
	params.push_back(std::pair<unsigned int, double>(2, glbin_moviemaker.GetCropW()));
	params.push_back(std::pair<unsigned int, double>(3, glbin_moviemaker.GetCropH()));
	va_frame->set_param(params);
	va_frame->draw();

	shader->unbind();
	//fbg exits
}

void ViewRenderer::DrawInfo(int nx, int ny, bool intactive)
{
	float sx, sy;
	sx = static_cast<float>(2.0 / nx);
	sy = static_cast<float>(2.0 / ny);
	float px, py;
	float gapw = static_cast<float>(glbin_text_tex_manager.get_size());
	float gaph = gapw * 2.0f;

	double fps = 1.0 / glbin.getStopWatch(gstStopWatch)->average();
	fps = std::max(fps, 0.0);
	fluo::Color text_color = GetTextColor();
	std::wstring str;
	std::wostringstream tos;

	tos << L"FPS: " << std::fixed << std::setprecision(2) << fps;
	if (glbin_settings.m_mem_swap)
	{
		tos << L", Interact: " << (intactive ? L"Yes" : L"No")
			<< L", Bricks: " << flvr::TextureRenderer::get_finished_bricks()
			<< L", Quota: " << flvr::TextureRenderer::get_quota_bricks()
			<< L", Update Time: " << flvr::TextureRenderer::get_cor_up_time();
	}
	if (glbin_vol_selector.GetBrushUsePres())
		tos << L", Pressure: " << std::fixed << std::setprecision(2) << glbin_vol_selector.GetPressure();

	str = tos.str();
	px = static_cast<float>(gapw - nx / 2.0);
	py = static_cast<float>(ny / 2.0 - gaph / 2.0);
	m_text_renderer->render_text(
		str, text_color,
		px * sx, py * sy, sx, sy);

	tos.str(L"");
	tos.clear();

	auto cur_vd = m_cur_vol.lock();

	if ((m_draw_info & INFO_T) &&
		(m_draw_info & INFO_X) &&
		(m_draw_info & INFO_Y) &&
		(m_draw_info & INFO_Z))
	{
		fluo::Point p;
		glbin_volume_point.SetVolumeData(cur_vd);
		if ((glbin_volume_point.GetPointVolumeBoxOnePoint(m_mouse_x, m_mouse_y, p) > 0.0) ||
			glbin_volume_point.GetPointPlane(m_mouse_x, m_mouse_y, 0, p) > 0.0)
		{
			tos << L"T: " << m_tseq_cur_num
				<< L", X: " << std::fixed << std::setprecision(2) << p.x()
				<< L", Y: " << std::fixed << std::setprecision(2) << p.y()
				<< L", Z: " << std::fixed << std::setprecision(2) << p.z();
			str = tos.str();
			px = static_cast<float>(gapw - nx / 2.0);
			py = static_cast<float>(ny / 2.0 - gaph);
			m_text_renderer->render_text(
				str, text_color,
				px * sx, py * sy, sx, sy);
		}
	}
	else if (m_draw_info & INFO_Z)
	{
		if (cur_vd)
		{
			auto clips = cur_vd->GetClippingBox();
			double val = clips.GetClipWorld(fluo::ClipPlane::ZNeg);
			tos << L"Z: " << std::fixed << std::setprecision(2) << val << L"\u03BCm";
			str = tos.str();
			if (m_draw_frame)
			{
				px = static_cast<float>(0.01 * glbin_moviemaker.GetCropW() + glbin_moviemaker.GetCropX() - nx / 2.0);
				py = static_cast<float>(0.04 * glbin_moviemaker.GetCropH() + glbin_moviemaker.GetCropY() - ny / 2.0);
			}
			else
			{
				px = static_cast<float>(0.01 * nx - nx / 2.0);
				py = static_cast<float>(0.04 * ny - ny / 2.0);
			}
			m_text_renderer->render_text(
				str, text_color,
				px * sx, py * sy, sx, sy);
		}
	}

	if (glbin_settings.m_test_wiref)
	{
		if (m_channel_mix_mode == ChannelMixMode::Depth && m_mvr)
		{
			str = L"SLICES: " + std::to_wstring(m_mvr->get_slice_num());
			px = static_cast<float>(gapw - nx / 2.0);
			py = static_cast<float>(ny / 2.0 - gaph * 1.5);
			m_text_renderer->render_text(
				str, text_color,
				px * sx, py * sy, sx, sy);
		}
		else
		{
			for (auto it = m_vd_pop_list.begin(); it != m_vd_pop_list.end(); ++it)
			{
				auto vd = it->lock();
				if (vd)
				{
					auto index = std::distance(m_vd_pop_list.begin(), it);
					str = L"SLICES_" + std::to_wstring(index + 1) + L": " + std::to_wstring(vd->GetVolumeRenderer().get_slice_num());
					px = static_cast<float>(gapw - nx / 2.0);
					py = static_cast<float>(ny / 2.0 - gaph * (3 + index) / 2);
					m_text_renderer->render_text(
						str, text_color,
						px * sx, py * sy, sx, sy);
				}
			}
		}
	}
}

//draw the brush outlines
void ViewRenderer::DrawBrushOutlines()
{
	if (!PointInView(old_mouse_X, old_mouse_Y))
		return;

	double pressure = glbin_vol_selector.GetNormPress();
	int nx, ny;
	GetRenderSize(nx, ny);
	float sx, sy;
	sx = static_cast<float>(2.0 / nx);
	sy = static_cast<float>(2.0 / ny);

	//draw the circles
	//set up the matrices
	glm::mat4 proj_mat;
	double cx, cy;
	if (glbin_vol_selector.GetBrushSizeData())
	{
		proj_mat = glm::ortho(float(m_ortho_left), float(m_ortho_right),
			float(m_ortho_top), float(m_ortho_bottom));
		cx = m_ortho_left + old_mouse_X * (m_ortho_right - m_ortho_left) / nx;
		cy = m_ortho_bottom + old_mouse_Y * (m_ortho_top - m_ortho_bottom) / ny;
	}
	else
	{
		proj_mat = glm::ortho(float(0), float(nx), float(0), float(ny));
		cx = old_mouse_X;
		cy = ny - old_mouse_Y;
	}

	//attributes
	auto base_buffer = glbin_framebuffer_manager.current();
	assert(base_buffer);
	flvr::FramebufferStateGuard fbg(*base_buffer);
	base_buffer->set_depth_test_enabled(false);
	base_buffer->apply_state();

	flrd::SelectMode sel_mode = glbin_vol_selector.GetSelectMode();

	fluo::Color text_color = GetTextColor();

	double br1 = glbin_vol_selector.GetBrushSize1();
	double br2 = glbin_vol_selector.GetBrushSize2();

	if (sel_mode == flrd::SelectMode::SingleSelect ||
		sel_mode == flrd::SelectMode::Append ||
		sel_mode == flrd::SelectMode::Segment ||
		sel_mode == flrd::SelectMode::Mesh)
	{
		br1 *= pressure;
		br2 *= pressure;
	}
	else if (sel_mode == flrd::SelectMode::Solid)
	{
		br1 *= pressure;
		br2 = -1.0;
	}
	else if (sel_mode == flrd::SelectMode::Eraser ||
		sel_mode == flrd::SelectMode::Diffuse)
	{
		br1 = -1.0;
		br2 *= pressure;
	}
	DrawBrushCircles(cx, cy, br1, br2, text_color, proj_mat);

	float cx2 = static_cast<float>(old_mouse_X);
	float cy2 = static_cast<float>(ny - old_mouse_Y);
	float px, py;
	px = static_cast<float>(cx2 - 7 - nx / 2.0);
	py = static_cast<float>(cy2 - 3 - ny / 2.0);
	std::wstring wstr;
	switch (sel_mode)
	{
	case flrd::SelectMode::SingleSelect:
		wstr = L"1";
		break;
	case flrd::SelectMode::Append:
	case flrd::SelectMode::Segment:
	case flrd::SelectMode::Mesh:
		wstr = L"+";
		break;
	case flrd::SelectMode::Eraser:
		wstr = L"-";
		break;
	case flrd::SelectMode::Diffuse:
		wstr = L"*";
		break;
	}
	m_text_renderer->render_text(wstr, text_color, px * sx, py * sy, sx, sy);
}

void ViewRenderer::DrawBrushCircles(double cx, double cy,
	double r1, double r2, fluo::Color& color, glm::mat4& matrix)
{
	auto shader = glbin_shader_manager.shader(gstImgShader,
		flvr::ShaderParams::Img(IMG_SHDR_DRAW_GEOMETRY, 0));
	assert(shader);
	shader->bind();

	shader->setLocalParam(0, color.r(), color.g(), color.b(), 1.0);
	//apply translate first
	glm::mat4 mat0 = matrix * glm::translate(
		glm::mat4(1), glm::vec3(cx, cy, 0.0));
	shader->setLocalParamMatrix(0, glm::value_ptr(mat0));

	auto va_circles =
		glbin_vertex_array_manager.vertex_array(flvr::VAType::VA_Brush_Circles);
	assert(va_circles);
	//set parameters
	std::vector<std::pair<unsigned int, double>> params;
	params.push_back(std::pair<unsigned int, double>(0, r1));
	params.push_back(std::pair<unsigned int, double>(1, r2));
	params.push_back(std::pair<unsigned int, double>(2, 60.0));
	va_circles->set_param(params);
	va_circles->draw();

	shader->unbind();
}

//paint strokes on the paint fbo
void ViewRenderer::GenerateBrushStrokes()
{
	int nx, ny;
	GetRenderSize(nx, ny);

	double pressure = glbin_vol_selector.GetNormPress();

	//generate texture and buffer objects
	//painting fbo
	auto paint_buffer = glbin_framebuffer_manager.framebuffer(
		flvr::FBRole::RenderColor, nx, ny, gstRBPaintBrush);
	assert(paint_buffer);
	paint_buffer->set_blend_enabled_all(true);
	paint_buffer->set_blend_equation_all(flvr::BlendEquation::Maximum, flvr::BlendEquation::Maximum);
	paint_buffer->set_blend_func_all(
		flvr::BlendFactor::One, flvr::BlendFactor::One,
		flvr::BlendFactor::One, flvr::BlendFactor::One);
	auto fbg = glbin_framebuffer_manager.bind_scoped(paint_buffer);
	//clear if asked so
	if (m_clear_paint)
	{
		paint_buffer->clear_base(true, false);
		//DBGPRINT(L"Paint cleared\n");
		m_clear_paint = false;
	}

	//paint shader
	auto paint_shader = glbin_shader_manager.shader(gstImgShader,
		flvr::ShaderParams::Img(IMG_SHDR_PAINT, 0));
	assert(paint_shader);
	paint_shader->bind();

	double radius1 = glbin_vol_selector.GetBrushSize1();
	double radius2 = glbin_vol_selector.GetBrushSize2();
	double bspc = glbin_vol_selector.GetBrushSpacing();
	bool bs_data = glbin_vol_selector.GetBrushSizeData();
	double px = double(old_mouse_X - prv_mouse_X);
	double py = double(old_mouse_Y - prv_mouse_Y);
	double dist = sqrt(px * px + py * py);
	double step = radius1 * pressure * bspc;
	int repeat = static_cast<int>(std::round(dist / step));
	double spx = (double)prv_mouse_X;
	double spy = (double)prv_mouse_Y;
	if (repeat > 0)
	{
		px /= repeat;
		py /= repeat;
	}

	//set the width and height
	if (bs_data)
		paint_shader->setLocalParam(1, m_ortho_right - m_ortho_left,
			m_ortho_top - m_ortho_bottom, 0.0f, 0.0f);
	else
		paint_shader->setLocalParam(1, nx, ny, 0.0f, 0.0f);

	double x, y;
	double cx, cy;
	for (int i = 0; i <= repeat; i++)
	{
		x = spx + i * px;
		y = spy + i * py;
		if (bs_data)
		{
			cx = x * (m_ortho_right - m_ortho_left) / nx;
			cy = (ny - y) * (m_ortho_top - m_ortho_bottom) / ny;
		}
		else
		{
			cx = x;
			cy = double(ny) - y;
		}
		switch (glbin_vol_selector.GetSelectMode())
		{
		case flrd::SelectMode::Eraser:
			radius1 = radius2;
			break;
		case flrd::SelectMode::Diffuse:
			radius1 = 0.0;
			break;
		case flrd::SelectMode::Solid:
			radius2 = radius1;
			break;
		default:
			break;
		}
		//send uniforms to paint shader
		paint_shader->setLocalParam(0, cx, cy,
			radius1 * pressure,
			radius2 * pressure);
		//DBGPRINT(L"Generate stroke: cx: %f, cy: %f, r1: %f, r2: %f\n", cx, cy, radius1 * pressure, radius2 * pressure);
		//draw a square
		DrawViewQuad();
	}

	//release paint shader
	paint_shader->unbind();
}

//show the stroke buffer
void ViewRenderer::DrawBrushStrokes()
{
	//painting texture
	auto paint_buffer = glbin_framebuffer_manager.framebuffer(gstRBPaintBrush);
	if (!paint_buffer)
		return;

	auto base_buffer = glbin_framebuffer_manager.current();
	assert(base_buffer);
	flvr::FramebufferStateGuard fbg(*base_buffer);
	base_buffer->set_blend_enabled_all(true);
	base_buffer->set_blend_func_all(
		flvr::BlendFactor::SrcAlpha, flvr::BlendFactor::OneMinusSrcAlpha,
		flvr::BlendFactor::SrcAlpha, flvr::BlendFactor::OneMinusSrcAlpha);
	//draw the final buffer to the windows buffer
	paint_buffer->bind_texture(flvr::AttachmentPoint::Color(0), 0);

	auto img_shader = glbin_shader_manager.shader(gstImgShader,
		flvr::ShaderParams::Img(IMG_SHDR_TEXTURE_LOOKUP, 0));
	assert(img_shader);
	img_shader->bind();

	DrawViewQuad();

	img_shader->unbind();
	paint_buffer->unbind_texture(flvr::AttachmentPoint::Color(0));
}

void ViewRenderer::DrawHologramFramebuffer()
{
	int vr_x, vr_y, gl_x, gl_y;
	view_->GetRenderSize(vr_x, vr_y);
	gl_x = m_gl_size.w();
	gl_y = m_gl_size.h();
	if (glbin_settings.m_sbs)
		vr_x /= 2;
	int vp_y = static_cast<int>(std::round((double)gl_x * vr_y / vr_x / 2.0));
	auto base_buffer = glbin_framebuffer_manager.framebuffer(gstRBViewBase);
	assert(base_buffer);
	flvr::FramebufferStateGuard fbg(*base_buffer);
	base_buffer->set_viewport({ 0, 0, gl_x, vp_y });
	base_buffer->set_blend_enabled_all(false);
	base_buffer->set_depth_test_enabled(false);
	glbin_framebuffer_manager.bind(base_buffer);

	//draw in fluorender
	auto img_shader = glbin_shader_manager.shader(gstImgShader,
		flvr::ShaderParams::Img(IMG_SHDR_TEXTURE_LOOKUP, 0));
	assert(img_shader);
	img_shader->bind();

	//left eye
	auto buffer_left = glbin_framebuffer_manager.framebuffer(gstRBVrLeft);
	assert(buffer_left);
	buffer_left->bind_texture(flvr::AttachmentPoint::Color(0), 0);
	auto quad_va = glbin_vertex_array_manager.vertex_array(flvr::VAType::VA_Left_Square);
	assert(quad_va);
	quad_va->draw();
	buffer_left->unbind_texture(flvr::AttachmentPoint::Color(0));

	//right eye
	auto buffer_right = glbin_framebuffer_manager.framebuffer(gstRBVrRight);
	assert(buffer_right);
	buffer_right->bind_texture(flvr::AttachmentPoint::Color(0), 0);
	quad_va = glbin_vertex_array_manager.vertex_array(flvr::VAType::VA_Right_Square);
	assert(quad_va);
	quad_va->draw();
	buffer_right->unbind_texture(flvr::AttachmentPoint::Color(0));

	img_shader->unbind();

	//draw in headset
	std::vector<std::shared_ptr<flvr::Framebuffer>> fbos;
	//left eye
	fbos.push_back(buffer_left);
	//right eye
	fbos.push_back(buffer_right);
	//openxr draw
	if (m_use_openxr)
	{
		glbin_xr_renderer->Draw(fbos);
		glbin_xr_renderer->EndFrame();
	}
}

void ViewRenderer::ResetEnlarge()
{
	//skip if not done with loop
	if (glbin_settings.m_mem_swap &&
		flvr::TextureRenderer::get_start_update_loop() &&
		!flvr::TextureRenderer::get_done_update_loop())
		return;
	glbin_text_tex_manager.set_enlarge_scale(1);
	if (m_enlarge)
		m_gl_size = Size2D(static_cast<int>(std::round(m_size.w() * m_enlarge_scale)),
			static_cast<int>(std::round(m_size.h() * m_enlarge_scale)));
	else
		m_gl_size = m_size;

	glbin_refresh_scheduler_manager.requestDraw(DrawRequest("Reset enlarge refresh", { static_cast<int>(m_id) }));
}

//read pixels
void ViewRenderer::ReadPixels(
	int chann, bool fp32,
	int& x, int& y, int& w, int& h,
	void** image)
{
	if (m_draw_frame)
	{
		if (m_enlarge)
		{
			x = static_cast<int>(std::round(glbin_moviemaker.GetCropX() * m_enlarge_scale));
			y = static_cast<int>(std::round(glbin_moviemaker.GetCropY() * m_enlarge_scale));
			w = static_cast<int>(std::round(glbin_moviemaker.GetCropW() * m_enlarge_scale));
			h = static_cast<int>(std::round(glbin_moviemaker.GetCropH() * m_enlarge_scale));
		}
		else
		{
			x = glbin_moviemaker.GetCropX();
			y = glbin_moviemaker.GetCropY();
			w = glbin_moviemaker.GetCropW();
			h = glbin_moviemaker.GetCropH();
		}
	}
	else
	{
		x = 0;
		y = 0;
		w = m_gl_size.w();
		h = m_gl_size.h();
	}

	if (fp32)
		*image = new float[w * h * chann];
	else
		*image = new unsigned char[w * h * chann];

	if (m_enlarge || fp32)
	{
		auto data_buffer = GetDataFramebuffer();
		assert(data_buffer);
		//draw the final buffer to itself
		data_buffer->set_blend_enabled(0, true);
		data_buffer->set_blend_func(0,
			flvr::BlendFactor::One, flvr::BlendFactor::OneMinusSrcAlpha,
			flvr::BlendFactor::One, flvr::BlendFactor::OneMinusSrcAlpha);
		data_buffer->set_depth_test_enabled(false);
		auto guard = glbin_framebuffer_manager.bind_scoped(data_buffer);
		data_buffer->bind_texture(flvr::AttachmentPoint::Color(0), 0);

		//2d adjustment
		auto img_shader = glbin_shader_manager.shader(gstImgShader,
			flvr::ShaderParams::Img(IMG_SHDR_BLEND_BRIGHT_BACKGROUND_HDR, 0));
		assert(img_shader);
		img_shader->bind();

		img_shader->setLocalParam(0, m_gamma.r(), m_gamma.g(), m_gamma.b(), 1.0);
		img_shader->setLocalParam(1, m_brightness.r(), m_brightness.g(), m_brightness.b(), 1.0);
		img_shader->setLocalParam(2, m_hdr.r(), m_hdr.g(), m_hdr.b(), 0.0);
		//2d adjustment

		DrawViewQuad();

		img_shader->unbind();
		data_buffer->unbind_texture(flvr::AttachmentPoint::Color(0));
		data_buffer->read(x, y, w, h,
			flvr::AttachmentPoint::Color(0),
			chann == 3 ? GL_RGB : GL_RGBA,
			fp32 ? GL_FLOAT : GL_UNSIGNED_BYTE, *image);
	}
	else
	{
		auto base_buffer =
			glbin_framebuffer_manager.framebuffer(gstRBViewBase);
		assert(base_buffer);
		base_buffer->read(x, y, w, h,
			flvr::AttachmentPoint::Color(0),
			chann == 3 ? GL_RGB : GL_RGBA,
			fp32 ? GL_FLOAT : GL_UNSIGNED_BYTE, *image);
	}
}

void ViewRenderer::ReadPixelsQuilt(
	int chann, bool fp32,
	int& x, int& y, int& w, int& h,
	void** image)
{
	auto quilt_buffer =
		glbin_framebuffer_manager.framebuffer(gstRBQuilt);
	assert(quilt_buffer);

	x = 0;
	y = 0;
	Size2D size = glbin_lg_renderer.GetQuiltSize();
	w = size.w();
	h = size.h();
	if (fp32)
		*image = new float[w * h * chann];
	else
		*image = new unsigned char[w * h * chann];
	quilt_buffer->read(x, y, w, h,
		flvr::AttachmentPoint::Color(0),
		chann == 3 ? GL_RGB : GL_RGBA,
		fp32 ? GL_FLOAT : GL_UNSIGNED_BYTE, *image);
}

std::shared_ptr<flvr::Framebuffer> ViewRenderer::PrepareDataFramebuffer(int nx, int ny)
{
	std::string name;
	flvr::FBRole role;
	switch (m_draw_type)
	{
	case 1:
	default:
		name = gstRBViewData;
		role = flvr::FBRole::RenderColor;
		break;
	case 2:
		name = gstRBViewDataWithDepth;
		role = flvr::FBRole::RenderColorFxDepth;
		break;
	}
	return glbin_framebuffer_manager.framebuffer(
		role, nx, ny, name);
}

std::shared_ptr<flvr::Framebuffer> ViewRenderer::GetDataFramebuffer() const
{
	std::string name;
	switch (m_draw_type)
	{
	case 1:
	default:
		name = gstRBViewData;
		break;
	case 2:
		name = gstRBViewDataWithDepth;
		break;
	}
	return glbin_framebuffer_manager.framebuffer(name);
}

void ViewRenderer::DrawDataFramebuffer()
{
	if (m_enlarge)
		return;

	//bind back the window frame buffer
	BindViewBaseFramebuffer();

	//draw the final buffer to the windows buffer
	auto data_buffer = GetDataFramebuffer();
	assert(data_buffer);
	data_buffer->bind_texture(flvr::AttachmentPoint::Color(0), 0);

	//2d adjustment
	auto img_shader = glbin_shader_manager.shader(gstImgShader,
		flvr::ShaderParams::Img(IMG_SHDR_BLEND_BRIGHT_BACKGROUND_HDR, 0));
	assert(img_shader);
	img_shader->bind();

	img_shader->setLocalParam(0, m_gamma.r(), m_gamma.g(), m_gamma.b(), 1.0);
	img_shader->setLocalParam(1, m_brightness.r(), m_brightness.g(), m_brightness.b(), 1.0);
	img_shader->setLocalParam(2, m_hdr.r(), m_hdr.g(), m_hdr.b(), 0.0);
	//2d adjustment

	DrawViewQuad();

	img_shader->unbind();
	data_buffer->unbind_texture(flvr::AttachmentPoint::Color(0));

}

void ViewRenderer::CalcFogRange()
{
	fluo::Transform mv;
	mv.set(glm::value_ptr(m_mv_mat));

	double minx, maxx, miny, maxy, minz, maxz;
	minx = m_bounds.Min().x();
	maxx = m_bounds.Max().x();
	miny = m_bounds.Min().y();
	maxy = m_bounds.Max().y();
	minz = m_bounds.Min().z();
	maxz = m_bounds.Max().z();

	std::vector<fluo::Point> points;
	points.push_back(fluo::Point(minx, miny, minz));
	points.push_back(fluo::Point(minx, miny, maxz));
	points.push_back(fluo::Point(minx, maxy, minz));
	points.push_back(fluo::Point(minx, maxy, maxz));
	points.push_back(fluo::Point(maxx, miny, minz));
	points.push_back(fluo::Point(maxx, miny, maxz));
	points.push_back(fluo::Point(maxx, maxy, minz));
	points.push_back(fluo::Point(maxx, maxy, maxz));

	fluo::Point p;
	minz = std::numeric_limits<double>::max();
	maxz = -std::numeric_limits<double>::max();
	for (size_t i = 0; i < points.size(); ++i)
	{
		p = mv.transform(points[i]);
		minz = p.z() < minz ? p.z() : minz;
		maxz = p.z() > maxz ? p.z() : maxz;
	}

	minz = fabs(minz);
	maxz = fabs(maxz);
	m_fog_start = minz < maxz ? minz : maxz;
	m_fog_end = maxz > minz ? maxz : minz;
	//if (m_pin_rot_ctr)
	//{
	//	p = -mv.transform(m_pin_ctr);
	//	if (p.z() > m_fog_start && p.z() < m_fog_end)
	//		m_fog_start = p.z();
	//}
}

//draw the volume data only
//draw with depth peeling
//draw mesh
//peel==true -- depth peeling
void ViewRenderer::DrawMesh(int peel)
{
	auto view = view_.lock();
	if (!view)
		return;

	auto mesh_list = view->GetMeshList();
	for (auto& it : mesh_list)
	{
		auto md = it.lock();
		if (!md)
			continue;

		auto base = glbin_renderer_factory.getOrCreate(gstMeshRenderer);
		auto renderer = std::dynamic_pointer_cast<flrd::MeshRenderer>(base);
		if (renderer)
		{
			auto context = std::dynamic_pointer_cast<flrd::MeshRenderContext>(renderer->getContext());
			if (context)
			{
				context->view = view;
				context->data = md;
			}
			renderer->render();
		}
	}
	//int nx, ny;
	//GetRenderSize(nx, ny);
	//GLint vp[4] = { 0, 0, (GLint)nx, (GLint)ny };

	//for (auto& it : m_md_pop_list)
	//{
	//	auto md = it.lock();
	//	if (!md)
	//		continue;
	//	md->SetMatrices(m_mv_mat, m_proj_mat);
	//	md->SetFog(m_use_fog, m_fog_intensity, m_fog_start, m_fog_end);
	//	md->SetFogColor(glbin_settings.m_clear_color_bg ? m_bg_color : fluo::Color(0.0));
	//	md->SetViewport(vp);
	//	md->Draw(peel);
	//}
}

//draw volumes
//peel==true -- depth peeling
void ViewRenderer::DrawVolumes(int peel)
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

void ViewRenderer::DrawBounds()
{
	auto data_buffer = glbin_framebuffer_manager.current();
	assert(data_buffer);
	flvr::FramebufferStateGuard fbg(*data_buffer);
	data_buffer->set_blend_enabled(0, false);
	data_buffer->set_depth_test_enabled(false);
	data_buffer->apply_state();

	auto shader = glbin_shader_manager.shader(gstImgShader,
		flvr::ShaderParams::Img(IMG_SHDR_DRAW_GEOMETRY, 0));
	assert(shader);
	shader->bind();

	shader->setLocalParam(0, 1.0, 1.0, 1.0, 1.0);
	glm::mat4 matrix = m_proj_mat * m_mv_mat;
	shader->setLocalParamMatrix(0, glm::value_ptr(matrix));

	auto va_cube =
		glbin_vertex_array_manager.vertex_array(flvr::VAType::VA_Bound_Cube);
	assert(va_cube);
	va_cube->set_param(m_bounds);
	va_cube->draw();

	shader->unbind();
	//fbg exits
}

void ViewRenderer::DrawAnnots()
{
	int nx, ny;
	GetRenderSize(nx, ny);
	float sx, sy;
	sx = static_cast<float>(2.0 / nx);
	sy = static_cast<float>(2.0 / ny);
	float px, py;

	fluo::Transform mv;
	fluo::Transform p;
	mv.set(glm::value_ptr(m_mv_mat));
	p.set(glm::value_ptr(m_proj_mat));

	fluo::Color text_color = GetTextColor();

	for (auto& it : m_layer_list)
	{
		if (!it)
			continue;
		if (it->IsA() == 4)
		{
			auto ann = std::dynamic_pointer_cast<AnnotData>(it);
			if (!ann)
				continue;
			if (ann->GetDisp())
			{
				fluo::Point pos;
				std::wstring wstr;
				for (int j = 0; j < ann->GetTextNum(); ++j)
				{
					wstr = ann->GetTextText(j);
					pos = ann->GetTextPos(j);
					if (!ann->InsideClippingPlanes(pos))
						continue;
					pos = ann->GetTextTransformedPos(j);
					pos = mv.transform(pos);
					pos = p.transform(pos);
					if (pos.x() >= -1.0 && pos.x() <= 1.0 &&
						pos.y() >= -1.0 && pos.y() <= 1.0)
					{
						if (m_persp && (pos.z() <= 0.0 || pos.z() >= 1.0))
							continue;
						if (!m_persp && (pos.z() >= 0.0 || pos.z() <= -1.0))
							continue;
						px = static_cast<float>(pos.x() * nx / 2.0);
						py = static_cast<float>(pos.y() * ny / 2.0);
						m_text_renderer->render_text(
							wstr, text_color,
							px * sx, py * sy, sx, sy);
					}
				}
			}
		}
	}
}

void ViewRenderer::DrawRulers()
{
	if (m_ruler_list->IsEmpty())
		return;
	double width = glbin_settings.m_line_width;
	auto base = glbin_renderer_factory.getOrCreate(gstRulerRenderer);
	auto renderer = std::dynamic_pointer_cast<flrd::RulerRenderer>(base);
	if (renderer)
	{
		auto context = std::dynamic_pointer_cast<flrd::RulerContext>(renderer->getContext());
		context->line_size = width;
		context->sel_line_size = width * 1.5;
		context->view = glbin_current.render_view.lock();
		renderer->setData(*m_ruler_list);
		renderer->render();
	}
}

//draw highlighted comps
void ViewRenderer::DrawCells()
{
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

void ViewRenderer::DrawTracks()
{
	auto cur_vd = m_cur_vol.lock();
	if (!cur_vd)
		return;
	if (!m_track_group)
		return;

	auto data_buffer = glbin_framebuffer_manager.current();
	assert(data_buffer);
	flvr::FramebufferStateGuard fbg(*data_buffer);
	data_buffer->set_blend_enabled(0, true);
	data_buffer->set_blend_func(0,
		flvr::BlendFactor::One, flvr::BlendFactor::OneMinusSrcAlpha,
		flvr::BlendFactor::One, flvr::BlendFactor::OneMinusSrcAlpha);
	//data_buffer->set_depth_test_enabled(true);
	data_buffer->apply_state();

	double width = glbin_settings.m_line_width;

	auto spc = cur_vd->GetSpacing();
	glm::mat4 matrix = glm::scale(m_mv_mat,
		glm::vec3(spc.x(), spc.y(), spc.z()));
	matrix = m_proj_mat * matrix;

	auto shader =
		glbin_shader_manager.shader(gstImgShader,
			flvr::ShaderParams::Img(IMG_SHDR_DRAW_THICK_LINES, 0));
	assert(shader);
	shader->bind();

	shader->setLocalParamMatrix(0, glm::value_ptr(matrix));
	shader->setLocalParam(0, m_size.w(), m_size.h(), width, 0.0);

	auto va_traces = glbin_vertex_array_manager.vertex_array(flvr::VAType::VA_Traces);
	assert(va_traces);
	if (va_traces->get_dirty())
	{
		std::vector<float> verts;
		unsigned int num = m_track_group->Draw(verts, cur_vd->GetShuffle());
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
	//fbg exits
}

void RenderView::DrawOverlayScatteringMesh()
{
	int nx, ny;
	GetRenderSize(nx, ny);

	//shadow pass
	//bind the fbo
	auto fx_mip_buffer = glbin_framebuffer_manager.framebuffer(
		flvr::FBRole::RenderColorMipmap, nx, ny, gstRBFxMip);
	assert(fx_mip_buffer);
	fx_mip_buffer->set_blend_enabled_all(false);
	glbin_framebuffer_manager.bind(fx_mip_buffer);

	auto data_buffer = GetDataFramebuffer();
	assert(data_buffer);
	data_buffer->bind_texture(flvr::AttachmentPoint::Color(1), 0);

	auto img_shader = glbin_shader_manager.shader(gstImgShader,
		flvr::ShaderParams::Img(IMG_SHDR_TEXTURE_LOOKUP, 0));
	assert(img_shader);
	img_shader->bind();

	DrawViewQuad();

	img_shader->unbind();
	data_buffer->unbind_texture(flvr::AttachmentPoint::Color(1));

	//bind fbo for final composition
	flvr::FramebufferStateGuard fbg(*data_buffer);
	data_buffer->set_blend_enabled(0, true);
	data_buffer->set_blend_func(0,
		flvr::BlendFactor::DstColor, flvr::BlendFactor::Zero,
		flvr::BlendFactor::Zero, flvr::BlendFactor::One);
	data_buffer->set_depth_test_enabled(false);
	data_buffer->set_draw_enabled(flvr::AttachmentPoint::Color(1), false);
	glbin_framebuffer_manager.bind(data_buffer);

	fx_mip_buffer->generate_mipmap(flvr::AttachmentPoint::Color(0));
	fx_mip_buffer->bind_texture(flvr::AttachmentPoint::Color(0), 0);

	//2d adjustment
	img_shader = glbin_shader_manager.shader(gstImgShader,
		flvr::ShaderParams::Img(IMG_SHDR_DEPTH_TO_SCATTERING, 0));
	assert(img_shader);
	img_shader->bind();

	img_shader->setLocalParam(0, 1.0 / nx, 1.0 / ny, 3.5, 7.0);
	img_shader->setLocalParam(1, 2.0, 3.0, 2.0, 2.0);

	DrawViewQuad();

	img_shader->unbind();
	fx_mip_buffer->unbind_texture(flvr::AttachmentPoint::Color(0));
}

void ViewRenderer::DrawOverlayShadowMesh(double darkness)
{
	int nx, ny;
	GetRenderSize(nx, ny);

	//shadow pass
	//bind the fbo
	auto fx_mip_buffer = glbin_framebuffer_manager.framebuffer(
		flvr::FBRole::RenderColorMipmap, nx, ny, gstRBFxMip);
	assert(fx_mip_buffer);
	fx_mip_buffer->set_clear_color({ 1.0f, 1.0f, 1.0f, 1.0f });
	fx_mip_buffer->set_blend_enabled_all(false);
	glbin_framebuffer_manager.bind(fx_mip_buffer);
	fx_mip_buffer->clear_base(true, false);

	auto data_buffer = GetDataFramebuffer();
	assert(data_buffer);
	data_buffer->bind_texture(flvr::AttachmentPoint::Color(1), 0);

	auto img_shader = glbin_shader_manager.shader(gstImgShader,
		flvr::ShaderParams::Img(IMG_SHDR_DEPTH_TO_GRADIENT, 0));
	assert(img_shader);
	img_shader->bind();

	img_shader->setLocalParam(0, 1.0 / nx, 1.0 / ny, 1.0, 0.0);
	img_shader->setLocalParam(1,
		glbin_settings.m_shadow_dir_x,
		glbin_settings.m_shadow_dir_y, 0.0, 0.0);

	DrawViewQuad();

	img_shader->unbind();
	data_buffer->unbind_texture(flvr::AttachmentPoint::Color(1));

	//bind fbo for final composition
	flvr::FramebufferStateGuard fbg(*data_buffer);
	data_buffer->set_blend_enabled(0, true);
	data_buffer->set_blend_func(0,
		flvr::BlendFactor::DstColor, flvr::BlendFactor::Zero,
		flvr::BlendFactor::Zero, flvr::BlendFactor::One);
	data_buffer->set_depth_test_enabled(false);
	glbin_framebuffer_manager.bind(data_buffer);

	//build mipmap
	fx_mip_buffer->generate_mipmap(flvr::AttachmentPoint::Color(0));
	fx_mip_buffer->bind_texture(flvr::AttachmentPoint::Color(0), 0);

	//2d adjustment
	img_shader = glbin_shader_manager.shader(gstImgShader,
		flvr::ShaderParams::Img(IMG_SHDR_GRADIENT_TO_SHADOW, 0));
	assert(img_shader);
	img_shader->bind();

	img_shader->setLocalParam(0, 1.0 / nx, 1.0 / ny, std::max(m_scale_factor, 1.0), 0.0);
	img_shader->setLocalParam(1, std::sqrt(darkness), 4.0, 0.0, 0.0);
	//2d adjustment

	DrawViewQuad();

	img_shader->unbind();
	fx_mip_buffer->unbind_texture(flvr::AttachmentPoint::Color(0));
}

void ViewRenderer::DrawOverlayOutlineMesh()
{
	int nx, ny;
	GetRenderSize(nx, ny);

	//shadow pass
	//bind the fbo
	auto fx_mip_buffer = glbin_framebuffer_manager.framebuffer(
		flvr::FBRole::RenderColorMipmap, nx, ny, gstRBFxMip);
	assert(fx_mip_buffer);
	fx_mip_buffer->set_blend_enabled_all(false);
	glbin_framebuffer_manager.bind(fx_mip_buffer);

	auto data_buffer = GetDataFramebuffer();
	assert(data_buffer);
	data_buffer->bind_texture(flvr::AttachmentPoint::Color(1), 0);

	auto img_shader = glbin_shader_manager.shader(gstImgShader,
		flvr::ShaderParams::Img(IMG_SHDR_TEXTURE_LOOKUP, 0));
	assert(img_shader);
	img_shader->bind();

	DrawViewQuad();

	img_shader->unbind();
	data_buffer->unbind_texture(flvr::AttachmentPoint::Color(1));

	//bind fbo for final composition
	flvr::FramebufferStateGuard fbg(*data_buffer);
	data_buffer->set_blend_enabled(0, true);
	data_buffer->set_blend_func(0,
		flvr::BlendFactor::SrcAlpha, flvr::BlendFactor::OneMinusSrcAlpha,
		flvr::BlendFactor::Zero, flvr::BlendFactor::One);
	data_buffer->set_depth_test_enabled(false);
	data_buffer->set_draw_enabled(flvr::AttachmentPoint::Color(1), false);
	glbin_framebuffer_manager.bind(data_buffer);

	fx_mip_buffer->bind_texture(flvr::AttachmentPoint::Color(0), 0);

	//2d adjustment
	img_shader = glbin_shader_manager.shader(gstImgShader,
		flvr::ShaderParams::Img(IMG_SHDR_DEPTH_TO_OUTLINES, 0));
	assert(img_shader);
	img_shader->bind();

	img_shader->setLocalParam(0, 1.0 / nx, 1.0 / ny, 0.3, 0.5);
	fluo::Color c = GetTextColor();
	img_shader->setLocalParam(1, c.r(), c.g(), c.b(), 1.0);

	DrawViewQuad();

	img_shader->unbind();
	fx_mip_buffer->unbind_texture(flvr::AttachmentPoint::Color(0));
}

//get mesh effects
bool ViewRenderer::CheckMeshShadowExist(double& val)
{
	for (auto& it : m_layer_list)
	{
		if (!it)
			continue;
		if (it->IsA() == 3)
		{
			auto md = std::dynamic_pointer_cast<MeshData>(it);
			if (md && md->GetDisp())
			{
				val = md->GetShadowIntensity();
				return md->GetShadowEnable();
			}
		}
		else if (it->IsA() == 6)
		{
			auto group = std::dynamic_pointer_cast<MeshGroup>(it);
			if (group && group->GetDisp())
			{
				for (int j = 0; j < group->GetMeshNum(); j++)
				{
					auto md = group->GetMeshData(j);
					if (md && md->GetDisp())
					{
						val = md->GetShadowIntensity();
						return md->GetShadowEnable();
					}
				}
			}
		}
	}
	val = 0.0;
	return false;
}

bool ViewRenderer::CheckMeshOutlineExist()
{
	for (auto& it : m_layer_list)
	{
		if (!it)
			continue;
		if (it->IsA() == 3)
		{
			auto md = std::dynamic_pointer_cast<MeshData>(it);
			if (md && md->GetDisp())
			{
				return md->GetOutline();
			}
		}
		else if (it->IsA() == 6)
		{
			auto group = std::dynamic_pointer_cast<MeshGroup>(it);
			if (group && group->GetDisp())
			{
				for (int j = 0; j < group->GetMeshNum(); j++)
				{
					auto md = group->GetMeshData(j);
					if (md && md->GetDisp())
					{
						return md->GetOutline();
					}
				}
			}
		}
	}
	return false;
}

