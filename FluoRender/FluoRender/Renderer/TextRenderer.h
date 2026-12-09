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

#ifndef _TEXTRENDERER_H_
#define _TEXTRENDERER_H_

#include <BaseRenderer.h>
#include <string>
#include <map>
#include <memory>

namespace fluo
{
	class Color;
}

namespace flrd
{
	struct TextRenderContext : public RenderContext
	{
		std::wstring text;
		fluo::Color color;
		float x = 0.0f;
		float y = 0.0f;
		float sx = 1.0f;
		float sy = 1.0f;
	};

	class TextRenderer : public BaseRenderer
	{
	public:
		TextRenderer();
		~TextRenderer();

		void setContext(const std::shared_ptr<RenderContext>& context) override
		{
			context_ = std::dynamic_pointer_cast<TextRenderContext>(context);
		}

		std::shared_ptr<RenderContext> getContext() override
		{
			return context_;
		}

		void render() override;

		float predict_length();

		std::string type() const override
		{
			return "TextRenderer";
		}

	private:
		std::shared_ptr<TextRenderContext> context_;
		
	};

} // namespace flrd

#endif // _TEXTRENDERER_H_