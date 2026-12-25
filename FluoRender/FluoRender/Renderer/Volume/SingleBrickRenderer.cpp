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

#include <SingleBrickRenderer.h>
#include <RenderView.h>
#include <DrawSingleBrickTask.h>

using namespace flrd;

void SingleBrickRenderer::render()
{
	auto task = context_->task;
	if (!task || !task->shader_config)
		return;

	const auto& config = task->shader_config;
	const auto& shader = config->shader;

	if (!shader)
		return;

	if (current_shader_ != shader)
	{
		shader->bind();
		current_shader_ = shader;

		// Shader changed, so shared uniforms must be reapplied.
		current_config_.reset();
	}

	if (current_config_ != config)
	{
		setupSharedUniforms(*config);
		current_config_ = config;
	}

	setupBrickUniforms(*task);

	// Draw the brick.
	drawBrick(*task);
}