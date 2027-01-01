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
#ifndef Brick_h
#define Brick_h

#include <Size.h>

namespace flrd
{
	class Brick
	{
	public:
		Brick() = default;

		explicit Brick(const Size3D& size)
			: size_(size)
		{
		}

		Brick(const Size3D& size,
			const Size3D& offset)
			: size_(size),
			offset_(offset)
		{
		}

		virtual ~Brick() = default;

		const Size3D& getSize()   const noexcept { return size_; }
		const Size3D& getOffset() const noexcept { return offset_; }

	protected:
		Size3D size_;   // voxel size
		Size3D offset_; // voxel offset in volume
	};
}
#endif//Brick_h