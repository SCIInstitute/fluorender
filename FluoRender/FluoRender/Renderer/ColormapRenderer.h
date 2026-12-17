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

#ifndef ColormapRenderer_h
#define ColormapRenderer_h

#include <BaseRenderer.h>
#include <Color.h>
#include <memory>

class RenderView;
namespace flrd
{
	struct ColormapContext : public RenderContext
	{
		std::weak_ptr<RenderView> view;
	};
	class ColormapRenderer : public BaseRenderer
	{
	public:
		ColormapRenderer() {}
		void setContext(const std::shared_ptr<RenderContext>& settings) override {
			context_ = std::dynamic_pointer_cast<ColormapContext>(settings);
		}
		std::shared_ptr<RenderContext> getContext() override
		{
			return context_;
		}
		void render() override;
		std::string type() const override
		{
			return "ColormapRenderer";
		}

	private:
		std::shared_ptr<ColormapContext> context_;

		//volume color map
		//double m_value_1;
		fluo::Color m_color_1;
		double m_value_2;
		fluo::Color m_color_2;
		double m_value_3;
		fluo::Color m_color_3;
		double m_value_4;
		fluo::Color m_color_4;
		double m_value_5;
		fluo::Color m_color_5;
		double m_value_6;
		fluo::Color m_color_6;
		//double m_value_7;
		fluo::Color m_color_7;

	private:
		void SetColormapColors(int colormap, const fluo::Color& c1, const fluo::Color& c2, double inv);
	};
}
#endif//ColormapRenderer_h