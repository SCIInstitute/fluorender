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

#include <ViewGridRenderer.h>
#include <Global.h>
#include <Tokens.h>
#include <RenderView.h>
#include <ShaderProgram.h>
#include <ImgShader.h>
#include <Color.h>
#include <VertexArray.h>

using namespace flrd;

void ViewGridRenderer::render()
{
	auto view = context_->view.lock();
	if (!view)
		return;

	auto shader = glbin_shader_manager.shader(gstImgShader,
		flvr::ShaderParams::Img(IMG_SHDR_DRAW_GEOMETRY, 0));
	assert(shader);
	shader->bind();

	fluo::Color text_color = view->GetTextColor();
	shader->setLocalParam(0, text_color.r(), text_color.g(), text_color.b(), 1.0);
	glm::mat4 matrix = view->GetProjection() * view->GetModelView();
	shader->setLocalParamMatrix(0, glm::value_ptr(matrix));

	auto va_grid =
		glbin_vertex_array_manager.vertex_array(flvr::VAType::VA_Grid);
	assert(va_grid);
	//set parameters
	std::vector<std::pair<unsigned int, double>> params;
	params.push_back(std::pair<unsigned int, double>(0, 5.0));
	params.push_back(std::pair<unsigned int, double>(1, view->GetCenterEyeDist()));
	va_grid->set_param(params);
	va_grid->draw();

	shader->unbind();
}