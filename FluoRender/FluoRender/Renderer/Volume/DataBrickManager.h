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

#ifndef DataBrickManager_h
#define DataBrickManager_h

#include <RawData.h>
#include <memory>
#include <unordered_map>

namespace flrd
{
	class DataBrickManager
	{
	public:
		using DataPtr = std::shared_ptr<fluo::RawData>;

		static DataBrickManager& instance();

		DataPtr find(const DataCacheKey& key);

		void insert(
			const DataCacheKey& key,
			DataPtr data);

		void release(const DataCacheKey& key);

		void release_volume(VolumeId volume_id);

		void clear();

		size_t size() const noexcept;

	private:
		DataBrickManager() = default;

		std::unordered_map<
			DataCacheKey,
			DataPtr,
			DataCacheKeyHash> data_;
	};
}

#endif//DataBrickManager_h