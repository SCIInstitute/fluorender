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

#ifndef BrickTextureManager_h
#define BrickTextureManager_h

#include <BrickTexture.h>
#include <DataBrick.h>
#include <memory>
#include <unordered_map>

namespace flvr
{
	class BrickTextureManager
	{
	public:
		using TexturePtr = std::shared_ptr<BrickTexture>;

		static BrickTextureManager& instance();

		TexturePtr find(const flrd::BrickId& id);

		void insert(
			const flrd::BrickId& id,
			TexturePtr texture);

		void release(const flrd::BrickId& id);

		void release_volume(flrd::VolumeId volume_id);

		void clear();

		size_t size() const noexcept
		{
			return textures_.size();
		}

	private:
		BrickTextureManager() = default;

		std::unordered_map<
			flrd::BrickId,
			TexturePtr,
			flrd::BrickIdHash> textures_;
	};
}

#endif// BrickTextureManager_h