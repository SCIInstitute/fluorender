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

#ifndef _BASE_RENDERER_H_
#define _BASE_RENDERER_H_
#include <memory>
#include <vector>
#include <string>

namespace flrd
{
	class RenderContext {
	public:
		virtual ~RenderContext() = default;
	};

	class BaseRenderer {
	public:
		virtual ~BaseRenderer() = default;

		virtual void setContext(const std::shared_ptr<RenderContext>& settings) = 0;
		virtual std::shared_ptr<RenderContext> getContext() = 0;
		virtual void render() = 0;
		virtual std::string type() const = 0;
	};

	class BaseQuadRenderer : public BaseRenderer
	{
	public:
		virtual ~BaseQuadRenderer() = default;

	protected:
		void DrawViewQuad();
	};
}

#endif//_BASE_RENDERER_H_