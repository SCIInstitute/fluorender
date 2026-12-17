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

#include <BrushStrokeRenderer.h>
#include <Global.h>
#include <Tokens.h>
#include <RenderView.h>
#include <VolumeSelector.h>
#include <Framebuffer.h>
#include <ShaderProgram.h>
#include <ImgShader.h>

using namespace flrd;

void BrushStrokeRenderer::render()
{
	auto view = context_->view.lock();
	if (!view)
		return;

	auto rsize = view->GetRenderSize();
	int nx = rsize.w();
	int ny = rsize.h();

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
	if (view->GetClearPaint())
	{
		paint_buffer->clear_base(true, false);
		//DBGPRINT(L"Paint cleared\n");
		view->SetClearPaint(false);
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
	int mx = view->GetMouseX();
	int my = view->GetMouseY();
	int pmx = view->GetPreviousMouseX();
	int pmy = view->GetPreviousMouseY();
	double px = double(mx - pmx);
	double py = double(my - pmy);
	double dist = sqrt(px * px + py * py);
	double step = radius1 * pressure * bspc;
	int repeat = static_cast<int>(std::round(dist / step));
	double spx = (double)pmx;
	double spy = (double)pmy;
	if (repeat > 0)
	{
		px /= repeat;
		py /= repeat;
	}

	double l = view->GetOrthoLeft();
	double r = view->GetOrthoRight();
	double t = view->GetOrthoTop();
	double b = view->GetOrthoBottom();
	//set the width and height
	if (bs_data)
		paint_shader->setLocalParam(1, r - l, t - b, 0.0f, 0.0f);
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
			cx = x * (r - l) / nx;
			cy = (ny - y) * (t - b) / ny;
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