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
#ifndef SpatialGrid_h
#define SpatialGrid_h

#include <SpatialBox.h>
#include <Transform.h>
#include <Ray.h>

namespace fluo
{
	struct SliceParams
	{
		Ray view_ray; //View ray in grid physical coordinates
		double spacing = 1.0;
		double offset = 0.0;
	};
	struct SliceGeometry
	{
		std::vector<float> vertices;
		std::vector<uint32_t> indices;
		std::vector<uint32_t> polygon_sizes;
	};

	class SpatialGrid
	{
	public:
		const Transform& getTransform() const noexcept
		{
			return transform_;
		}

		const std::vector<SpatialBox>& getBoxes() const noexcept
		{
			return boxes_;
		}

		const SliceParams& getSliceParams() const noexcept
		{
			return slice_params_;
		}

		void setSliceGeometry(
			size_t index,
			std::shared_ptr<const SliceGeometry> geometry)
		{
			if (index >= slice_geometry_.size())
				throw std::out_of_range("Invalid slice geometry index");

			slice_geometry_[index] = std::move(geometry);
		}

		std::shared_ptr<const SliceGeometry> getSliceGeometry(
			size_t index) const
		{
			if (index >= slice_geometry_.size())
				return nullptr;

			return slice_geometry_[index];
		}

	private:
		Transform transform_; // Physical to world
		std::vector<SpatialBox> boxes_;
		std::vector<std::shared_ptr<const SliceGeometry>> slice_geometry_;
		SliceParams slice_params_;
	};
}
#endif//SpatialGrid_h