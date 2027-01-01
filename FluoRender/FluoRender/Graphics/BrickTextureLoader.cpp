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

#include <BrickTextureLoader.h>
#include <BrickTextureManager.h>

namespace flvr
{
	BrickTextureLoader::BrickTextureLoader(
		BrickTextureManager& manager,
		BrickTextureSource& source)
		: manager_(manager),
		source_(source)
	{
	}

	std::shared_ptr<BrickTexture>
		BrickTextureLoader::load(const flrd::BrickId& id)
	{
		// First try the GPU texture cache.
		if (auto texture = manager_.find(id))
			return texture;

		// Cache miss: create and upload a new texture.
		auto texture = create_texture(id);

		if (!texture)
			return nullptr;

		manager_.insert(id, texture);

		return texture;
	}

	std::shared_ptr<BrickTexture>
		BrickTextureLoader::load_and_bind(
			const flrd::BrickId& id,
			int texture_unit)
	{
		auto texture = load(id);

		if (!texture)
			return nullptr;

		if (!texture->bind(texture_unit))
			return nullptr;

		return texture;
	}

	std::shared_ptr<BrickTexture>
		BrickTextureLoader::create_texture(
			const flrd::BrickId& id)
	{
		TextureDesc desc;

		// Ask the source for texture dimensions and format.
		if (!source_.get_desc(id, desc))
			return nullptr;

		if (!desc.size.valid())
			return nullptr;

		// Brick textures must be 3D.
		if (desc.spec.type != TextureType::Tex3D)
			return nullptr;

		auto texture = std::make_shared<BrickTexture>(
			desc, id);

		if (!texture->create())
			return nullptr;

		// Upload the requested brick component.
		if (!source_.upload(id, *texture))
			return nullptr;

		return texture;
	}
}