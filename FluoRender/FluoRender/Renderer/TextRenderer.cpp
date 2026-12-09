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

#include <TextRenderer.h>
#include <Global.h>
#include <Tokens.h>
#include <ShaderProgram.h>
#include <Framebuffer.h>
#include <FramebufferStateTracker.h>
#include <FontGlyph.h>
#include <ImgShader.h>
#include <VertexArray.h>
#include <ImageTexture.h>
#include <Color.h>
#include <compatibility.h>

using namespace flrd;
TextRenderer::TextRenderer()
{
}

TextRenderer::~TextRenderer()
{
}

void TextRenderer::render()
{
	if (!context_)
		return;

	std::wstring text = context_->text;
	fluo::Color color = context_->color;
	float x = context_->x;
	float y = context_->y;
	float sx = context_->sx;
	float sy = context_->sy;

	auto cur_buffer = glbin_framebuffer_manager.current();
	assert(cur_buffer);
	flvr::FramebufferStateGuard fbg(*cur_buffer);
	cur_buffer->set_depth_test_enabled(false);
	cur_buffer->set_cull_face_enabled(false);
	cur_buffer->set_blend_enabled_all(true);
	cur_buffer->set_blend_func_all(
		flvr::BlendFactor::SrcAlpha,
		flvr::BlendFactor::OneMinusSrcAlpha,
		flvr::BlendFactor::SrcAlpha,
		flvr::BlendFactor::OneMinusSrcAlpha);
	cur_buffer->apply_state();

	auto shader = glbin_shader_manager.shader(gstImgShader,
		flvr::ShaderParams::Img(IMG_SHDR_DRAW_TEXT, 0));
	assert(shader);
	shader->bind();
	shader->setLocalParam(0, color.r(), color.g(), color.b(), 1.0f);

	auto va_text = glbin_vertex_array_manager.vertex_array(flvr::VAType::VA_Text);
	assert(va_text);
	va_text->draw_begin();
	const wchar_t* p;
	for (p = text.c_str(); *p; p++)
	{
		auto tex_p =
			glbin_font_glyph_manager.glyph(*p);
		if (tex_p)
		{
			tex_p->texture().bind(0);
			float x2 = x + tex_p->left_ * sx;
			float y2 = -y - tex_p->top_ * sy;
			float w = tex_p->width_ * sx;
			float h = tex_p->rows_ * sy;

			float mat[16] = {
				w, 0.0f, 0.0f, 0.0f,
				0.0f, -h, 0.0f, 0.0f,
				0.0f, 0.0f, 1.0f, 0.0f,
				x2, -y2, 0.0f, 1.0f
			};
			shader->setLocalParamMatrix(0, mat);
			va_text->draw_norm_square();

			x += (tex_p->ax_ >> 6) * sx;
			y += (tex_p->ay_ >> 6) * sy;
		}

	}
	va_text->draw_end();

	shader->unbind();
}

float TextRenderer::predict_length()
{
	if (!context_)
		return 0.0f;

	std::wstring text = context_->text;
	float len = 0.0f;

	const wchar_t* p;
	for (p = text.c_str(); *p; p++)
	{
		auto tex_p =
			glbin_font_glyph_manager.glyph(*p);
		if (tex_p)
			len += (tex_p->ax_ >> 6);
	}
	return len;
}

