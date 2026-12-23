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

#include <VolumeLevel.h>

#include <algorithm>
#include <stdexcept>

#include <VolumeLevel.h>

namespace flvr
{
	VolumeLevel::VolumeLevel(const BrickLayout& layout)
		: layout_(layout)
	{
		createBricks();
	}

	void VolumeLevel::createBricks()
	{
		bricks_.clear();

		const auto grid = layout_.getGridSize();

		const size_t count =
			grid.x * grid.y * grid.z;

		bricks_.reserve(count);

		for (size_t z = 0; z < grid.z; ++z)
		{
			for (size_t y = 0; y < grid.y; ++y)
			{
				for (size_t x = 0; x < grid.x; ++x)
				{
					const Size3D index{ x, y, z };

					const auto offset =
						layout_.getBrickOffset(index);

					const auto size =
						layout_.getBrickSize(index);

					bricks_.push_back(
						std::make_unique<DataBrick>(
							size, offset));
				}
			}
		}
	}

	DataBrick* VolumeLevel::getBrick(
		size_t serial_index) const noexcept
	{
		if (serial_index >= bricks_.size())
			return nullptr;

		return bricks_[serial_index].get();
	}
}