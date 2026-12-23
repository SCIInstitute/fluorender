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
#ifndef BrickLayout_h
#define BrickLayout_h

#include <DataBrick.h>
#include <memory>

namespace flvr
{
	struct BrickOverlap
	{
		Size3D lower{ 1, 1, 1 };
		Size3D upper{ 1, 1, 1 };
	};

	class BrickLayout
	{
	public:
		BrickLayout() = default;

		BrickLayout(
			const Size3D& volume_size,
			const Size3D& core_size,
			const BrickOverlap& overlap = {})
			: volume_size_(volume_size),
			core_size_(core_size),
			overlap_(overlap)
		{
		}

		const Size3D& getVolumeSize() const noexcept
		{
			return volume_size_;
		}

		const Size3D& getCoreSize() const noexcept
		{
			return core_size_;
		}

		const BrickOverlap& getOverlap() const noexcept
		{
			return overlap_;
		}

		Size3D getGridSize() const;

		Size3D getGridIndex(const Size3D& core_offset) const;

		size_t getSerialIndex(const Size3D& grid_index) const;

		Size3D getBrickOffset(
			const Size3D& grid_index) const;

		Size3D getBrickSize(
			const Size3D& grid_index) const;

	private:
		Size3D volume_size_{};
		Size3D core_size_{};
		BrickOverlap overlap_{};
	};

}
#endif//BrickLayout_h