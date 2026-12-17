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

#include <InfoRenderer.h>
#include <Global.h>
#include <Tokens.h>
#include <RenderView.h>
#include <FontGlyph.h>
#include <MainSettings.h>
#include <VolumeSelector.h>
#include <RendererFactory.h>
#include <TextRenderer.h>
#include <VolumePoint.h>
#include <VolumeData.h>
#include <MovieMaker.h>

using namespace flrd;

void InfoRenderer::render()
{
	auto view = context_->view.lock();
	if (!view)
		return;
	auto base = glbin_renderer_factory.getOrCreate(gstTextRenderer);
	auto text_renderer = std::dynamic_pointer_cast<TextRenderer>(base);
	if (!text_renderer)
		return;
	auto text_context = std::dynamic_pointer_cast<TextRenderContext>(text_renderer->getContext());
	if (!text_context)
		return;

	bool interactive = view->GetInteractive();
	auto rsize = view->GetRenderSize();
	int nx = rsize.w();
	int ny = rsize.h();
	float sx, sy;
	sx = static_cast<float>(2.0 / nx);
	sy = static_cast<float>(2.0 / ny);
	float px, py;
	float gapw = static_cast<float>(glbin_font_glyph_manager.get_size());
	float gaph = gapw * 2.0f;

	double fps = view->GetFps();
	fluo::Color text_color = view->GetTextColor();
	std::wstring str;
	std::wostringstream tos;

	tos << L"FPS: " << std::fixed << std::setprecision(2) << fps;
	if (glbin_settings.m_mem_swap)
	{
		tos << L", Interact: " << (interactive ? L"Yes" : L"No")
			<< L", Bricks: " << view->GetFinishedBrickNum()
			<< L", Quota: " << 0//flvr::TextureRenderer::get_quota_bricks()
			<< L", Update Time: " << 0;//flvr::TextureRenderer::get_cor_up_time();
	}
	if (glbin_vol_selector.GetBrushUsePres())
		tos << L", Pressure: " << std::fixed << std::setprecision(2) << glbin_vol_selector.GetPressure();

	str = tos.str();
	px = static_cast<float>(gapw - nx / 2.0);
	py = static_cast<float>(ny / 2.0 - gaph / 2.0);
	text_context->text = str;
	text_context->color = text_color;
	text_context->x = px * sx;
	text_context->y = py * sy;
	text_context->sx = sx;
	text_context->sy = sy;
	text_renderer->render();

	tos.str(L"");
	tos.clear();

	auto cur_vd = view->GetCurrentVolume();
	int draw_info = view->GetDrawInfo();

	if ((draw_info & INFO_T) &&
		(draw_info & INFO_X) &&
		(draw_info & INFO_Y) &&
		(draw_info & INFO_Z))
	{
		fluo::Point p;
		glbin_volume_point.SetVolumeData(cur_vd);
		int mx = view->GetMouseClientX();
		int my = view->GetMouseClientY();
		if ((glbin_volume_point.GetPointVolumeBoxOnePoint(mx, my, p) > 0.0) ||
			glbin_volume_point.GetPointPlane(mx, my, 0, p) > 0.0)
		{
			tos << L"T: " << view->GetSeqCurrentFrame()
				<< L", X: " << std::fixed << std::setprecision(2) << p.x()
				<< L", Y: " << std::fixed << std::setprecision(2) << p.y()
				<< L", Z: " << std::fixed << std::setprecision(2) << p.z();
			str = tos.str();
			px = static_cast<float>(gapw - nx / 2.0);
			py = static_cast<float>(ny / 2.0 - gaph);
			text_context->text = str;
			text_context->x = px * sx;
			text_context->y = py * sy;
			text_renderer->render();
		}
	}
	else if (draw_info & INFO_Z)
	{
		if (cur_vd)
		{
			auto clips = cur_vd->GetClippingBox();
			double val = clips.GetClipWorld(fluo::ClipPlane::ZNeg);
			tos << L"Z: " << std::fixed << std::setprecision(2) << val << L"\u03BCm";
			str = tos.str();
			if (view->GetDrawCropFrame())
			{
				px = static_cast<float>(0.01 * glbin_moviemaker.GetCropW() + glbin_moviemaker.GetCropX() - nx / 2.0);
				py = static_cast<float>(0.04 * glbin_moviemaker.GetCropH() + glbin_moviemaker.GetCropY() - ny / 2.0);
			}
			else
			{
				px = static_cast<float>(0.01 * nx - nx / 2.0);
				py = static_cast<float>(0.04 * ny - ny / 2.0);
			}
			text_context->text = str;
			text_context->x = px * sx;
			text_context->y = py * sy;
			text_renderer->render();
		}
	}

	if (glbin_settings.m_test_wiref)
	{
		/*if (m_channel_mix_mode == ChannelMixMode::Depth && m_mvr)
		{
			str = L"SLICES: " + std::to_wstring(m_mvr->get_slice_num());
			px = static_cast<float>(gapw - nx / 2.0);
			py = static_cast<float>(ny / 2.0 - gaph * 1.5);
			text_context->text = str;
			text_context->x = px * sx;
			text_context->y = py * sy;
			text_renderer->render();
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
					text_context->text = str;
					text_context->x = px * sx;
					text_context->y = py * sy;
					text_renderer->render();
				}
			}
		}*/
	}
}