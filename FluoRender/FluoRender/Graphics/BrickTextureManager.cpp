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

#include <BrickTextureManager.h>

namespace flvr
{
	BrickTextureManager& BrickTextureManager::instance()
	{
		static BrickTextureManager manager;
		return manager;
	}

	BrickTextureManager::TexturePtr
		BrickTextureManager::find(const flrd::BrickId& id)
	{
		auto it = textures_.find(id);

		if (it == textures_.end())
			return nullptr;

		return it->second;
	}

	void BrickTextureManager::insert(
		const flrd::BrickId& id,
		TexturePtr texture)
	{
		if (!texture)
			return;

		// Ensure the texture matches the cache key.
		if (!(texture->brickId() == id))
			return;

		textures_.insert_or_assign(id, std::move(texture));
	}

	void BrickTextureManager::release(
		const flrd::BrickId& id)
	{
		textures_.erase(id);
	}

	void BrickTextureManager::release_volume(
		flrd::VolumeId volume_id)
	{
		for (auto it = textures_.begin();
			it != textures_.end();)
		{
			if (it->first.volume_id == volume_id)
				it = textures_.erase(it);
			else
				++it;
		}
	}

	void BrickTextureManager::clear()
	{
		textures_.clear();
	}

} // namespace flvr