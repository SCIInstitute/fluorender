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

#ifndef RenderTask_h
#define RenderTask_h

#include <memory>

namespace flvr
{
	enum class RenderTaskType : int
	{
		None = 0,

		BeginScope,
		EndScope,

		DrawSBox,
		DrawSBoxShading,
		DrawSBoxes,
		DrawSBoxesShading,

		DrawFramebuffer,
		ConfigFramebuffer,
	};

	class RenderTask
	{
	public:
		RenderTask(RenderTaskType t) : type(t) {}
		virtual ~RenderTask() = default;

		virtual void execute() = 0;

		RenderTaskType getType() const { return type; }

		bool IsRenderWork()
		{
			switch (type)
			{
			case RenderTaskType::DrawSBox:
			case RenderTaskType::DrawSBoxShading:
			case RenderTaskType::DrawSBoxes:
			case RenderTaskType::DrawSBoxesShading:
				return true;

			default:
				return false;
			}
		}

		bool IsScopeBegin() const
		{
			return type == RenderTaskType::BeginScope;
		}

		bool IsScopeEnd() const
		{
			return type == RenderTaskType::EndScope;
		}

		bool IsFramebufferTask() const
		{
			return type == RenderTaskType::DrawFramebuffer ||
				type == RenderTaskType::ConfigFramebuffer;
		}

	protected:
		RenderTaskType type;
	};
}
#endif//RenderTask_h