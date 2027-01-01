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

#ifndef DataTypes_h
#define DataTypes_h

#include <RawData.h>
#include <Size.h>
#include <memory>

namespace flrd
{
	enum class DataBlockType
	{
		Volume,
		Brick
	};

	struct DataBlockId
	{
		BrickId brick_id;
		DataBlockType type = DataBlockType::Brick;

		bool operator==(const DataBlockId&) const = default;
	};

	enum class DataScope : uint8_t
	{
		Level,
		Brick
	};

	struct DataCacheKey
	{
		VolumeId volume_id = 0;
		TimeIndex time = 0;
		CompType comp = CompType::Invalid;
		LevelIndex level = 0;

		DataScope scope = DataScope::Level;
		BrickIndex brick = 0;

		bool operator==(const DataCacheKey&) const = default;
	};

	struct BrickDataView
	{
		std::shared_ptr<const fluo::RawData> owner;

		const void* data = nullptr;

		fluo::Size3D size = {};

		fluo::DataFormat format =
			fluo::DataFormat::Unknown;

		// Byte strides for each voxel axis.
		fluo::Size3D strides;
	};
}

#endif//DataTypes_h