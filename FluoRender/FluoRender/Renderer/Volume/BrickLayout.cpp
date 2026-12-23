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

#include <BrickLayout.h>

#include <algorithm>
#include <stdexcept>

namespace flvr
{
	Size3D BrickLayout::getGridSize() const
	{
		if (!core_size_.x() || !core_size_.y() || !core_size_.z())
			return {};

		return {
			volume_size_.x() / core_size_.x() +
				(volume_size_.x() % core_size_.x() != 0),

			volume_size_.y() / core_size_.y() +
				(volume_size_.y() % core_size_.y() != 0),

			volume_size_.z() / core_size_.z() +
				(volume_size_.z() % core_size_.z() != 0)
		};
	}

	Size3D BrickLayout::getGridIndex(
		const Size3D& core_offset) const
	{
		if (!core_size_.x() || !core_size_.y() || !core_size_.z())
			throw std::logic_error("Invalid brick core size");

		if (core_offset.x() >= volume_size_.x() ||
			core_offset.y() >= volume_size_.y() ||
			core_offset.z() >= volume_size_.z())
			throw std::out_of_range("Brick core offset outside volume");

		if (core_offset.x() % core_size_.x() ||
			core_offset.y() % core_size_.y() ||
			core_offset.z() % core_size_.z())
			throw std::invalid_argument("Unaligned brick core offset");

		return {
			core_offset.x() / core_size_.x(),
			core_offset.y() / core_size_.y(),
			core_offset.z() / core_size_.z()
		};
	}

	size_t BrickLayout::getSerialIndex(
		const Size3D& grid_index) const
	{
		const auto grid = getGridSize();

		if (grid_index.x() >= grid.x() ||
			grid_index.y() >= grid.y() ||
			grid_index.z() >= grid.z())
			throw std::out_of_range("Invalid brick grid index");

		return grid_index.x() +
			grid.x() * (grid_index.y() +
				grid.y() * grid_index.z());
	}

	Size3D BrickLayout::getBrickOffset(
		const Size3D& grid_index) const
	{
		const auto grid = getGridSize();

		if (grid_index.x() >= grid.x() ||
			grid_index.y() >= grid.y() ||
			grid_index.z() >= grid.z())
			throw std::out_of_range("Invalid brick grid index");

		const Size3D core_offset{
			grid_index.x() * core_size_.x(),
			grid_index.y() * core_size_.y(),
			grid_index.z() * core_size_.z()
		};

		return {
			core_offset.x() - std::min(core_offset.x(), overlap_.lower.x()),
			core_offset.y() - std::min(core_offset.y(), overlap_.lower.y()),
			core_offset.z() - std::min(core_offset.z(), overlap_.lower.z())
		};
	}

	Size3D BrickLayout::getBrickSize(
		const Size3D& grid_index) const
	{
		const auto offset = getBrickOffset(grid_index);

		const Size3D core_offset{
			grid_index.x() * core_size_.x(),
			grid_index.y() * core_size_.y(),
			grid_index.z() * core_size_.z()
		};

		const Size3D core_end{
			std::min(volume_size_.x(),
					 core_offset.x() + core_size_.x()),

			std::min(volume_size_.y(),
					 core_offset.y() + core_size_.y()),

			std::min(volume_size_.z(),
					 core_offset.z() + core_size_.z())
		};

		const Size3D stored_end{
			core_end.x() + std::min(
				overlap_.upper.x(),
				volume_size_.x() - core_end.x()),

			core_end.y() + std::min(
				overlap_.upper.y(),
				volume_size_.y() - core_end.y()),

			core_end.z() + std::min(
				overlap_.upper.z(),
				volume_size_.z() - core_end.z())
		};

		return {
			stored_end.x() - offset.x(),
			stored_end.y() - offset.y(),
			stored_end.z() - offset.z()
		};
	}
}