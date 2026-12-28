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
#ifndef SpatialBox_h
#define SpatialBox_h

#include <Vector.h>
#include <Point.h>
#include <BBox.h>
#include <Ray.h>

namespace fluo
{
	class SpatialBox
	{
	public:
		SpatialBox() = default;

		SpatialBox(const Point& center,
			const Vector& size)
			: center_(center),
			size_(size)
		{
			compute_edge_rays(asBBox());
		}

		const Point& getCenter() const noexcept
		{
			return center_;
		}

		const Vector& getSize() const noexcept
		{
			return size_;
		}

		inline BBox asBBox() const
		{
			auto half = size_ / 2.0;
			return BBox(center_ - half,
				center_ + half);
		}

		const fluo::Ray& getEdge(size_t i) const
		{
			return edge_[i];
		}

		const fluo::Ray& getTexEdge(size_t i) const
		{
			return tex_edge_[i];
		}

	private:
		Point center_;
		Vector size_;
		//! bbox edges
		fluo::Ray edge_[12];
		//! tbox edges
		fluo::Ray tex_edge_[12];

	private:
		/* The cube is numbered in the following way

		Corners:

			 2________6        y
			/|        |        |
		   / |       /|        |
		  /  |      / |        |
		 /   0_____/__4        |
		3---------7   /        |_________ x
		|  /      |  /         /
		| /       | /         /
		|/        |/         /
		1_________5         /
		z

		Edges:

			  ,____1___,        y
			 /|        |        |
			/ 0       /|        |
		   9  |     10 2        |
		  /   |__3__/__|        |
		 /_____5___/   /        |_________ x
		|  /      | 11         /
		4 8       6 /         /
		|/        |/         /
		|____7____/         /
		z
		 */

		inline void compute_edge_rays(const fluo::BBox& bbox)
		{
			// set up vertices
			fluo::Point corner[8];
			corner[0] = bbox.Min();
			corner[1] = fluo::Point(bbox.Min().x(), bbox.Min().y(), bbox.Max().z());
			corner[2] = fluo::Point(bbox.Min().x(), bbox.Max().y(), bbox.Min().z());
			corner[3] = fluo::Point(bbox.Min().x(), bbox.Max().y(), bbox.Max().z());
			corner[4] = fluo::Point(bbox.Max().x(), bbox.Min().y(), bbox.Min().z());
			corner[5] = fluo::Point(bbox.Max().x(), bbox.Min().y(), bbox.Max().z());
			corner[6] = fluo::Point(bbox.Max().x(), bbox.Max().y(), bbox.Min().z());
			corner[7] = bbox.Max();

			// set up edges
			edge_[0] = fluo::Ray(corner[0], corner[2] - corner[0]);
			edge_[1] = fluo::Ray(corner[2], corner[6] - corner[2]);
			edge_[2] = fluo::Ray(corner[4], corner[6] - corner[4]);
			edge_[3] = fluo::Ray(corner[0], corner[4] - corner[0]);
			edge_[4] = fluo::Ray(corner[1], corner[3] - corner[1]);
			edge_[5] = fluo::Ray(corner[3], corner[7] - corner[3]);
			edge_[6] = fluo::Ray(corner[5], corner[7] - corner[5]);
			edge_[7] = fluo::Ray(corner[1], corner[5] - corner[1]);
			edge_[8] = fluo::Ray(corner[0], corner[1] - corner[0]);
			edge_[9] = fluo::Ray(corner[2], corner[3] - corner[2]);
			edge_[10] = fluo::Ray(corner[6], corner[7] - corner[6]);
			edge_[11] = fluo::Ray(corner[4], corner[5] - corner[4]);
		}

	};
}
#endif//SpatialBox_h