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

#include <CropFrameRenderer.h>
#include <Global.h>
#include <Tokens.h>
#include <RenderView.h>
#include <VertexArray.h>
#include <ShaderProgram.h>
#include <ImgShader.h>
#include <MovieMaker.h>

using namespace flrd;

void CropFrameRenderer::render()
{
	auto view = context_->view.lock();
	if (!view)
		return;

	auto va_frame =
		glbin_vertex_array_manager.vertex_array(flvr::VAType::VA_Crop_Frame);
	assert(va_frame);

	auto rsize = view->GetRenderSize();
	int nx = rsize.w();
	int ny = rsize.h();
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
}