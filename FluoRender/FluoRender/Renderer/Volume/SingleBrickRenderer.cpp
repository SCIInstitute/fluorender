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
#include <Global.h>
#include <Tokens.h>
#include <VolumeData.h>
#include <DrawSingleBrickTask.h>
#include <VolShaderConfig.h>
#include <ShaderProgram.h>
#include <RendererFactory.h>
#include <SliceGenerator.h>
#include <SliceRenderer.h>

using namespace flrd;

void SingleBrickRenderer::render()
{
	//getting code from VolumeRenderer to draw a single brick
	//generate slices for brick
	auto base_gen = glbin_renderer_factory.getOrCreate(gstSliceGenerator);
	auto generator = std::dynamic_pointer_cast<flrd::SliceGenerator>(base_gen);
	if (!generator)
		return;
	auto context_gen = std::dynamic_pointer_cast<flrd::SliceGenContext>(generator->getContext());
	if (context_gen)
	{
		context_gen->grid = context_->task->getVolumeData()->GetSpatialGrid();
		context_gen->box_index = context_->task->getBrickBoxIndex();
	}
	generator->render();

	//set up shader
	auto task = context_->task;
	if (!task)
		return;
	const auto& config = task->getVolShaderConfig();
	if (!config)
		return;
	const auto& shader = config->shader;
	if (!shader)
		return;

	if (shader_ != shader)
	{
		shader->bind();
		shader_ = shader;

		// Shader changed, so shared uniforms must be reapplied.
		shader_config_.reset();
	}

	if (shader_config_ != config)
	{
		setupSharedUniforms(*config);
		shader_config_ = config;
	}

	setupBrickUniforms(*task);

	//draw slices
	auto base_ren = glbin_renderer_factory.getOrCreate(gstSliceRenderer);
	auto renderer = std::dynamic_pointer_cast<flrd::SliceRenderer>(base_ren);
	if (!renderer)
		return;
	auto context_ren = std::dynamic_pointer_cast<flrd::SliceRenContext>(generator->getContext());
	if (context_ren)
	{
		//context_ren->view = view;
		//context->task = task;
	}
	renderer->render();
}