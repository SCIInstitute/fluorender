//  
//  For more information, please see: http://software.sci.utah.edu
//  
//  The MIT License
//  
//  Copyright (c) 2026 Scientific Computing and Imaging Institute,
//  University of Utah.
//  
//  
//  Permission is hereby granted, free of charge, to any person obtaining a
//  copy of this software and associated documentation files (the "Software"),
//  to deal in the Software without restriction, including without limitation
//  the rights to use, copy, modify, merge, publish, distribute, sublicense,
//  and/or sell copies of the Software, and to permit persons to whom the
//  Software is furnished to do so, subject to the following conditions:
//  
//  The above copyright notice and this permission notice shall be included
//  in all copies or substantial portions of the Software.
//  
//  THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS
//  OR IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
//  FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL
//  THE AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
//  LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING
//  FROM, OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER
//  DEALINGS IN THE SOFTWARE.
//  

#ifndef DataBrick_h
#define DataBrick_h

#include <Brick.h>
#include <cstdint>
#include <functional>

namespace flrd
{
	enum class CompType : int
	{
		Invalid,
		Data,
		Gradient,
		GradientMagnitude,
		Mask,
		Label
	};

	using VolumeId = uint32_t;
	using TimeIndex = uint32_t;
	using LevelIndex = uint32_t;
	using BrickIndex = uint32_t;

	struct BrickId
	{
		VolumeId volume_id = 0;
		TimeIndex time = 0;
		CompType comp = CompType::Invalid;
		LevelIndex level = 0;
		BrickIndex brick = 0;

		bool operator==(const BrickId&) const = default;
	};

	struct BrickIdHash
	{
		size_t operator()(const BrickId& id) const noexcept
		{
			size_t seed = 0;

			auto combine = [&seed](size_t value)
				{
					seed ^= value +
						static_cast<size_t>(0x9e3779b97f4a7c15ULL)
						+ (seed << 6) + (seed >> 2);
				};

			combine(std::hash<VolumeId>{}(id.volume_id));
			combine(std::hash<TimeIndex>{}(id.time));
			combine(std::hash<int>{}(
				static_cast<int>(id.comp)));
			combine(std::hash<LevelIndex>{}(id.level));
			combine(std::hash<BrickIndex>{}(id.brick));

			return seed;
		}
	};

	class DataBrick : public Brick
	{
	public:
		DataBrick(
			const BrickId& id,
			const Size3D& size)
			: Brick(size),
			id_(id)
		{
		}

		DataBrick(
			const BrickId& id,
			const Size3D& size,
			const Size3D& offset)
			: Brick(size, offset),
			id_(id)
		{
		}

		const BrickId& getId() const noexcept
		{
			return id_;
		}

	private:
		BrickId id_;
	};

} // namespace flrd

#endif // Volume_Brick_h
