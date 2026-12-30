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

#ifndef SBoxRenderer_h
#define SBoxRenderer_h

#include <BaseRenderer.h>
#include <memory>

class RenderView;
namespace flvr
{
	class DrawSBoxTask;
	class ShaderProgram;
	class VolShaderConfig;
}
namespace flrd
{
	struct SBoxContext : public RenderContext
	{
		std::weak_ptr<RenderView> view;
		flvr::DrawSBoxTask* task;
	};

	class SBoxRenderer : public BaseRenderer
	{
	public:
		SBoxRenderer() {}
		void setContext(const std::shared_ptr<RenderContext>& settings) override {
			context_ = std::dynamic_pointer_cast<SBoxContext>(settings);
		}
		std::shared_ptr<RenderContext> getContext() override
		{
			return context_;
		}
		void render() override;
		std::string type() const override
		{
			return "SBoxRenderer";
		}

	private:
		std::shared_ptr<SBoxContext> context_;
		std::shared_ptr<flvr::ShaderProgram> shader_;
		std::shared_ptr<const flvr::VolShaderConfig> shader_config_;

	private:
		void setupShader();
		void setupSharedUniforms(const flvr::VolShaderConfig& config);
		void setupBrickUniforms(const flvr::DrawSBoxTask& task);
	};
}
#endif//SBoxRenderer_h