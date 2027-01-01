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

#include <memory>
#include <unordered_map>

namespace flvr
{
	class DataBrick;
	class BrickTexture;
	struct TextureDesc;
	enum class CompType : int;

	struct BrickTextureKey
	{
		flrd::BrickId brick;
		CompType comp = CompType::Invalid;

		bool operator==(const BrickTextureKey&) const = default;
	};

	struct BrickTextureKeyHash
	{
		size_t operator()(
			const BrickTextureKey& key) const noexcept
		{
			size_t seed =
				flrd::BrickIdHash{}(key.brick);

			size_t value =
				std::hash<int>{}(
					static_cast<int>(key.comp));

			seed ^= value +
				static_cast<size_t>(0x9e3779b97f4a7c15ULL)
				+ (seed << 6) + (seed >> 2);

			return seed;
		}
	};

	class BrickTextureManager
	{
	public:
		using TexturePtr = std::shared_ptr<BrickTexture>;

		static BrickTextureManager& instance();

		TexturePtr find(
			const BrickTextureKey& key);

		void insert(
			const BrickTextureKey& key,
			TexturePtr texture);

		void release(
			const BrickTextureKey& key);

		void release_volume(
			flrd::VolumeId volume_id);

		void clear();

		size_t size() const noexcept
		{
			return textures_.size();
		}

	private:
		BrickTextureManager() = default;

		std::unordered_map<
			BrickTextureKey,
			TexturePtr,
			BrickTextureKeyHash> textures_;
	};
}

#endif// BrickTextureManager_h