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

#ifndef BrickTextureLoader_h
#define BrickTextureLoader_h

#include <DataBrick.h>
#include <BrickTexture.h>
#include <memory>

namespace flvr
{
	class BrickTextureManager;
	class BrickTextureSource
	{
	public:
		virtual ~BrickTextureSource() = default;

		// Obtain the texture description for a brick component.
		virtual bool get_desc(
			const flrd::BrickId& id,
			TextureDesc& desc) = 0;

		// Upload voxel data to an already-created GPU texture.
		virtual bool upload(
			const flrd::BrickId& id,
			BrickTexture& texture) = 0;
	};

	class BrickTextureLoader
	{
	public:
		BrickTextureLoader(
			BrickTextureManager& manager,
			BrickTextureSource& source);

		std::shared_ptr<BrickTexture> load(
			const flrd::BrickId& id);

		std::shared_ptr<BrickTexture> load_and_bind(
			const flrd::BrickId& id,
			int texture_unit);

	private:
		std::shared_ptr<BrickTexture> create_texture(
			const flrd::BrickId& id);

	private:
		BrickTextureManager& manager_;
		BrickTextureSource& source_;
	};
}
#endif