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

#include <SliceGenerator.h>
#include <Global.h>
#include <MainSettings.h>

using namespace flrd;

void SliceGenerator::render()
{
	if (!context_ || !context_->grid)
		return;

	auto& grid = *context_->grid;
	const auto& boxes = grid.getBoxes();
	const size_t index = context_->box_index;

	if (index >= boxes.size())
		return;

	const auto& box = boxes[index];
	const auto& params = grid.getSliceParams();

	auto geometry = std::make_shared<fluo::SliceGeometry>();

	compute_polygons(
		box,
		params.view_ray,
		params.spacing,
		geometry->vertices,
		geometry->indices,
		geometry->polygon_sizes,
		true
	);

	grid.setSliceGeometry(index, std::move(geometry));
}

// compute polygon of edge plane intersections
void SliceGenerator::compute_polygons(
	const fluo::SpatialBox& box,
	const fluo::Ray& ray,
	double dt,
	std::vector<float>& vertex,
	std::vector<uint32_t>& index,
	std::vector<uint32_t>& size,
	bool bricks)
{
	if (dt <= 0.0)
		return;

	const auto bbox = box.asBBox();
	fluo::Point corner[8];
	corner[0] = bbox.Min();
	corner[1] = fluo::Point(bbox.Min().x(), bbox.Min().y(), bbox.Max().z());
	corner[2] = fluo::Point(bbox.Min().x(), bbox.Max().y(), bbox.Min().z());
	corner[3] = fluo::Point(bbox.Min().x(), bbox.Max().y(), bbox.Max().z());
	corner[4] = fluo::Point(bbox.Max().x(), bbox.Min().y(), bbox.Min().z());
	corner[5] = fluo::Point(bbox.Max().x(), bbox.Min().y(), bbox.Max().z());
	corner[6] = fluo::Point(bbox.Max().x(), bbox.Max().y(), bbox.Min().z());
	corner[7] = bbox.Max();

	double tmin = fluo::Dot(corner[0] - ray.origin(), ray.direction());
	double tmax = tmin;
	uint32_t maxi = 0;
	double t;
	for (uint32_t i = 1; i < 8; i++)
	{
		t = fluo::Dot(corner[i] - ray.origin(), ray.direction());
		tmin = std::min(t, tmin);
		if (t > tmax) { maxi = i; tmax = t; }
	}

	// Make all of the slices consistent by offsetting them to a fixed
	// position in space (the origin).  This way they are consistent
	// between bricks and don't change with camera zoom.
	if (bricks)
	{
		double tanchor = Dot(corner[maxi], ray.direction());
		double tanchor0 = floor(tanchor / dt) * dt;
		double tanchordiff = tanchor - tanchor0;
		tmax -= tanchordiff;
	}

	compute_polygons(box, ray, tmin, tmax, dt, vertex, index, size);
}

// compute polygon list of edge plane intersections
//
// This is never called externally and could be private.
//
// The representation returned is not efficient, but it appears a
// typical rendering only contains about 1k triangles.
void SliceGenerator::compute_polygons(
	const fluo::SpatialBox& box,
	const fluo::Ray& ray,
	double tmin,
	double tmax,
	double dt,
	std::vector<float>& vertex,
	std::vector<uint32_t>& index,
	std::vector<uint32_t>& size)
{
	if (dt <= 0.0)
		return;

	fluo::Vector vv[12]; // temp storage for vertices and texcoords

	uint32_t degree = 0;

	// find up and right vectors
	fluo::Vector vdir = ray.direction();
	fluo::Vector up;
	fluo::Vector right;
	switch (fluo::MinIndex(fabs(vdir.x()),
		fabs(vdir.y()),
		fabs(vdir.z())))
	{
	case 0:
		up.x(0.0); up.y(-vdir.z()); up.z(vdir.y());
		break;
	case 1:
		up.x(-vdir.z()); up.y(0.0); up.z(vdir.x());
		break;
	case 2:
		up.x(-vdir.y()); up.y(vdir.x()); up.z(0.0);
		break;
	}
	up.normalize();
	right = Cross(vdir, up);
	bool order = glbin_settings.m_update_order;
	size_t vert_count = 0;
	for (double t = order ? tmin : tmax;
		order ? (t < tmax) : (t > tmin);
		t += order ? dt : -dt)
	{
		// we compute polys back to front
		// find intersections
		degree = 0;
		for (size_t j = 0; j < 12; j++)
		{
			double u;

			fluo::Vector vec = -ray.direction();
			fluo::Point pnt = ray.parameter(t);
			bool intersects = box.getEdge(j).planeIntersectParameter
			(vec, pnt, u);
			if (intersects && u >= 0.0 && u <= 1.0)
			{
				fluo::Point p;
				p = box.getEdge(j).parameter(u);
				vv[degree] = (fluo::Vector)p;
				//p = box.getTexEdge(j).parameter(u);
				//tt[degree] = (fluo::Vector)p;
				degree++;
			}
		}

		if (degree < 3 || degree >6) continue;
		bool sorted = degree > 3;
		uint32_t idx[6];
		if (sorted) {
			// compute centroids
			fluo::Vector vc(0.0, 0.0, 0.0);// , tc(0.0, 0.0, 0.0);
			for (size_t j = 0; j < degree; j++)
			{
				vc += vv[j]; //tc += tt[j];
			}
			vc /= (double)degree; //tc /= (double)degree;

			// sort vertices
			double pa[6];
			for (uint32_t i = 0; i < degree; i++)
			{
				double vx = Dot(vv[i] - vc, right);
				double vy = Dot(vv[i] - vc, up);

				// compute pseudo-angle
				pa[i] = vy / (fabs(vx) + fabs(vy));
				if (vx < 0.0) pa[i] = 2.0 - pa[i];
				else if (vy < 0.0) pa[i] = 4.0 + pa[i];
				// init idx
				idx[i] = i;
			}
			fluo::Sort(pa, idx, degree);
		}
		// save all of the indices
		for (uint32_t j = 1; j < degree - 1; j++) {
			index.push_back(static_cast<unsigned int>(vert_count));
			index.push_back(static_cast<unsigned int>(vert_count + j));
			index.push_back(static_cast<unsigned int>(vert_count + j + 1));
		}
		// save all of the verts
		for (uint32_t j = 0; j < degree; j++)
		{
			vertex.push_back(static_cast<float>((sorted ? vv[idx[j]] : vv[j]).x()));
			vertex.push_back(static_cast<float>((sorted ? vv[idx[j]] : vv[j]).y()));
			vertex.push_back(static_cast<float>((sorted ? vv[idx[j]] : vv[j]).z()));
			//vertex.push_back(static_cast<float>((sorted ? tt[idx[j]] : tt[j]).x()));
			//vertex.push_back(static_cast<float>((sorted ? tt[idx[j]] : tt[j]).y()));
			//vertex.push_back(static_cast<float>((sorted ? tt[idx[j]] : tt[j]).z()));
			vert_count++;
		}

		size.push_back(degree);
	}
}

