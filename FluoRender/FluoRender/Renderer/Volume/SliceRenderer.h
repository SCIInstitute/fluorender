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

#ifndef SliceRenderer_h
#define SliceRenderer_h

#include <BaseRenderer.h>
#include <SpatialGrid.h>
#include <memory>
#include <vector>

namespace flrd
{
	enum class SliceRenderMode : int
	{
		None = 0,
		Filled,
		Wireframe
	};
	struct SliceRenContext : public RenderContext
	{
		SliceRenderMode mode = SliceRenderMode::Filled;
		std::shared_ptr<const fluo::SliceGeometry> slice_geometry;
	};

	class SliceRenderer : public BaseRenderer
	{
	public:
		SliceRenderer() {}
		void setContext(const std::shared_ptr<RenderContext>& settings) override {
			context_ = std::dynamic_pointer_cast<SliceRenContext>(settings);
		}
		std::shared_ptr<RenderContext> getContext() override
		{
			return context_;
		}
		void render() override;
		std::string type() const override
		{
			return "SliceRenderer";
		}

	private:
		std::shared_ptr<SliceRenContext> context_;

	private:
		void draw_polygons(const std::vector<float>& vertex,
			const std::vector<uint32_t>& index);
		void draw_polygons_wireframe(const std::vector<float>& vertex,
			const std::vector<uint32_t>& index,
			const std::vector<uint32_t>& size);
	};

} // namespace flrd

#endif// SliceRenderer_h